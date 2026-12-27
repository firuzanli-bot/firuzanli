#pragma once
#define DISTRHO_PLUGIN_BRAND "MaqamTune"
#define DISTRHO_PLUGIN_NAME "MaqamTune"
#define DISTRHO_PLUGIN_URI "urn:maqamtune:vox"
#define DISTRHO_PLUGIN_CLAP_ID "audio.maqamtune.vox"
#define DISTRHO_PLUGIN_BRAND_ID Mqam
#define DISTRHO_PLUGIN_UNIQUE_ID Mqt1
#define DISTRHO_PLUGIN_HAS_UI 1
#define DISTRHO_PLUGIN_IS_RT_SAFE 1
#define DISTRHO_PLUGIN_NUM_INPUTS 2
#define DISTRHO_PLUGIN_NUM_OUTPUTS 2
#define DISTRHO_PLUGIN_WANT_LATENCY 1
#define DISTRHO_UI_USE_NANOVG 1
#define DISTRHO_UI_DEFAULT_WIDTH 960
#define DISTRHO_UI_DEFAULT_HEIGHT 534
#define DISTRHO_PLUGIN_VST3_CATEGORIES "Fx|Pitch Shift"
enum { pMakam, pKarar, pSpeed, pAmount, pMix, pHard, pRef, pOff0, pByp = pOff0+12, pCur, pTarget, pMidi, pCount };
