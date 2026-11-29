#pragma once

#include "IPlug_include_in_plug_hdr.h"
#include "../FMR_Library/FMR_Lib/FMR_DSP_float.h"
#include "../FMR_Library/FMR_Pedal/IPedal.h"

#include "../FMR_Library/FMR_Pedal/PedalConst.h"

#include <memory>
#include <array>

#define LUMP_SANDER_NB_CHANNELS 2

enum LpSr_EParams
{
	LpSr_kLevel = 0,
	LpSr_kAttack,
	LpSr_kRelease,
	LpSr_kRatio,
	LpSr_kGate,
	LpSr_kType,
	LpSr_kGain,
	LpSr_kNoise,
	LpSr_kKnee,
	LpSr_kMix,
	LpSr_kFootSw,
	LpSr_kNumParams
};

enum LpSr_EControlTags
{
	LpSr_kCtrlLED_gate = 0,
	LpSr_kCtrlLED_comp,
	LpSr_kCtrlLED_sat,
	LpSr_kNumLeds
};

template <typename T> class FMR_RateAdapter;

typedef struct
{
	Compressor_t MyCompressor;
	Compressor_t MyEnvVin;
	Compressor_t MyEnvVout;
	NoiseGate_t NoiseGate_Out;
	float EnvVin;
	float EnvVout;
	
} LumpSander_Channel;

class LumpSanderDSP : public IPedal
{
public:
  struct Parameters
  {
    float CompTreshold = 0.5f;
	float MakeUpGain = 0.5f;
	float CompAttack = 0.01f;
	float CompRelease = 0.1f;
	float CompRatio = 0.1f;
	float NG_Threshold = 0.001f;
	unsigned short int NG_Mode = 1;
	unsigned short int Comp_Type = _Log_;
	unsigned short int Env_Type = RMS;
	float Volume = 1.f;
    //unsigned short int Noise = 1;
    float CompKnee = 0.f;
    float Mix = 0.f;
    unsigned short int footSw = 1;
  };

  LumpSanderDSP();
  ~LumpSanderDSP();

  LumpSanderDSP(const LumpSanderDSP&) = delete;
  LumpSanderDSP& operator=(const LumpSanderDSP&) = delete;

  void Reset(double sampleRate, int blockSize);

  void ProcessBlock(iplug::sample** inputs, iplug::sample** outputs, int nFrames, int nChans);

  int GetLatency() const;

  // IPedal (utilisé par le board : moteur seul, 48 kHz, en place)
  const char* Id() const override { return "LumpSander"; }
  
  int NumParams() const override { return LpSr_kNumParams; }
  int NumLeds() const override { return LpSr_kNumLeds; }

  const char* ParamName(int k) const override;
  float ParamDefault(int k) const override;
  void SetParam(int k, float norm) override;
  void ResetEngine() override;
  void Process(iplug::sample** io, int nFrames, int nChans) override
  {
    ProcessEngine(io, io, nFrames, nChans, mParams);
  }

  void SetLed(int led, float color, float value, int decay);
  float GetLedColor(int led);
  float GetLedValue(int led);
  int GetLedDecay(int led);
  
  void setDisplayedLed(bool value) {displayedLed = value;}

private:
  void ProcessEngine(iplug::sample** inputs, iplug::sample** outputs, int nFrames, int nChans, const Parameters& params);

  Parameters mParams;
  LumpSander_Channel mCh[LUMP_SANDER_NB_CHANNELS] = {};
  
  std::unique_ptr<FMR_RateAdapter<iplug::sample>> mRate;
  
  bool displayedLed = false;

  struct myLed
  {
      float color = 0.0f;
      float value = 0.0f;
      int decay = 1;
  };
  std::array<myLed, LpSr_kNumLeds> pedalLed;
};
