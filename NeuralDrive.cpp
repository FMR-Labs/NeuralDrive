
#include "NeuralDrive.h"

#include "IPlug_include_in_plug_src.h"
#include "IControls.h"

#include "NeuralDriveGUI.h"
#include "../FMR_Library/FMR_NeuralDrive/FMR_NeuralDrive.h"
#include "../FMR_Library/FMR_Lib/FMR_ConvPot.h"

#include <algorithm>

// utiliser struct Parameters et NeuralDriveDSP::SetParam pour ne pas dupliquer les infos ?
NeuralDrive::NeuralDrive(const InstanceInfo& info) : iplug::Plugin(info, MakeConfig(NlDe_kNumParams, kNumPresets))
{
  GetParam(NlDe_kGain)->InitDouble("Gain", 0.3, 0.1, 0.999, 0.001);
  GetParam(NlDe_kTone)->InitInt("Tone", 2730, 0, 4095);
  GetParam(NlDe_kVolume)->InitInt("Volume", 2048, 0, 4095);

  GetParam(NlDe_kType)->InitInt("Type", 0, 0, 7);
  
  GetParam(NlDe_kFootSw)->InitInt("Foot Switch", 1, 0, 1);
  
#if IPLUG_EDITOR
  mMakeGraphicsFunc = [&]()
  {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
  };

  mLayoutFunc = [&](IGraphics* pGraphics)
  {
    pGraphics->AttachCornerResizer(EUIResizerMode::Scale, false);
    pGraphics->AttachPanelBackground(COLOR_GRAY);
    NeuralDriveGUI::Build(pGraphics, 0.f, 0.f, 0, true);
	mDSP.setDisplayedLed(true);
  };
#endif
}

void NeuralDrive::OnIdle()
{
#if IPLUG_EDITOR
  if (!GetUI()) return;
  
  for(int l = 0; l < NlDe_kNumLeds ; l++ )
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

void NeuralDrive::OnReset()
{
  mDSP.Reset(GetSampleRate(), std::max(GetBlockSize(), 64));
  SetLatency(mDSP.GetLatency());
}

void NeuralDrive::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
  const int nChans = std::min(NOutChansConnected(),ND_NEURAL_DRIVE_NB_CHANNELS);

  // Conversion unique : NeuralDriveDSP::SetParam (partagée avec le board).
  // lecture de tous les knobs et conversion (mise à l'échelle)
  for (int k = 0; k < mDSP.NumParams(); k++)
    mDSP.SetParam(k, static_cast<float>(GetParam(k)->GetNormalized()));

  mDSP.ProcessBlock(inputs, outputs, nFrames, nChans);  
}

#endif
