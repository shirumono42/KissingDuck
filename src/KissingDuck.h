#pragma once

#include "IPlug_include_in_plug_hdr.h"
#include "dsp/Envelope.h"
#include "dsp/TriggerDetector.h"
#include "dsp/Timing.h"
#include "visualization/ScopeBuffer.h"

#include <array>
#include <atomic>

static_assert(std::atomic<double>::is_always_lock_free,
              "Audio/UI parameter exchange must be lock-free on Windows x64.");
static_assert(std::atomic<std::size_t>::is_always_lock_free,
              "Envelope point count exchange must be lock-free on Windows x64.");

constexpr int kNumPresets = 1;

enum EParams
{
  kAmount = 0,
  kTriggerMode,
  kLength,
  kSmooth,
  kStartOffset,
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

using namespace iplug;
using namespace igraphics;

class KissingDuck final : public Plugin
{
public:
  explicit KissingDuck(const InstanceInfo& info);
  void OnIdle() override;
  void OnUIOpen() override;
  bool SerializeState(IByteChunk& chunk) const override;
  int UnserializeState(const IByteChunk& chunk, int startPos) override;

  void SetEnvelopePointsFromUI(const kissingduck::dsp::EnvelopePoint* points,
                               std::size_t count) noexcept;

#if IPLUG_DSP
  void OnReset() override;
  void GetBusName(ERoute direction, int busIdx, int nBuses, WDL_String& name) const override;
  void ProcessMidiMsg(const IMidiMsg& message) override;
  void ProcessBlock(sample** inputs, sample** outputs, int nFrames) override;
#endif

private:
  static constexpr int kMaximumMidiTriggersPerBlock = 128;
  static constexpr int kStatusControlTag = 1000;
  static constexpr int kEnvelopeControlTag = 1001;
  static constexpr int kEnvelopePresetControlTag = 1002;

  void syncEnvelopeFromUI() noexcept;
  void updateEnvelopeControlFromState();

  kissingduck::dsp::Envelope mEnvelope;
  kissingduck::dsp::EnvelopeRunner mRunner;
  kissingduck::dsp::GainSmoother mSmoother;
  kissingduck::dsp::TriggerDetector mAudioTrigger;
  kissingduck::visualization::ScopeBuffer mScope;
  std::array<int, kMaximumMidiTriggersPerBlock> mMidiTriggerOffsets {};
  int mMidiTriggerCount = 0;
  std::atomic<unsigned int> mDroppedMidiTriggers {0};
  std::array<std::atomic<double>, kissingduck::dsp::kMaxEnvelopePoints> mEnvelopePositions {};
  std::array<std::atomic<double>, kissingduck::dsp::kMaxEnvelopePoints> mEnvelopeGains {};
  std::array<std::atomic<double>, kissingduck::dsp::kMaxEnvelopePoints> mEnvelopeHandlePositions {};
  std::array<std::atomic<double>, kissingduck::dsp::kMaxEnvelopePoints> mEnvelopeHandleGains {};
  std::atomic<std::size_t> mEnvelopePointCount {0};
  std::atomic<bool> mSidechainConnected {false};
  std::atomic<double> mCurrentGain {1.0};
  bool mDiagnosticsStarted = false;
  bool mLastLoggedSidechainState = false;
  double mLastVisualizationPhase = 1.0;
};
