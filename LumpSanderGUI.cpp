
#include "LumpSanderGUI.h"
#include "IControls.h"
#include "../FMR_Library/FMR_Pedal/PedalFactory.h"

#ifdef __APPLE__
  #include "mac_assets.h"
  #define LOAD_BMP(file, data, n)     pGraphics->LoadBitmap(file, data, sizeof(data), n)
#else
  #define LOAD_BMP(file, data, n)     pGraphics->LoadBitmap(file, n)
#endif

// Levier 2 positions sur bitmap à 3 frames : ne s'arrête jamais au milieu.
class IBSnapLeverControl : public iplug::igraphics::IBKnobControl
{
public:
  using IBKnobControl::IBKnobControl;

  void OnMouseDrag(float x, float y, float dX, float dY, const iplug::igraphics::IMouseMod& mod) override
  {
    IBKnobControl::OnMouseDrag(x, y, dX, dY, mod);
    SetValue(GetValue() < 0.5 ? 0.0 : 1.0);
    SetDirty(true);                      // renvoie la valeur snappée au paramètre
  }

  void OnMouseUp(float x, float y, const iplug::igraphics::IMouseMod& mod) override
  {
    SetValue(GetValue() < 0.5 ? 0.0 : 1.0);
    SetDirty(true);
	
	IBKnobControl::OnMouseUp(x, y, mod);
  }
};

void LumpSanderGUI::Build(iplug::igraphics::IGraphics* pGraphics, float x, float y, int slot, bool displayLed)
{
	using namespace iplug::igraphics;

	const IBitmap knobBitmap = LOAD_BMP(KNOB_NUM_FN, kKnobNum, 101);
	const IBitmap rotaryBitmap = LOAD_BMP(ROTARY_8_FN, kRotary8, 8);
	const IBitmap switchBitmap = LOAD_BMP(SWITCH_H_FN, kSwitchH, 3);
	const IBitmap footswBitmap = LOAD_BMP(FOOTSW_FN, kFootSw, 2);
	const IBitmap boitierBitmap = LOAD_BMP(BOITIER_FN, kBoitier, 1);

	const IBitmap fondBitmap = LOAD_BMP(LUMPSANDER_FN, kLumpSander, 1);

	auto at = [&](const IRECT& r) { return r.GetTranslated(x, y); };

	const IRECT boitier = at(IRECT(0, 0, 266, 535));
	const IRECT LedGate = at(IRECT(0, 320, 92, 418));
	const IRECT LedComp = at(IRECT(97, 320, 179, 418));
	const IRECT LedSat  = at(IRECT(174, 320, 266, 418));
	const IRECT faceAvant = at(IRECT(7, 48, 259, 528));

// 46 - 104 - 162 - 220
// 46 -    133    - 220
	const IRECT levelKnob   = at(IRECT(6, 68, 86, 148));
	const IRECT attackKnob  = at(IRECT(64, 68, 144, 148));
	const IRECT releaseKnob = at(IRECT(122, 68, 202, 148));
	const IRECT ratioKnob   = at(IRECT(180, 68, 260, 148));

	const IRECT gateKnob = at(IRECT(6, 190, 86, 270));
	const IRECT typeKnob = at(IRECT(93, 190, 173, 270));
	const IRECT gainKnob = at(IRECT(180, 190, 260, 270));

	const IRECT noiseSwitch = at(IRECT(6, 277, 86, 357));
	const IRECT kneeSwitch  = at(IRECT(93, 277, 173, 357));
	const IRECT mixSwitch   = at(IRECT(180, 277, 260, 357));

	const IRECT footSw = at(IRECT(84, 414, 182, 512));
  
	pGraphics->AttachControl(new IBitmapControl(boitier, boitierBitmap));
	pGraphics->AttachControl(new ILEDControl(LedGate, LedRouge), slot + LpSr_kCtrlLED_gate + kNumStartLED);
	pGraphics->AttachControl(new ILEDControl(LedComp, LedRouge), slot + LpSr_kCtrlLED_comp + kNumStartLED);
	pGraphics->AttachControl(new ILEDControl(LedSat, LedRouge),  slot + LpSr_kCtrlLED_sat  + kNumStartLED);
	pGraphics->AttachControl(new IBitmapControl(faceAvant, fondBitmap));

	pGraphics->AttachControl(new IBKnobControl(levelKnob,   knobBitmap, slot + LpSr_kLevel));
	pGraphics->AttachControl(new IBKnobControl(attackKnob,  knobBitmap, slot + LpSr_kAttack));
	pGraphics->AttachControl(new IBKnobControl(releaseKnob, knobBitmap, slot + LpSr_kRelease));
	pGraphics->AttachControl(new IBKnobControl(ratioKnob,   knobBitmap, slot + LpSr_kRatio));

	pGraphics->AttachControl(new IBKnobControl(gateKnob, knobBitmap,   slot + LpSr_kGate));
	pGraphics->AttachControl(new IBKnobControl(typeKnob, rotaryBitmap, slot + LpSr_kType));
	pGraphics->AttachControl(new IBKnobControl(gainKnob, knobBitmap,   slot + LpSr_kGain));

	pGraphics->AttachControl(new IBKnobControl(noiseSwitch, switchBitmap, slot + LpSr_kNoise, EDirection::Horizontal));
	pGraphics->AttachControl(new IBKnobControl(kneeSwitch,  switchBitmap, slot + LpSr_kKnee,  EDirection::Horizontal));
	pGraphics->AttachControl(new IBSnapLeverControl(mixSwitch,   switchBitmap, slot + LpSr_kMix,   EDirection::Horizontal));

	pGraphics->AttachControl(new IBSwitchControl(footSw, footswBitmap, slot + LpSr_kFootSw));
}

PEDAL_FACTORY(LumpSander, LumpSanderDSP, LumpSanderGUI)