# Cheeky Ape

<p align="center"><img src="screenshot.png" alt="Cheeky Ape" width="320"></p>

**Cheeky Ape** is a component-level emulation of the **DigiTech Bad Monkey**
tube overdrive (2004): the Tube Screamer-derived diode-feedback clipper, the
Bad Monkey's two active EQ bands — a treble cut/boost and a 107 Hz
one-transistor gyrator bass cut/boost — and both of the pedal's outputs, the
full-range **AMP OUT** and the cab-simulated **MIXER OUT**.

The circuit is modelled from the traced Bad Monkey schematic (the
freestompboxes trace and the PedalPCB *Virgil Overdrive* redraw, which uses
the same audio path). The DSP is [Faust](https://faust.grame.fr), the plugin
is [DPF](https://github.com/DISTRHO/DPF), and the scalable cairo face and the
Stom-Pi modgui are drawn from one `Artwork.hpp`. Names and artwork are our
own; the Bad Monkey name appears only as the emulated circuit.

## Signal path

Values are from the traced circuit; designators follow the Virgil/PedalPCB
redraw (the freestompboxes trace renumbers some parts).

```
IN ─ R2 1k ─ C2 47n ─ Q1 J201 follower ─ C3 1u
   ─ IC1.1 (NJM4580) clipper ─ HIGH stage (IC1.1b)
   ─ LOW stage (IC1.2) ─ LEVEL ─ Q3 emitter follower ─ AMP / MIXER OUT
```

| Stage | Circuit | Notes |
|---|---|---|
| Input | R1 1M to VREF, C1 120p, C2 47n, Q1 J201, R4 10k, C3 1u | 1 MΩ input, RF filter, JFET source follower with asymmetric headroom. |
| Clipper | IC1.1, R17 1k + C11 220n to VREF (723 Hz), R16 10k + GAIN 100k B, D1/D2 1N4148, C10 220p, R18 5k | Tube Screamer feedback clipper: the diodes clamp the feedback voltage, the output is `Vin + v`; C10 rolls the gain off above 6.6 kHz at maximum gain. |
| HIGH | R8 5k, C6 47n, R10 100k, HIGH 100k B, C7 47n, R11 1k, R9 5k | The HIGH pot bridges the + and − inputs, its wiper loaded by C7/R11: a treble cut/boost around the op-amp. |
| LOW | R12 22k, LOW 100k B, C9 470n, Q2 2N3904 gyrator (R15 1k, R14 10k, R16 100k, C10 47n), R13 22k, C8 47p | One-transistor gyrator: a 107 Hz, Q≈3 band-pass panned between the + and − inputs, so LOW is a bass cut/boost. |
| Output | C11 10u, LEVEL 100k A, C12 1u, Q3 2N3904, R17 100k, R18 10k, C13 10u, R20 100R | A-taper level divider and an emitter follower. |
| Power | 9 V, D100 1N5817, R100 10R, R101/R102 27k, C101 100u | VREF = 4.5 V; the op-amps run on the single 9 V rail. |
| MIXER cab sim | 4th-order low-pass (Screamin' Blues-style: 10k/10k/15n/2.2n Sallen-Key + 3.32k/3.32k/10n/2.2n passive) | Presence peak near 2 kHz, −18 dB at 6 kHz. The exact Bad Monkey speaker-sim values are not public; the trace notes describe it as similar to the Screamin' Blues. |

The linear stages are solved by nodal analysis in `tools/gen_tf.py`
(`src/cheekyape_tf.lib`); the clipper uses that exact linear feedback
voltage and a Newton diode solve. The gyrator is solved at its traced DC
bias (Ie ≈ 0.367 mA, β 200, rπ ≈ 14.1 k).

### Small-signal validation

The response was compared with the published **RhPf Electronics Bad Monkey
Tone Map** ([tone map](https://rhpfelectronics.com/wp-content/uploads/2025/09/digiTech-bad-monkey-tube-overdrive-tone-map.html)),
which sweeps all 11⁴ knob positions. Against the analog circuit model the
RMS error over all 1331 gain/LOW/HIGH combinations at LEVEL 10 is **0.13 dB
(0.33 dB worst)**. The plugin's own test compares the DSP with the tone map
from 20 Hz to 8 kHz and passes within 2.5 dB; at 16 kHz the bilinear
transform warps the response by about 7 dB, as expected for a 48 kHz
bilinear discretisation (see *Deviations*).

## Controls

All four knobs are pot positions **0–10** (7 o'clock to 5 o'clock), so
published clock-face settings map 1:1.

| Control | Range | What it does |
|---|---|---|
| **LEVEL** | 0–10 (A100K) | Output level. The A-taper is 15 % at 50 % rotation. |
| **LOW** | 0–10 (B100K) | 107 Hz bass cut/boost, about ±20 dB at 100 Hz around noon. |
| **HIGH** | 0–10 (B100K) | Treble cut/boost, about ±8 dB at 8 kHz around noon. |
| **GAIN** | 0–10 (B100K) | Clipper gain, about 20 dB of range (11× to 111×). |
| **OUTPUT** | AMP / MIXER | The pedal's two jacks: full range, or the fixed cab-sim low-pass. |

The B-taper on LOW/HIGH is the one the measured tone map matches; the first
freestompboxes note guessed 100k W. See *Deviations*.

## Presets

`presets/cheekyape.json` is the source of truth; `make presets` regenerates
the checked-in `Presets.hpp` (DPF programs, exported to LV2
`presets.ttl`/`manifest.ttl` and to VST3/CLAP). Program 0 is the default.

| # | Preset | LEVEL | LOW | HIGH | GAIN | OUT |
|---|---|---|---|---|---|---|
| 0 | Noon - default | 5 | 5 | 5 | 5 | AMP |
| 1 | TS Classic (GAIN 12:00, LOW 11:00, HIGH 12:00) | 6 | 4 | 5 | 5 | AMP |
| 2 | Fat and flubby (LOW 3:00) | 5 | 7.5 | 4 | 5 | AMP |
| 3 | Bright and tight (LOW 9:00, HIGH 2:00) | 6 | 2 | 7 | 4 | AMP |
| 4 | Mid hump (LOW 10:00, HIGH 10:00) | 6 | 3 | 3 | 6 | AMP |
| 5 | Clean boost (GAIN 7:00) | 7.5 | 5 | 5 | 0 | AMP |
| 6 | Solo boost (GAIN 2:00, LEVEL 2:00) | 7 | 5 | 6 | 7 | AMP |
| 7 | Direct to mixer (MIXER OUT) | 6 | 5 | 5 | 5 | MIXER |
| 8 | Bass guitar (LOW 2:00, HIGH 10:00) | 5 | 7 | 3 | 4 | AMP |
| 9 | Humbucker tamer (HIGH 9:00) | 5 | 5 | 2 | 3 | AMP |

These are **house settings**, not artist settings. DigiTech publishes no
artist knob positions for the Bad Monkey; players such as Phil X are
associated with the pedal, but no documented settings exist, so none are
invented here. The tone map is the source for the EQ ranges, not for the
preset names.

## GUI

The face is a scalable cairo drawing (`plugins/CheekyApe/Artwork.hpp`):
resizable from 0.5×, aspect ratio kept, HiDPI aware. Knobs drag
(Shift = fine), respond to the wheel, and double-click to reset; OUTPUT
toggles AMP/MIXER; the footswitch toggles bypass. The same drawing code
renders the Stom-Pi modgui (`make modgui`).

Linux hosts use `ui:X11UI`; Wayland works through XWayland (LV2 has no
Wayland UI type). The modgui controls sit above mod-ui's full-pedal drag
handle (z-index 30) and the bypass light out-specifies mod-ui's own
`.mod-light` images, both checked by `tests/modgui_check.py`.

The wordmarks are baked outlines: "CHEEKY APE" in **Anton**, "dataforte" in
**Bitcount Grid Double** (SIL OFL, shipped in `plugins/CheekyApe/fonts/`).

## Building and testing

```sh
make                        # LV2 + VST3 + CLAP + JACK standalone in bin/
make NOUI=true              # DSP only (no cairo/X11)
make install INSTALL_DIR=~/.lv2
make install-all INSTALL_DIR=~/.lv2 VST3_DIR=~/.vst3 CLAP_DIR=~/.clap BIN_DIR=~/.local/bin
make test-all               # DSP, CLAP, UI under Xvfb, modgui vs cairo
```

The generated DSP is checked in (`src/cheekyape.cc`); `make dsp` regenerates
it with the Guitarix `dsp2cc`, and `make tf` regenerates the linear-stage
library with sympy. `make brand`, `make presets`, `make screenshot` and
`make modgui` regenerate the data/artwork.

`make test` checks the measured behaviour: the tone-map shape, the 20 dB
gain range, the LOW/HIGH ranges, the clipper harmonics, AMP vs MIXER,
exact bypass, silence, 44.1–192 kHz, random-control stress and odd block-size invariance.
`make test-ui` drives the real UI under Xvfb/XTest; `make test-modgui`
renders the modgui in headless Chrome and compares every control with the
cairo face.

## Deviations and estimates

- **J201 bias.** The input follower's Idss/Vp vary part to part; the model
  uses Idss 2.0 mA, Vp −1.5 V, normalised to unity small-signal gain. This
  sets the ~0.5 V positive / ~3.5 V negative headroom of the follower; a
  different J201 shifts the compression point, not the voicing.
- **Gyrator.** The transistor is a hybrid-π small-signal model at the traced
  bias, not a per-sample Ebers-Moll solve. The resulting 107 Hz / Q≈3
  band-pass matches the tone map to 0.3 dB.
- **LOW/HIGH taper.** The trace note guessed 100k W; the Virgil BOM and the
  measured RhPf tone map both match B100K, which is what the plugin uses.
- **Clipper discretisation.** The resistor/diode part is solved statically
  and C4 220p is carried in the exact linear feedback filter. This avoids the
  13 µs feedback time constant (shorter than a 48 kHz sample) and is stable
  at every rate; the trade-off is that the capacitor's contribution to the
  diode's transient is approximated, which is inaudible at audio rates.
- **Bilinear warping.** The linear stages use the bilinear transform at the
  host rate, so the response warps above ~8 kHz at 48 kHz (about 7 dB at
  16 kHz). The analog circuit and the tone map are the references; the
  warping is documented rather than prewarped because the guitar/cab rolls
  off well below it.
- **No oversampling.** The clipper runs at the host rate. The 220p feedback
  cap and the smooth diode knee keep aliasing low; the reference pedals use
  the same approach.
- **MIXER cab sim.** The Bad Monkey's exact speaker-sim component values are
  not public. The model uses the 4th-order low-pass of the DigiTech
  Screamin' Blues speaker-sim stage, which the Bad Monkey trace notes
  describe as similar (presence peak near 2 kHz, −18 dB at 6 kHz). It is an
  approximation of the MIXER jack, not a measured IR.
- **Output buffer.** Q3 is a unity-ish emitter follower (0.93) with a soft
  rail limit; its bias and the output coupling caps are not modelled
  sample-for-sample.
- **Bypass.** The DPF wrapper keeps the DSP running and crossfades over
  10 ms; the `lv2_enabled` port uses the LV2 semantic (1 = effect on), and
  the UI inverts it only when the host provides `ui:portMap`.

## Layout

```
src/cheekyape.dsp           Faust signal path
src/cheekyape_tf.lib        generated linear stages (make tf)
src/cheekyape.cc            generated C++ (make dsp)
plugins/CheekyApe/          DPF wrapper, cairo artwork, presets
presets/cheekyape.json      preset data (make presets)
tools/                      gen_tf.py, gen_brand.py, gen_presets.py, gen_site.py
tests/                      LV2 harness, CLAP check, UI and modgui checks
modgui/                     generated Stom-Pi modgui
```

## Sources

- Freestompboxes, *Digitech - Bad Monkey* trace thread (2012) and the
  corrected values in the thread: 1N4148 clippers, NJM4580, J201 input
  follower, 120p/220p/47p caps.
- PedalPCB *Virgil Overdrive* build document (rev. 2023), schematic and
  parts list: the full component set and designators used here.
- RhPf Electronics, *DigiTech Bad Monkey Tube Overdrive — Tone Map*: the
  measured/derived response used to validate the EQ and tapers.
- Gitarre & Bass, *Kleinanzeigen Heroes: DigiTech DBM Bad Monkey* (2021):
  confirms the 720 Hz TS highpass and the one-transistor gyrator.
- DigiTech *Bad Monkey* owner's manual (2004): control semantics and the
  AMP/MIXER jack description.
- DigiTech *Screamin' Blues* service schematic: the speaker-sim stage used
  as the MIXER approximation.

## Licence

GPL-2.0-or-later. Copyright (C) 2026 Dataforte.
