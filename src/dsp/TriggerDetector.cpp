#include "dsp/TriggerDetector.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace kissingduck::dsp
{
namespace
{
double dbToAmplitude(double decibels) noexcept
{
  return std::pow(10.0, decibels / 20.0);
}

double sanitizeSample(double value) noexcept
{
  return std::isfinite(value) ? std::abs(value) : 0.0;
}
}

void TriggerDetector::reset(double sampleRate) noexcept
{
  mSampleRate = std::max(1.0, sampleRate);
  mCurrentLevel = 0.0;
  mHoldOffRemaining = 0;
  mState = TriggerState::Armed;
  updateDerivedValues();
}

void TriggerDetector::configure(const TriggerSettings& settings) noexcept
{
  mSettings.thresholdDb = std::clamp(settings.thresholdDb, -120.0, 0.0);
  mSettings.hysteresisDb = std::clamp(settings.hysteresisDb, 0.0, 60.0);
  mSettings.holdOffMilliseconds = std::clamp(settings.holdOffMilliseconds, 0.0, 10000.0);
  updateDerivedValues();
}

bool TriggerDetector::processSample(double left, double right) noexcept
{
  mCurrentLevel = std::max(sanitizeSample(left), sanitizeSample(right));

  if(mHoldOffRemaining > 0)
  {
    --mHoldOffRemaining;
    mState = TriggerState::HoldOff;
    return false;
  }

  if(mState == TriggerState::HoldOff)
    mState = mCurrentLevel <= mReleaseAmplitude ? TriggerState::Armed
                                                : TriggerState::WaitingForRelease;

  if(mState == TriggerState::WaitingForRelease)
  {
    if(mCurrentLevel <= mReleaseAmplitude)
      mState = TriggerState::Armed;
    return false;
  }

  if(mCurrentLevel >= mThresholdAmplitude)
  {
    mState = mHoldOffSamples > 0 ? TriggerState::HoldOff : TriggerState::WaitingForRelease;
    mHoldOffRemaining = mHoldOffSamples;
    return true;
  }
  return false;
}

void TriggerDetector::updateDerivedValues() noexcept
{
  mThresholdAmplitude = dbToAmplitude(mSettings.thresholdDb);
  mReleaseAmplitude = dbToAmplitude(mSettings.thresholdDb - mSettings.hysteresisDb);
  const double holdOff = mSampleRate * mSettings.holdOffMilliseconds * 0.001;
  mHoldOffSamples = static_cast<std::uint64_t>(std::max(0.0, std::round(holdOff)));
  mHoldOffRemaining = std::min(mHoldOffRemaining, mHoldOffSamples);
}
}
