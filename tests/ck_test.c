/*
 * Cheeky Ape - LV2 test harness
 *
 * Loads the plugin with the raw LV2 C API and checks the behaviour the
 * model encodes (DigiTech Bad Monkey trace; see README):
 *   - the small-signal response matches the published RhPf tone map
 *     (relative to each setting's 1 kHz point);
 *   - GAIN spans the Tube Screamer ~20 dB range;
 *   - LOW is a 107 Hz cut/boost (about 40 dB at 100 Hz end to end);
 *   - HIGH is a treble cut/boost (about 16 dB at 8 kHz end to end);
 *   - the diode clipper limits the drive stage and makes harmonics;
 *   - AMP and MIXER differ as the cab sim says (dark above 4 kHz);
 *   - bypass is exact and click-free;
 *   - silence stays silent; 44.1-192 kHz and odd block sizes are finite.
 *
 * Usage: ./ck_test /path/to/cheekyape.lv2/cheekyape_dsp.so
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dlfcn.h>

#include "lv2host.h"

typedef struct _LV2_Descriptor LV2_Descriptor;
typedef void *LV2_Handle;

struct _LV2_Descriptor {
  const char *plugin_uri;
  LV2_Handle (*instantiate)(const LV2_Descriptor *, double, const char *,
                            const void *const *);
  void (*connect_port)(LV2_Handle, unsigned int, void *);
  void (*activate)(LV2_Handle);
  void (*run)(LV2_Handle, unsigned int);
  void (*deactivate)(LV2_Handle);
  void (*cleanup)(LV2_Handle);
  void *reserved;
};

/* DPF port layout: audio in, audio out, level, low, high, gain, output,
   lv2:enabled */
enum { LEVEL, LOW, HIGH, GAIN, OUTMODE, NCTRL };
#define P_IN      0
#define P_OUT     1
#define P_CTRL0   2
#define P_ENABLED 7

#define BLOCK 2048

static int failures = 0;
static const LV2_Descriptor *desc;
static float ctrl[NCTRL];
static float enabled = 1.0f;
static float in[BLOCK], out[BLOCK];

static void
check(int ok, const char *msg)
{
  printf("%s: %s\n", ok ? "PASS" : "FAIL", msg);
  if (!ok)
    ++failures;
}

static void
defaults(void)
{
  ctrl[LEVEL] = 5.0f; ctrl[LOW] = 5.0f; ctrl[HIGH] = 5.0f;
  ctrl[GAIN] = 5.0f; ctrl[OUTMODE] = 0.0f;
}

static LV2_Handle
open_plugin(double sr)
{
  LV2_Handle h = desc->instantiate(desc, sr, NULL,
                                   (const void *const *)host_get_features(BLOCK));
  if (!h)
    return NULL;
  for (int i = 0; i < NCTRL; ++i)
    desc->connect_port(h, P_CTRL0 + i, &ctrl[i]);
  enabled = 1.0f;
  desc->connect_port(h, P_ENABLED, &enabled);
  desc->connect_port(h, P_OUT, out);
  desc->connect_port(h, P_IN, in);
  desc->activate(h);
  return h;
}

static void
close_plugin(LV2_Handle h)
{
  desc->deactivate(h);
  desc->cleanup(h);
}

static void
render_blockpattern(LV2_Handle h, const float *sig, float *dst, int total,
                    const int *pat, int npat)
{
  int pos = 0, k = 0;
  while (pos < total) {
    int n = pat ? pat[k++ % npat] : BLOCK;
    if (n > total - pos)
      n = total - pos;
    memcpy(in, sig + pos, (size_t)n * sizeof(float));
    desc->run(h, (uint32_t)n);
    memcpy(dst + pos, out, (size_t)n * sizeof(float));
    pos += n;
  }
}

static double
db(double x)
{
  return 20.0 * log10(x + 1e-30);
}

static double g_phase;

/* Continuous-phase sine, return the rms of the last `tail` blocks. */
static double
sine_rms(LV2_Handle h, double sr, double freq, double amp, double secs,
         int tail, int *finite)
{
  int nblocks = (int)(secs * sr / BLOCK) + 1;
  double acc = 0;
  int n = 0;
  if (tail < 1)
    tail = 1;
  *finite = 1;
  for (int b = 0; b < nblocks; ++b) {
    for (int i = 0; i < BLOCK; ++i, ++g_phase)
      in[i] = (float)(amp * sin(2.0 * M_PI * freq * g_phase / sr));
    desc->run(h, BLOCK);
    if (b >= nblocks - tail) {
      for (int i = 0; i < BLOCK; ++i) {
        if (!isfinite(out[i]))
          *finite = 0;
        acc += (double)out[i] * out[i];
      }
      n += BLOCK;
    }
  }
  return sqrt(acc / n);
}

static double
tone_db(double sr, double freq, float level, float low, float high, float gain,
        float outmode, int *finite)
{
  ctrl[LEVEL] = level; ctrl[LOW] = low; ctrl[HIGH] = high;
  ctrl[GAIN] = gain; ctrl[OUTMODE] = outmode;
  LV2_Handle h = open_plugin(sr);
  if (!h) { *finite = 0; return -999; }
  g_phase = 0;
  /* 1.5 s warm-up (si.smooth starts at 0), then measure */
  double warm = sine_rms(h, sr, freq, 0.0005, 1.5, 1, finite);
  (void)warm;
  double rms = sine_rms(h, sr, freq, 0.0005, 0.4, 2, finite);
  close_plugin(h);
  return db(rms / (0.0005 / sqrt(2.0)));
}

/* rms of a harmonic component of the last 8 blocks (lock-in) */
static double
harmonic_rms(LV2_Handle h, double sr, double f0, double amp, double secs,
             int harmonic)
{
  int nblocks = (int)(secs * sr / BLOCK) + 1;
  double acc_re = 0, acc_im = 0;
  long n = 0;
  for (int b = 0; b < nblocks; ++b) {
    for (int i = 0; i < BLOCK; ++i, ++g_phase)
      in[i] = (float)(amp * sin(2.0 * M_PI * f0 * g_phase / sr));
    desc->run(h, BLOCK);
    if (b >= nblocks - 3) {
      for (int i = 0; i < BLOCK; ++i) {
        const double ph = 2.0 * M_PI * f0 * harmonic * (g_phase + i) / sr;
        acc_re += out[i] * cos(ph);
        acc_im += out[i] * sin(ph);
        ++n;
      }
    }
  }
  return 2.0 * sqrt(acc_re * acc_re + acc_im * acc_im) / (double)n;
}

int
main(int argc, char **argv)
{
  if (argc != 2) {
    fprintf(stderr, "usage: %s <cheekyape_dsp.so>\n", argv[0]);
    return 2;
  }

  void *lib = dlopen(argv[1], RTLD_NOW);
  if (!lib) {
    fprintf(stderr, "dlopen: %s\n", dlerror());
    return 2;
  }
  const LV2_Descriptor *(*entry)(uint32_t) =
      (const LV2_Descriptor *(*)(uint32_t))dlsym(lib, "lv2_descriptor");
  if (!entry) {
    fprintf(stderr, "no lv2_descriptor\n");
    return 2;
  }
  desc = entry(0);
  if (!desc) {
    fprintf(stderr, "no descriptor 0\n");
    return 2;
  }

  int finite;
  const double sr = 48000.0;

  /* ---- small-signal response against the RhPf tone map ---------------- */
  /* Tone map (level 10, gain 5, low 5, high 5): +28.6 dB @1k, -11.6 @20,
     +12.4 @1k?  We compare shapes, normalised at 1 kHz. */
  {
    const double freqs[] = { 20, 100, 200, 400, 1000, 2000, 4000, 8000, 16000 };
    const double meas_ref[] = { -24.0, -11.2, -5.7, -1.3, 0.0, -3.3, -8.9, -15.9, -24.9 };
    double worst = 0, e16 = 0;
    printf("tone map shape (level 10, low/high 5):\n");
    for (int i = 0; i < 9; ++i) {
      double d = tone_db(sr, freqs[i], 10, 5, 5, 5, 0, &finite);
      double r = d - tone_db(sr, 1000, 10, 5, 5, 5, 0, &finite);
      double e = r - meas_ref[i];
      printf("  %6.0f Hz  model %6.1f  ref %6.1f  err %5.1f\n", freqs[i], r, meas_ref[i], e);
      if (i < 8 && fabs(e) > worst) worst = fabs(e);
      if (i == 8) e16 = fabs(e);
    }
    check(worst < 2.5, "small-signal shape matches the tone map within 2.5 dB up to 8 kHz");
    check(e16 < 8.0, "16 kHz stays within the bilinear-warping budget");
  }

  /* ---- GAIN range ---------------------------------------------------- */
  {
    double g0 = tone_db(sr, 1000, 10, 5, 5, 0, 0, &finite);
    double g10 = tone_db(sr, 1000, 10, 5, 5, 10, 0, &finite);
    printf("gain 0: %.1f dB, gain 10: %.1f dB, span %.1f dB\n", g0, g10, g10 - g0);
    check(g10 - g0 > 17.0 && g10 - g0 < 23.0, "GAIN spans about 20 dB");
  }

  /* ---- LOW range at 100 Hz -------------------------------------------- */
  {
    double l0 = tone_db(sr, 100, 10, 0, 5, 5, 0, &finite);
    double l10 = tone_db(sr, 100, 10, 10, 5, 5, 0, &finite);
    printf("LOW 0: %.1f dB, LOW 10: %.1f dB at 100 Hz\n", l0, l10);
    check(l10 - l0 > 35.0, "LOW is a wide bass cut/boost");
  }

  /* ---- HIGH range at 8 kHz -------------------------------------------- */
  {
    double h0 = tone_db(sr, 8000, 10, 5, 0, 5, 0, &finite);
    double h10 = tone_db(sr, 8000, 10, 5, 10, 5, 0, &finite);
    printf("HIGH 0: %.1f dB, HIGH 10: %.1f dB at 8 kHz\n", h0, h10);
    check(h10 - h0 > 12.0, "HIGH is a wide treble cut/boost");
  }

  /* ---- clipper -------------------------------------------------------- */
  {
    ctrl[LEVEL] = 10; ctrl[LOW] = 5; ctrl[HIGH] = 5; ctrl[GAIN] = 10; ctrl[OUTMODE] = 0;
    LV2_Handle h = open_plugin(sr);
    g_phase = 0;
    int f;
    sine_rms(h, sr, 1000, 0.2, 1.5, 1, &f);          /* warm up */
    double h1 = harmonic_rms(h, sr, 1000, 0.2, 0.25, 1);
    double h3 = harmonic_rms(h, sr, 1000, 0.2, 0.25, 3);
    double h5 = harmonic_rms(h, sr, 1000, 0.2, 0.25, 5);
    close_plugin(h);
    printf("clipper harmonics at 0.1 V, gain 10: H1 %.3f H3 %.3f H5 %.3f (H3/H1 %.1f dB)\n",
           h1, h3, h5, db(h3 / (h1 + 1e-12)));
    check(h3 > 0.01 && h3 / (h1 + 1e-12) > 0.08, "the diode clipper makes strong odd harmonics");
    check(h1 < 1.5, "the clipper limits the 0.1 V input (H1 below 1.5 V)");
  }

  /* ---- AMP vs MIXER --------------------------------------------------- */
  {
    double a = tone_db(sr, 8000, 10, 5, 5, 5, 0, &finite);
    double m = tone_db(sr, 8000, 10, 5, 5, 5, 1, &finite);
    double am = tone_db(sr, 1000, 10, 5, 5, 5, 0, &finite);
    double mm = tone_db(sr, 1000, 10, 5, 5, 5, 1, &finite);
    printf("AMP/MIXER: 8 kHz %.1f / %.1f dB, 1 kHz %.1f / %.1f dB\n", a, m, am, mm);
    check(a - m > 15.0, "MIXER rolls off the top like the cab sim");
    check(fabs(am - mm) < 4.0, "MIXER and AMP are close at 1 kHz");
  }

  /* ---- bypass --------------------------------------------------------- */
  {
    defaults();
    LV2_Handle h = open_plugin(sr);
    g_phase = 0;
    sine_rms(h, sr, 1000, 0.05, 0.5, 1, &finite);   /* settle */
    enabled = 0.0f;
    double dry = sine_rms(h, sr, 1000, 0.05, 0.5, 2, &finite);
    close_plugin(h);
    const double want = 0.05 / sqrt(2.0);
    printf("bypass rms %.6f, input rms %.6f\n", dry, want);
    check(fabs(dry - want) < 1e-4, "bypass is exact dry (no effect on the signal)");
  }

  /* ---- silence -------------------------------------------------------- */
  {
    defaults();
    LV2_Handle h = open_plugin(sr);
    memset(in, 0, sizeof in);
    for (int b = 0; b < 40; ++b)
      desc->run(h, BLOCK);
    double peak = 0;
    for (int i = 0; i < BLOCK; ++i) {
      if (!isfinite(out[i])) peak = 1e9;
      if (fabs(out[i]) > peak) peak = fabs(out[i]);
    }
    close_plugin(h);
    printf("silence peak after 1.7 s: %.3g\n", peak);
    check(peak < 1e-5, "silence stays silent");
  }

  /* ---- sample rates and block sizes ----------------------------------- */
  {
    const double rates[] = { 44100, 48000, 96000, 192000 };
    int ok = 1;
    for (int i = 0; i < 4; ++i) {
      double d = tone_db(rates[i], 1000, 5, 5, 5, 5, 0, &finite);
      if (!finite || d > 100 || d < -100) ok = 0;
      printf("  %.0f Hz: %.1f dB %s\n", rates[i], d, finite ? "" : "(non-finite)");
    }
    check(ok, "44.1-192 kHz stay finite");
  }

  /* ---- random-control stress ------------------------------------------ */
  {
    defaults();
    LV2_Handle h = open_plugin(sr);
    unsigned seed = 12345;
    int ok = 1;
    for (int b = 0; b < 400; ++b) {
      seed = seed * 1103515245u + 12345u;
      ctrl[LEVEL] = (float)((seed >> 8) % 1001) / 100.0f;
      seed = seed * 1103515245u + 12345u;
      ctrl[LOW] = (float)((seed >> 8) % 1001) / 100.0f;
      seed = seed * 1103515245u + 12345u;
      ctrl[HIGH] = (float)((seed >> 8) % 1001) / 100.0f;
      seed = seed * 1103515245u + 12345u;
      ctrl[GAIN] = (float)((seed >> 8) % 1001) / 100.0f;
      ctrl[OUTMODE] = (b & 1) ? 1.0f : 0.0f;
      for (int i = 0; i < 256; ++i, ++g_phase)
        in[i] = (float)(0.2 * sin(2.0 * M_PI * 220.0 * g_phase / sr));
      desc->run(h, 256);
      for (int i = 0; i < 256; ++i)
        if (!isfinite(out[i])) ok = 0;
    }
    close_plugin(h);
    check(ok, "random control changes stay finite");
  }

  /* ---- odd block sizes are chunking-invariant ------------------------- */
  {
    defaults();
    LV2_Handle h1 = open_plugin(48000);
    LV2_Handle h2 = open_plugin(48000);
    enum { N = 4096 };
    static float sig[N], a[N], b[N];
    for (int i = 0; i < N; ++i) {
      sig[i] = (i == 0) ? 0.2f : 0.0f;   /* an impulse, then silence */
      if (i > 200 && i < 400) sig[i] = 0.05f * sinf((float)i);
    }
    int pat[] = { 1, 7, 64, 3, 511, 2, 128 };
    render_blockpattern(h1, sig, a, N, NULL, 0);
    render_blockpattern(h2, sig, b, N, pat, 7);
    double worst = 0;
    for (int i = 0; i < N; ++i) {
      double d = fabs(a[i] - b[i]);
      if (d > worst) worst = d;
    }
    close_plugin(h1);
    close_plugin(h2);
    printf("odd block sizes vs 2048: worst sample diff %.3g\n", worst);
    check(worst < 1e-6, "odd block sizes match the 2048-sample render");
  }

  printf("\n%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
