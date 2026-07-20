#pragma once

#include "IPlug_include_in_plug_hdr.h"
#include "dsp/Envelope.h"
#include "dsp/TriggerDetector.h"

#include <array>
#include <atomic>

constexpr int kNumPresets = 1;

enum EParams
{
  kAmount = 0,
  kTriggerMode,
  kLength,
  kSmooth,
  kThreshold,
  kHysteresis,
  kHoldOff,
  kNumParams
};

enum class TriggerMode
{
  Repeat = 0,
  Sidechain,
  Midi,
  Input,
};

enum class EnvelopeLength
{
  Sixteenth = 0,
  Eighth,
  Quarter,
  Half,
  Bar,
};

using namespace iplug;
using namespace igraphics;

class SideContour final : public Plugin
{
public:
  explicit SideContour(const InstanceInfo& info);

#if IPLUG_DSP
  void OnReset() override;
  void GetBusName(ERoute direction, int busIdx, int nBuses, WDL_String& name) const override;
  void ProcessMidiMsg(const IMidiMsg& message) override;
  void ProcessBlock(sample** inputs, sample** outputs, int nFrames) override;
#endif

private:
  static constexpr int kMaximumMidiTriggersPerBlock = 128;

  sidecontour::dsp::Envelope mEnvelope;
  sidecontour::dsp::EnvelopeRunner mRunner;
  sidecontour::dsp::GainSmoother mSmoother;
  sidecontour::dsp::TriggerDetector mAudioTrigger;
  std::array<int, kMaximumMidiTriggersPerBlock> mMidiTriggerOffsets {};
  int mMidiTriggerCount = 0;
  std::atomic<unsigned int> mDroppedMidiTriggers {0};
};
