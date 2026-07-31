#pragma once

#include <array>
#include <cstddef>

namespace kissingduck::dsp
{
constexpr std::size_t kMaxEnvelopePoints = 32;

struct EnvelopePoint
{
  double position = 0.0;
  double gain = 1.0;
  // The control point for the quadratic Bezier segment that ends at this node.
  // The first node has no incoming segment, so its handle is ignored.
  double handlePosition = 0.0;
  double handleGain = 1.0;
};

class Envelope
{
public:
  Envelope() noexcept;

  bool setPoints(const EnvelopePoint* points, std::size_t count) noexcept;
  double evaluate(double phase) const noexcept;
  std::size_t size() const noexcept { return mSize; }
  const EnvelopePoint& point(std::size_t index) const noexcept;

private:
  std::array<EnvelopePoint, kMaxEnvelopePoints> mPoints {};
  std::size_t mSize = 0;
};

class GainSmoother
{
public:
  void reset(double sampleRate, double smoothingMilliseconds, double value = 1.0) noexcept;
  void setSmoothingMilliseconds(double milliseconds) noexcept;
  double process(double target) noexcept;
  double current() const noexcept { return mCurrent; }

private:
  void updateCoefficient() noexcept;

  double mSampleRate = 44100.0;
  double mMilliseconds = 3.0;
  double mCoefficient = 0.0;
  double mCurrent = 1.0;
};

class EnvelopeRunner
{
public:
  void reset(double sampleRate) noexcept;
  void setLengthSeconds(double seconds) noexcept;
  void setAmount(double normalizedAmount) noexcept;
  void trigger() noexcept;
  void triggerAfterSamples(int delaySamples) noexcept;
  void stop() noexcept;
  double process(const Envelope& envelope) noexcept;

  bool isActive() const noexcept { return mActive; }
  double phase() const noexcept { return mPhase; }

private:
  double mSampleRate = 44100.0;
  double mLengthSeconds = 0.5;
  double mPhaseIncrement = 1.0 / 22050.0;
  double mPhase = 1.0;
  double mAmount = 0.75;
  int mPendingSamples = 0;
  bool mActive = false;
};
}
