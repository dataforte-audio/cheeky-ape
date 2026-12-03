declare id "cheekyape";
declare name "Cheeky Ape";
declare category "Distortion";
declare author "Dataforte";
declare license "GPL-2.0-or-later";
declare description "Emulation of the DigiTech Bad Monkey tube overdrive: J201 input follower, Tube Screamer diode-feedback clipper, active HIGH cut/boost, 107 Hz gyrator LOW cut/boost, A-taper LEVEL and the AMP/MIXER outputs (MIXER adds a fixed cab-sim low-pass).";

import("stdfaust.lib");
tf = library("cheekyape_tf.lib");

// ====================================================================
//  Circuit constants
// ====================================================================
// 1.0 full scale <-> 1 V at the pedal input/output.
VIN = 1.0;

// NJM4580/4558 output swing around the 4.5 V bias on a 9 V supply.
VR = 3.6;

// 1N4148 clipping diodes.
IS  = 2.52e-9;
NVT = 1.752*0.02585;

// ====================================================================
//  Controls
// ====================================================================
level = hslider("level[name:LEVEL]",   5.0, 0.0, 10.0, 0.1) : si.smooth(0.999);
low   = hslider("low[name:LOW]",       5.0, 0.0, 10.0, 0.1) : si.smooth(0.999);
high  = hslider("high[name:HIGH]",     5.0, 0.0, 10.0, 0.1) : si.smooth(0.999);
gain  = hslider("gain[name:GAIN]",     5.0, 0.0, 10.0, 0.1) : si.smooth(0.999);
// 0 = AMP OUT (full range), 1 = MIXER OUT (cab sim)
output = nentry("output[name:OUTPUT]", 0, 0, 1, 1);

// Pot tapers. GAIN/LOW/HIGH are B100K (linear; the measured RhPf tone
// map matches B, not the W the first trace note guessed). LEVEL is the
// A100K audio taper, 15 % at 50 % rotation.
pgain = gain/10;
plow = low/10;
phigh = high/10;
plevel = pow(level/10, 2.7);

// ====================================================================
//  Op-amp rail saturation
// ====================================================================
rail(x) = x / pow(1 + pow(abs(x)/VR, 4), 0.25);

// ====================================================================
//  Input buffer (Q1 J201 source follower)
// ====================================================================
// R4 10k source load, gate biased at VREF 4.5 V through R2 1M. The
// square-law J201 is solved in closed form; the result is normalised to
// unity small-signal gain so only its asymmetric compression remains.
// Idss/Vp are an estimate (J201 spread); see README.
IDSS = 2.0e-3;
VPO  = -1.5;
VREF = 4.5;
R4   = 10e3;

jfet_u(vg) = max(0.0, min(1.0,
    (1 - sqrt(max(0, 1 - 4*(R4*IDSS/VPO)*(1 - vg/VPO))))
    / (2*R4*IDSS/VPO)));
jfet_vs(vg) = min(R4*IDSS*pow(jfet_u(vg), 2), vg + 0.5);
vs0 = jfet_vs(VREF);
a0  = (2*IDSS/abs(VPO))*jfet_u(VREF)*R4
    / (1 + (2*IDSS/abs(VPO))*jfet_u(VREF)*R4);
inbuf(x) = rail((jfet_vs(VREF + x) - vs0)/a0) : fi.highpass(1, 5);

// ====================================================================
//  IC1.1 clipper (diodes in the feedback loop)
// ====================================================================
// The linear voltage across the feedback network (Rf || C4 over the
// R6 + C5 ground leg) is u; the antiparallel 1N4148 pair then clamps it:
//     v + Rf * 2 Is sinh(v/NVT) = u
// solved with Newton from a safe upper bound (6 iterations, <10 uV).
// The output is Vin + v, the classic TS "clean + clipped" sum.  Solving
// the resistor/diode part statically and carrying C4 in the exact linear
// u filter avoids the 13 us feedback time constant (shorter than one
// 48 kHz sample) that made a direct trapezoidal ODE ring.
rf = 10e3 + 100e3*pgain + 1;
vd = NVT;

drive(x) = x + v with {
    u  = x : tf.clipfb(pgain);
    v0 = ma.signum(u) * min(abs(u), vd*ma.asinh(abs(u)/(2*IS*rf)));
    step(v) = v - (v + rf*IS*(e - 1/e) - u)/(1 + rf*IS*(e + 1/e)/vd)
        with { e = exp(v/vd); };
    v  = v0 : seq(i, 6, step);
};

// ====================================================================
//  Output buffer (Q3 emitter follower) and cab sim
// ====================================================================
// LEVEL A100K divider, Q3 gain ~0.93, soft rail limit, then the fixed
// MIXER cab-sim low-pass (Screamin' Blues-style 4th-order).
outbuf(x) = 0.93 * rail(x);
outstage(x) = select2(output > 0.5, x, x : tf.cab);

// ====================================================================
//  Process
// ====================================================================
// in -> Q1 -> IC1.1 clipper -> IC1.2 HIGH -> IC1.3 LOW -> LEVEL
//    -> Q3 -> AMP/MIXER -> DC block
process = *(VIN)
        : inbuf
        : drive
        : rail
        : tf.high(phigh)
        : rail
        : tf.low(plow)
        : rail
        : *(plevel)
        : outbuf
        : outstage
        : fi.highpass(1, 5)
        : /(VIN);
