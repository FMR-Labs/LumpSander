
#include "LumpSanderDSP.h"

#include "../FMR_Library/FMR_Lib/FMR_Resampler.h"
#include "../FMR_Library/FMR_Lib/FMR_ConvPot.h"

#include <algorithm>
#include <cmath>

#define _NG_INPUT_		1
#define _NG_OUTPUT_		2

using iplug::sample;

namespace
{
  // Ordre = EParams du VST3 autonome. Noms stables : ne jamais les renommer.
  constexpr const char* kParamNames[] = { "Level", "Attack", "Release", "Ratio", "Gate", "Type", "Gain", "Noise", "Knee", "Mix", "footSw"};
  // Valeurs initiales de LumpSander.cpp, normalisées 0..1.
  // valeurs redondantes avec Parameters dans LumpSanderDPS.h ! Est-ce que l'on peut se passer de l'un ou de l'autres ?
  constexpr float kParamDefaults[] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.375f, 0.5f, 0.5f, 0.5f, 0.0f, 1.f };

  inline float Clamp01(float val) { return std::clamp(val, 0.0f, 1.0f); }
  inline int Steps(float val, int n) { return static_cast<int>(std::lround(Clamp01(val) * n)); }
}

LumpSanderDSP::LumpSanderDSP()
{
  mRate = std::make_unique<FMR_RateAdapter<sample>>();
}

LumpSanderDSP::~LumpSanderDSP() = default;

void LumpSanderDSP::Reset(double sampleRate, int blockSize)
{
  // Le moteur tourne à 48 kHz ; le resampler adapte la fréquence du host.
  mRate->Init(sampleRate, std::max(blockSize, 64));
  ResetEngine();
}

void LumpSanderDSP::ResetEngine()
{
  for (int c = 0; c < LUMP_SANDER_NB_CHANNELS; c++)
  {
	  InitCompressor(&mCh[c].MyCompressor, mParams.CompTreshold, mParams.CompRatio, mParams.CompAttack, mParams.CompRelease, mParams.CompKnee, mParams.Env_Type, mParams.Comp_Type);
	  InitCompressor(&mCh[c].MyEnvVin, 4.0f, 1.0f, 0.001f, 0.5f, 0.0f, Peak, _Lin_);	// Attack à 1ms et release à 500ms
	  InitCompressor(&mCh[c].MyEnvVout,4.0f, 1.0f, 0.001f, 0.5f, 0.0f, Peak, _Lin_);	// Attack à 1ms et release à 500ms
	  NoiseGate_Init(&mCh[c].NoiseGate_Out, mParams.NG_Threshold, 0.001f, 0.001f);		// Attack = 1ms & Release = 50ms
	  NoiseGate_Init_Filter(&mCh[c].NoiseGate_Out, 500.0f);
  }
}

int LumpSanderDSP::GetLatency() const
{
  return mRate->Latency();
}

void LumpSanderDSP::SetLed(int led, float color, float value, int decay)
{
    pedalLed[led].color = color;
    pedalLed[led].value = value;
    pedalLed[led].decay = decay;
}

float LumpSanderDSP::GetLedColor(int led)
{
    return pedalLed[led].color;
}

float LumpSanderDSP::GetLedValue(int led)
{
    return pedalLed[led].value;
}

int LumpSanderDSP::GetLedDecay(int led)
{
    return pedalLed[led].decay;
}

const char* LumpSanderDSP::ParamName(int k) const
{
  return (k >= 0 && k < LpSr_kNumParams) ? kParamNames[k] : "";
}

float LumpSanderDSP::ParamDefault(int k) const
{
  return (k >= 0 && k < LpSr_kNumParams) ? kParamDefaults[k] : 0.5f;
}

void LumpSanderDSP::SetParam(int k, float val)
{
  unsigned short int value;
  
  switch (k)
  {
    case LpSr_kLevel:	// Threshold de -40dB à 0
						mParams.CompTreshold = 40.0f * PotCurve_0_30[ static_cast<unsigned short int>(Steps(val, 4095)) ] - 40.0f;
						if ( ( mParams.Comp_Type == _Lin_ ) || ( mParams.Comp_Type == _MU_ ) )
						{
							mParams.CompTreshold = db_to_linear( mParams.CompTreshold );
						}
						// on est sur de devoir faire ça après le db_to_linear de CompTreshold ?
						mParams.MakeUpGain = mParams.CompTreshold * ( mParams.CompRatio - 1.0f );
						mParams.MakeUpGain = db_to_linear( mParams.MakeUpGain );
						break;
    case LpSr_kAttack:	// Attack :  de 1 à 49ms
						mParams.CompAttack = 0.001f + 0.049f * PotCurve_0_23[ static_cast<unsigned short int>(Steps(val, 4095)) ];
						break;
    case LpSr_kRelease:	// Release : de 50 à 500ms
						mParams.CompRelease = 0.050f + 0.450f * PotCurve_0_23[ static_cast<unsigned short int>(Steps(val, 4095)) ];
						break;
    case LpSr_kRatio:	// Ratio : de 1/2 à 1/20
						mParams.CompRatio = 0.050f + 0.450f * PotCurve_0_30[ 4095 - static_cast<unsigned short int>(Steps(val, 4095)) ];
						break;
						
    case LpSr_kGate:	// Threshold Noise Gate : -66dB à -20dB -> de 0.5mV à 100mV
						mParams.NG_Threshold = 0.0005f + 0.0995f * PotCurve_0_10[ static_cast<unsigned short int>(Steps(val, 4095)) ];
						//if( mParams.NG_Threshold < 0.001f ) mParams.NG_Threshold = 0.001f; 
						break;
    case LpSr_kType:	value = Steps(val, 7);
						if( value < 4 )	mParams.Env_Type = RMS;
						else			mParams.Env_Type = Peak;
				
						switch( value )
						{
							case 0 :
							case 7 : mParams.Comp_Type = _Lin_;			break;
							default :
							case 1 :
							case 6 : mParams.Comp_Type = _Log_;			break;
							case 2 :
							case 5 : mParams.Comp_Type = _MU_;			break;
							case 3 :
							case 4 : mParams.Comp_Type = _LookAhead_;	break;
						}
						break;
    case LpSr_kGain:	// Volume : de -40dB à +6dB (0.01 à 2)
						mParams.Volume = 0.01f + 1.99f * PotCurve_0_10[ static_cast<unsigned short int>(Steps(val, 4095)) ];
						break;

    case LpSr_kNoise:	// Noise Gate
						switch( Steps(val, 2) )
						{
							default :
							case 0 :	mParams.NG_Mode = _NG_OUTPUT_;	break;
							case 1 :	mParams.NG_Mode = _Disable_;	break;
							case 2 :	mParams.NG_Mode = _NG_INPUT_;	break;
						}
						break;
    case LpSr_kKnee:	value = Steps(val, 2);
						if ( ( mParams.Comp_Type == _Lin_ ) || ( mParams.Comp_Type == _MU_ ) )
						{
							switch( value )
							{
								case 0 :	mParams.CompKnee = 0.0f;	break;	// knee = hard
								case 1 :	mParams.CompKnee = 1.25f;	break;	// knee = soft
								default :
								case 2 :	mParams.CompKnee = 2.5f;	break;	// knee = softer
							}
						}
						else
						{
							switch( value )
							{
								case 0 :	mParams.CompKnee = 0.0f;	break;	// knee = hard
								case 1 :	mParams.CompKnee = 3.0f;	break;	// knee = soft
								default :
								case 2 :	mParams.CompKnee = 6.0f;	break;	// knee = softer
							}
						}
						break;
    case LpSr_kMix:		mParams.Mix = val; break;
	
    case LpSr_kFootSw:	mParams.footSw = Steps(val, 1); break;
    default: break;
  }
  
}
	
void LumpSanderDSP::ProcessBlock( sample** inputs, sample** outputs, int nFrames, int nChans )
{
  if (mRate->Active())
  {
    // Host -> 48 kHz -> moteur -> host, par tranches <= MaxBlock().
    for (int done = 0; done < nFrames; )
    {
      const int n = std::min(nFrames - done, mRate->MaxBlock());

      sample* in[LUMP_SANDER_NB_CHANNELS];
      sample* out[LUMP_SANDER_NB_CHANNELS];

      for (int c = 0; c < nChans; c++)
      {
        in[c] = inputs[c] + done;
        out[c] = outputs[c] + done;
      }

      const int n48 = mRate->ToEngine(in, n, nChans);
      ProcessEngine(mRate->Planar(), mRate->Planar(), n48, nChans, mParams);
      mRate->FromEngine(n48, out, n, nChans);

      done += n;
    }
  }
  else
  {
    ProcessEngine(inputs, outputs, nFrames, nChans, mParams);
  }
}

void LumpSanderDSP::ProcessEngine(sample** inputs, sample** outputs, int nFrames, int nChans, const Parameters& params)
{
  float output;

  for (int s = 0; s < nFrames; s++)
  {
    for (int c = 0; c < nChans; c++)
    {
	  // send all parameters to compressor
	  KneeCompressor(&mCh[c].MyCompressor, mParams.CompTreshold, mParams.CompKnee);
	  ARCompressor(&mCh[c].MyCompressor, mParams.CompAttack, mParams.CompRelease);
	  mCh[c].MyCompressor.Ratio = mParams.CompRatio;
	  mCh[c].MyCompressor.Comp_Type = mParams.Comp_Type;
	  mCh[c].MyCompressor.Env_Type = mParams.Env_Type;
	  
	  // send all parameters to noisegate
	  NoiseGate_Init_Threshold(&mCh[c].NoiseGate_Out, mParams.NG_Threshold);

      const float input = inputs[c][s];
  
      if( params.footSw == 1 )
	  {
		// compressor processing
		output = mParams.MakeUpGain * Compressor(&mCh[c].MyCompressor, input);
		output *= mParams.Volume;
		output += mParams.Mix * input;

		// noise gate processing if necessary
		switch( mParams.NG_Mode )
		{
			// Noise gate sur la sortie en prenant la sortie comme réference
			case _NG_OUTPUT_:	output = NoiseGate_Process( &mCh[c].NoiseGate_Out, output, output );	break;
			// Noise gate sur la sortie en prenant l'entrée comme réference
			case _NG_INPUT_:	output = NoiseGate_Process( &mCh[c].NoiseGate_Out, output, input );		break;
			default: break;
		}

		// redressement
		mCh[c].EnvVin  = ( input < 0.0f ) ?  -input  : input;
		mCh[c].EnvVout = ( output < 0.0f ) ? -output : output;
		mCh[c].EnvVin  = Envelope(&mCh[c].MyEnvVin,  mCh[c].EnvVin);
		mCh[c].EnvVout = Envelope(&mCh[c].MyEnvVout, mCh[c].EnvVout);
	  }
      else
      {
        output = input;
 	  }
	  
	  outputs[c][s] = output;
    }

	// gestion des LEDs
    if( params.footSw == 1 )
	{
        const short int compress = std::max(mCh[0].MyCompressor.Compress, mCh[1].MyCompressor.Compress);

		switch ( compress )
		{
			default:
			case NoCompress :	// Green or Blue if Mix
				if ( mParams.Mix == 0.0f )
					SetLed(LpSr_kCtrlLED_comp, LedVerte, 1.0f, 0);
				else
					SetLed(LpSr_kCtrlLED_comp, LedBleue, 1.0f, 0);
				break;
			case KneeCompress :	// Orange
				SetLed(LpSr_kCtrlLED_comp, LedOrange, 1.0f, 0);
				break;
			case FullCompress :	// Purple
				SetLed(LpSr_kCtrlLED_comp, LedRouge, 1.0f, 0);
				break;
		}

        const float EnvVin  = std::max(mCh[0].EnvVin,  mCh[1].EnvVin);
        const float EnvVout = std::max(mCh[0].EnvVout, mCh[1].EnvVout);
        const float EnvComp = std::max(EnvVout, EnvVin);
	
		// voltage max +/-4.5V 
		if ( EnvComp < 2.25f )		SetLed(LpSr_kCtrlLED_sat, LedVerte, 1.0f, 0);	// Green à -6dB
		else
			if ( EnvComp < 3.186f )	SetLed(LpSr_kCtrlLED_sat, LedOrange, 1.0f, 0);	// orange jusque -3dB
		else	
			SetLed(LpSr_kCtrlLED_sat, LedRouge, 1.0f, 0);;
		
		if( mCh[0].NoiseGate_Out.State == _Disable_ && mCh[1].NoiseGate_Out.State == _Disable_ )
			SetLed(LpSr_kCtrlLED_gate, LedVerte, 1.0f, 0);
		else
			SetLed(LpSr_kCtrlLED_gate, LedRouge, 1.0f, 0);
	}
	else
	{
        SetLed(LpSr_kCtrlLED_gate, LedRouge, 0.0f, 0);
        SetLed(LpSr_kCtrlLED_comp, LedRouge, 0.0f, 0);
        SetLed(LpSr_kCtrlLED_sat, LedRouge, 0.0f, 0);
	}
  }
}
