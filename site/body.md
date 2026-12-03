A Tube Screamer-derived overdrive with the Bad Monkey's unusual active EQ:
a **HIGH** treble cut/boost and a **LOW** bass cut/boost built around a
one-transistor gyrator centred at 107 Hz. The clipper is the familiar
diode-feedback stage (723 Hz bass cut, 1N4148 pair, 220p across the feedback),
and the pedal's second jack offers a fixed speaker-cabinet emulation.

The plugin models the traced audio path stage by stage: the J201 input
follower, the NJM4580 clipper, the two op-amp EQ stages, the A-taper LEVEL and
the output emitter follower. The gyrator is solved as a small-signal circuit at
its traced bias; the clipper uses the exact linear feedback voltage and a
Newton diode solve. The full-range **AMP** output is the stock sound; **MIXER**
adds a 4th-order cab-sim low-pass based on the DigiTech Screamin' Blues
speaker-sim stage, which the Bad Monkey trace notes describe as similar.

## Controls

All four knobs are pot positions 0–10, so published clock-face settings map
1:1.

| Control | Range | What it does |
|---|---|---|
| LEVEL | 0–10 (A100K) | Output level; the A-taper is 15 % at noon. |
| LOW | 0–10 (B100K) | 107 Hz bass cut/boost, about ±20 dB at 100 Hz around noon. |
| HIGH | 0–10 (B100K) | Treble cut/boost, about ±8 dB at 8 kHz around noon. |
| GAIN | 0–10 (B100K) | Clipper gain, about 20 dB of range. |
| OUTPUT | AMP / MIXER | Full-range or cab-simulated output. |

## Validation

The small-signal response was compared with the published RhPf Electronics
Bad Monkey tone map (all 11⁴ knob positions). Against the analog circuit the
RMS error over all 1331 gain/LOW/HIGH combinations is 0.13 dB (0.33 dB worst).
The plugin's test matches the tone map within 2.5 dB up to 8 kHz; the bilinear
transform warps the response above that at 48 kHz, as documented in the
README.

The presets are house settings, not artist settings: DigiTech publishes no
artist knob positions for the Bad Monkey, so none are invented.
