
#include "LumpSander.h"

#include "IPlug_include_in_plug_src.h"
#include "IControls.h"

#include "LumpSanderGUI.h"
#include "../FMR_Library/FMR_Lib/FMR_ConvPot.h"

#include <algorithm>

// utiliser struct Parameters et LumpSanderDSP::SetParam pour ne pas dupliquer les infos ?
LumpSander::LumpSander(const InstanceInfo& info) : iplug::Plugin(info, MakeConfig(LpSr_kNumParams, kNumPresets))
{
  GetParam(LpSr_kLevel)->InitInt("Level", 2048, 0, 4095);
  GetParam(LpSr_kAttack)->InitInt("Attack", 2048, 0, 4095);
  GetParam(LpSr_kRelease)->InitInt("Release", 2048, 0, 4095);
  GetParam(LpSr_kRatio)->InitInt("Ratio", 2048, 0, 4095);
  
  GetParam(LpSr_kGate)->InitInt("Gate", 2048, 0, 4095);
  GetParam(LpSr_kType)->InitInt("Type", 3, 0, 7);
  GetParam(LpSr_kGain)->InitInt("Gain", 2048, 0, 4095);
  
  GetParam(LpSr_kNoise)->InitInt("Noise", 1, 0, 2);
  GetParam(LpSr_kKnee)->InitInt("Knee", 1, 0, 2);
  GetParam(LpSr_kMix)->InitInt("Mix", 0, 0, 1);

  GetParam(LpSr_kFootSw)->InitInt("FootSw", 1, 0, 1);
  
#if IPLUG_EDITOR
  mMakeGraphicsFunc = [&]()
  {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
  };

  mLayoutFunc = [&](IGraphics* pGraphics)
  {
    pGraphics->AttachCornerResizer(EUIResizerMode::Scale, false);
    pGraphics->AttachPanelBackground(COLOR_GRAY);
    LumpSanderGUI::Build(pGraphics, 0.f, 0.f, 0, true);
	mDSP.setDisplayedLed(true);
  };
#endif
}

void LumpSander::OnIdle()
{
#if IPLUG_EDITOR
  if (!GetUI()) return;
  
  for(int l = 0; l < LpSr_kNumLeds ; l++ )
  {
    if ( auto* led = dynamic_cast<ILEDControl*>( GetUI()->GetControlWithTag( kNumStartLED + l) ) )
	{
      float value = GetBypassed() ? 0.0f : mDSP.GetLedValue(l);
      led->SetValue(value);
      if (value != 0.0f)
      {
          led->TriggerWithDecay(mDSP.GetLedDecay(l));
      }
      led->SetHue(mDSP.GetLedColor(l));
      led->SetDirty(true);
    }
  }

#endif
}

#if IPLUG_DSP

void LumpSander::OnReset()
{
  mDSP.Reset(GetSampleRate(), std::max(GetBlockSize(), 64));
  SetLatency(mDSP.GetLatency());
}

void LumpSander::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
  const int nChans = std::min(NOutChansConnected(),LUMP_SANDER_NB_CHANNELS);

  // Conversion unique : LumpSanderDSP::SetParam (partagée avec le board).
  // lecture de tous les knobs et conversion (mise à l'échelle)
  for (int k = 0; k < mDSP.NumParams(); k++)
    mDSP.SetParam(k, static_cast<float>(GetParam(k)->GetNormalized()));

  mDSP.ProcessBlock(inputs, outputs, nFrames, nChans);  
}

#endif
