#include "dsp/Envelope.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace kissingduck::dsp
{
namespace
{
constexpr double kMinimumLengthSeconds = 1.0 / 192000.0;

double clamp01(double value) noexcept
{
  return std::clamp(value, 0.0, 1.0);
}

double shapeSegment(double phase, double tension) noexcept
{
  const double clampedTension = std::clamp(tension, -1.0, 1.0);
  const double exponent = std::exp2(-clampedTension * 4.0);
  return std::pow(clamp01(phase), exponent);
}
}

Envelope::Envelope() noexcept
{
  constexpr std::array<EnvelopePoint, 3> defaultPoints {{
    {0.0, 0.25, 0.0},
    {0.18, 0.25, 0.0},
    {1.0, 1.0, 0.35},
  }};
  const bool accepted = setPoints(defaultPoints.data(), defaultPoints.size());
  assert(accepted);
}

bool Envelope::setPoints(const EnvelopePoint* points, std::size_t count) noexcept
{
  if(points == nullptr || count < 2 || count > kMaxEnvelopePoints)
    return false;
  if(points[0].position != 0.0 || points[count - 1].position != 1.0)
    return false;

  for(std::size_t index = 0; index < count; ++index)
  {
    const auto& candidate = points[index];
    if(!std::isfinite(candidate.position) || !std::isfinite(candidate.gain)
       || !std::isfinite(candidate.tension) || candidate.position < 0.0
       || candidate.position > 1.0 || candidate.gain < 0.0 || candidate.gain > 1.0
       || candidate.tension < -1.0 || candidate.tension > 1.0)
      return false;
    if(index > 0 && candidate.position <= points[index - 1].position)
      return false;
  }

  std::copy_n(points, count, mPoints.begin());
  mSize = count;
  return true;
}

double Envelope::evaluate(double phase) const noexcept
{
  assert(mSize >= 2);
  if(phase <= 0.0)
    return mPoints.front().gain;
  if(phase >= 1.0)
    return mPoints[mSize - 1].gain;

  for(std::size_t rightIndex = 1; rightIndex < mSize; ++rightIndex)
  {
    const auto& right = mPoints[rightIndex];
    if(phase <= right.position)
    {
      const auto& left = mPoints[rightIndex - 1];
      const double segmentPhase = (phase - left.position) / (right.position - left.position);
      const double shaped = shapeSegment(segmentPhase, right.tension);
      return left.gain + ((right.gain - left.gain) * shaped);
    }
  }
  return mPoints[mSize - 1].gain;
}

const EnvelopePoint& Envelope::point(std::size_t index) const noexcept
{
  assert(index < mSize);
  return mPoints[index];
}

void GainSmoother::reset(double sampleRate, double smoothingMilliseconds, double value) noexcept
{
  mSampleRate = std::max(1.0, sampleRate);
  mMilliseconds = std::max(0.0, smoothingMilliseconds);
  mCurrent = clamp01(value);
  updateCoefficient();
}

void GainSmoother::setSmoothingMilliseconds(double milliseconds) noexcept
{
  mMilliseconds = std::max(0.0, milliseconds);
  updateCoefficient();
}

double GainSmoother::process(double target) noexcept
{
  const double clampedTarget = clamp01(target);
  if(mCoefficient == 0.0)
    mCurrent = clampedTarget;
  else
    mCurrent = clampedTarget + (mCoefficient * (mCurrent - clampedTarget));
  return mCurrent;
}

void GainSmoother::updateCoefficient() noexcept
{
  if(mMilliseconds <= 0.0)
  {
    mCoefficient = 0.0;
    return;
  }
  const double samples = mSampleRate * mMilliseconds * 0.001;
  mCoefficient = std::exp(-1.0 / std::max(1.0, samples));
}

void EnvelopeRunner::reset(double sampleRate) noexcept
{
  mSampleRate = std::max(1.0, sampleRate);
  mPhase = 1.0;
  mPendingSamples = 0;
  mActive = false;
  setLengthSeconds(mLengthSeconds);
}

void EnvelopeRunner::setLengthSeconds(double seconds) noexcept
{
  mLengthSeconds = std::max(kMinimumLengthSeconds, seconds);
  mPhaseIncrement = 1.0 / (mSampleRate * mLengthSeconds);
}

void EnvelopeRunner::setAmount(double normalizedAmount) noexcept
{
  mAmount = clamp01(normalizedAmount);
}

void EnvelopeRunner::trigger() noexcept
{
  triggerAfterSamples(0);
}

void EnvelopeRunner::triggerAfterSamples(int delaySamples) noexcept
{
  mPhase = 0.0;
  mPendingSamples = std::max(0, delaySamples);
  mActive = true;
}

void EnvelopeRunner::stop() noexcept
{
  mPhase = 1.0;
  mPendingSamples = 0;
  mActive = false;
}

double EnvelopeRunner::process(const Envelope& envelope) noexcept
{
  if(!mActive)
    return 1.0;
  if(mPendingSamples > 0)
  {
    --mPendingSamples;
    return 1.0;
  }

  const double envelopeGain = envelope.evaluate(mPhase);
  const double outputGain = 1.0 - (mAmount * (1.0 - envelopeGain));
  mPhase += mPhaseIncrement;
  if(mPhase >= 1.0)
  {
    mPhase = 1.0;
    mActive = false;
  }
  return outputGain;
}
}
