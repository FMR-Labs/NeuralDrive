#pragma once

#include "IPlug_include_in_plug_hdr.h"
#include "NeuralDriveDSP.h"

using namespace iplug;
using namespace igraphics;

const int kNumPresets = 1;

class NeuralDrive final : public Plugin
{
public:
  NeuralDrive(const InstanceInfo& info);
  ~NeuralDrive() override = default;

  void OnIdle() override;

#if IPLUG_DSP
  void ProcessBlock(sample** inputs, sample** outputs, int nFrames) override;
  void OnReset() override;

private:
  NeuralDriveDSP mDSP;
#endif
};
