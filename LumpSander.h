#pragma once

#include "IPlug_include_in_plug_hdr.h"
#include "LumpSanderDSP.h"

using namespace iplug;
using namespace igraphics;

const int kNumPresets = 1;

class LumpSander final : public Plugin
{
public:
  LumpSander(const InstanceInfo& info);
  ~LumpSander() override = default;

  void OnIdle() override;

#if IPLUG_DSP
  void ProcessBlock(sample** inputs, sample** outputs, int nFrames) override;
  void OnReset() override;

private:
  LumpSanderDSP mDSP;
#endif
};
