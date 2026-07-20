#pragma once

#include <cstdint>

namespace kissingduck::dsp
{
struct TriggerSettings
{
  double thresholdDb = -24.0;
  double hysteresisDb = 6.0;
  double holdOffMilliseconds = 80.0;
};

enum class TriggerState
{
  Armed,
  WaitingForRelease,
  HoldOff,
};

class TriggerDetector
{
public:
  void reset(double sampleRate) noexcept;
  void configure(const TriggerSettings& settings) noexcept;

  bool processSample(double left, double right) noexcept;

  TriggerState state() const noexcept { return mState; }
  double currentLevel() const noexcept { return mCurrentLevel; }
  double thresholdAmplitude() const noexcept { return mThresholdAmplitude; }
  double releaseAmplitude() const noexcept { return mReleaseAmplitude; }
  std::uint64_t remainingHoldOffSamples() const noexcept { return mHoldOffRemaining; }

private:
  void updateDerivedValues() noexcept;

  double mSampleRate = 44100.0;
  TriggerSettings mSettings {};
  double mThresholdAmplitude = 0.0;
  double mReleaseAmplitude = 0.0;
  double mCurrentLevel = 0.0;
  std::uint64_t mHoldOffSamples = 0;
  std::uint64_t mHoldOffRemaining = 0;
  TriggerState mState = TriggerState::Armed;
};
}
