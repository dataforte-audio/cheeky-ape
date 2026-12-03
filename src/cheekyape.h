#pragma once

#ifndef CK_CHEEKYAPE_H
#define CK_CHEEKYAPE_H

#define CKPLUGIN_URI "http://dataforte.net/plugins/cheekyape"

// Port order of the faust-generated DSP (dsp2cc binds its controls by
// this enum) and of the plugin's parameters, minus the DPF bypass.
typedef enum
{
  LEVEL,       // 0..10
  LOW,         // 0..10
  HIGH,        // 0..10
  GAIN,        // 0..10
  OUTPUT,      // 0 = AMP OUT, 1 = MIXER OUT
  EFFECTS_OUTPUT,
  EFFECTS_INPUT,
} PortIndex;

#endif // CK_CHEEKYAPE_H
