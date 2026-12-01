
#include "NeuralDriveDSP.h"

#include "../FMR_Library/FMR_Lib/FMR_Neural.h"
#include "../FMR_Library/FMR_NeuralDrive/FMR_NeuralDrive.h"
#include "../FMR_Library/FMR_Lib/FMR_Resampler.h"
#include "../FMR_Library/FMR_Lib/FMR_ConvPot.h"

#include <algorithm>
#include <cmath>

using iplug::sample;

namespace
{
  // Ordre = EParams du VST3 autonome (hors footswitch). Noms stables : ne jamais les renommer.
  constexpr const char* kParamNames[] = { "gain", "tone", "volume", "type",  "footsw"};

  // Valeurs initiales de NeuralDrive.cpp, normalisées 0..1.
  // valeurs redondantes avec Parameters dans NeuralDriveDPS.h ! Est-ce que l'on peut se passer de l'un ou de l'autres ?
  constexpr float kParamDefaults[] = { 0.3f, 0.666f, 0.5f, 0, 1 };

  inline float Clamp01(float val) { return std::clamp(val, 0.0f, 1.0f); }
  inline int Steps(float val, int n) { return static_cast<int>(std::lround(Clamp01(val) * n)); }
}

NeuralDriveDSP::NeuralDriveDSP()
{
  mDrive = std::make_unique<ND_NeuralDrive>();
  mRate = std::make_unique<FMR_RateAdapter<sample>>();
}

NeuralDriveDSP::~NeuralDriveDSP() = default;

void NeuralDriveDSP::Reset(double sampleRate, int blockSize)
{
  // Le moteur tourne à 48 kHz ; le resampler adapte la fréquence du host.
  mRate->Init(sampleRate, std::max(blockSize, 64));
  ResetEngine();
}

void NeuralDriveDSP::ResetEngine()
{
  InitFilter(&filterGain, 10.0f, LP_1st_order, 1.0f);
  InitFilter(&filterTone, 10.0f, LP_1st_order, 1.0f);
  InitFilter(&filterVolume, 10.0f, LP_1st_order, 1.0f);

  currentGain = 0.0f;
  currentTone = 0.0f;
  currentVolume = 0.0f;
}

int NeuralDriveDSP::GetLatency() const
{
  return mRate->Latency();
}

void NeuralDriveDSP::SetLed(int led, float color, float value, int decay)
{
    pedalLed[led].color = color;
    pedalLed[led].value = value;
    pedalLed[led].decay = decay;
}

float NeuralDriveDSP::GetLedColor(int led)
{
    return pedalLed[led].color;
}

float NeuralDriveDSP::GetLedValue(int led)
{
    return pedalLed[led].value;
}

int NeuralDriveDSP::GetLedDecay(int led)
{
    return pedalLed[led].decay;
}

const char* NeuralDriveDSP::ParamName(int k) const
{
  return (k >= 0 && k < NlDe_kNumParams) ? kParamNames[k] : "";
}

float NeuralDriveDSP::ParamDefault(int k) const
{
  return (k >= 0 && k < NlDe_kNumParams) ? kParamDefaults[k] : 0.5f;
}

void NeuralDriveDSP::SetParam(int k, float val)
{
  switch (k)
  {
    case NlDe_kGain:	mParams.gain = 0.1f + Clamp01(val) * (0.999f - 0.1f); break;
    case NlDe_kTone:	mParams.tone = PotCurve_0_23[static_cast<unsigned short int>(Steps(val, 4095))]; break;
    case NlDe_kVolume:	mParams.volume = PotCurve_0_23[static_cast<unsigned short int>(Steps(val, 4095))]; break;
    case NlDe_kType:	mParams.type = Steps(val, 7); break;
    case NlDe_kFootSw:	mParams.footSw = Steps(val, 1); break;
    default: break;
  }
}

void NeuralDriveDSP::ProcessBlock( sample** inputs, sample** outputs, int nFrames, int nChans )
{
  if (mRate->Active())
  {
    // Host -> 48 kHz -> moteur -> host, par tranches <= MaxBlock().
    for (int done = 0; done < nFrames; )
    {
      const int n = std::min(nFrames - done, mRate->MaxBlock());

      sample* in[ND_NEURAL_DRIVE_NB_CHANNELS];
      sample* out[ND_NEURAL_DRIVE_NB_CHANNELS];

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

void NeuralDriveDSP::levelColorLed(int led, float level, float fullScale, float greenAt, float orangeAt)
{
  
  const float normalized = std::clamp(level / fullScale, 0.0f, 1.0f);
  
  if (normalized < 0.005f)	pedalLed[led].value = 0.0f;	// éteinte
  else					    pedalLed[led].value = 1.0f;	// allumée

  if (normalized < greenAt)			pedalLed[led].color = LedVerte;
  else if (normalized < orangeAt)	pedalLed[led].color = LedOrange;
  else								pedalLed[led].color = LedRouge;

  if( displayedLed )	pedalLed[led].decay = LedDecay;
  else  				pedalLed[led].decay = 0;
}

void NeuralDriveDSP::ProcessEngine(sample** inputs, sample** outputs, int nFrames, int nChans, const Parameters& params)
{
  float inputPeak = 0.0f;

  mDrive->Request(params.type);

  for (int s = 0; s < nFrames; s++)
  {
    currentGain = Filter1st(&filterGain, params.gain);
    currentTone = Filter1st(&filterTone, params.tone);
    currentVolume = Filter1st(&filterVolume, params.volume);

    mDrive->Tick();
    mDrive->SetEQ(currentTone);

    for (int c = 0; c < nChans; c++)
    {
      if( params.footSw == 1 )
	  {
        SetLed(NlDe_kCtrlLED, LedRouge, 1.0f, 0);
	    const float input = inputs[c][s];
        inputPeak = std::max(inputPeak, std::fabs(input));
	    levelColorLed(NlDe_kCtrlInputLED, inputPeak, 4.5f, moins9dB, moins3dB);

	  	outputs[c][s] = currentVolume * mDrive->Process(c, std::clamp(input, -4.5f, 4.5f), currentGain);;
	  }
      else
      {
        outputs[c][s] = inputs[c][s];
        SetLed(NlDe_kCtrlLED, LedRouge, 0.0f, 0);
        SetLed(NlDe_kCtrlInputLED, LedVerte, 0.0f, 0);
      }
    }
  }
}
