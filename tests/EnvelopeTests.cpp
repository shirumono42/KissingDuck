#include "dsp/Envelope.h"
#include "dsp/EnvelopePresets.h"

#include <array>
#include <cmath>
#include <iostream>
#include <limits>

namespace
{
int failures = 0;

void expect(bool condition, const char* message)
{
  if(!condition)
  {
    std::cerr << "FAIL: " << message << '\n';
    ++failures;
  }
}

void expectNear(double actual, double expected, double tolerance, const char* message)
{
  expect(std::abs(actual - expected) <= tolerance, message);
}
}

int main()
{
  using namespace kissingduck::dsp;

  Envelope envelope;
  const std::array<EnvelopePoint, 2> linear {{{0.0, 0.0, 0.0, 0.0},
                                                {1.0, 1.0, 0.5, 0.5}}};
  expect(envelope.setPoints(linear.data(), linear.size()), "valid envelope is accepted");
  expectNear(envelope.evaluate(-1.0), 0.0, 1.0e-12, "phase clamps below zero");
  expectNear(envelope.evaluate(0.5), 0.5, 1.0e-12, "linear midpoint is exact");
  expectNear(envelope.evaluate(2.0), 1.0, 1.0e-12, "phase clamps above one");

  const std::array<EnvelopePoint, 2> curved {{{0.0, 0.0, 0.0, 0.0},
                                                {1.0, 1.0, 0.5, 1.0}}};
  expect(envelope.setPoints(curved.data(), curved.size()), "curved envelope is accepted");
  expect(envelope.evaluate(0.25) > 0.25, "Bezier handle curves the segment upward");

  const std::array<EnvelopePoint, 2> horizontalCurve {{{0.0, 0.0, 0.0, 0.0},
                                                         {1.0, 1.0, 0.8, 0.5}}};
  expect(envelope.setPoints(horizontalCurve.data(), horizontalCurve.size()),
         "horizontal Bezier handle is accepted");
  expect(envelope.evaluate(0.5) < 0.5,
         "right-shifted Bezier handle delays the envelope response");

  const std::array<EnvelopePoint, 2> invalidOrder {{{0.0, 0.0, 0.0, 0.0},
                                                      {0.0, 1.0, 0.0, 0.5}}};
  expect(!envelope.setPoints(invalidOrder.data(), invalidOrder.size()), "duplicate positions are rejected");
  const std::array<EnvelopePoint, 2> invalidGain {{{0.0, 0.0, 0.0, 0.0},
                                                     {1.0, 1.1, 0.5, 0.5}}};
  expect(!envelope.setPoints(invalidGain.data(), invalidGain.size()), "out-of-range gain is rejected");
  const std::array<EnvelopePoint, 2> invalidHandle {{{0.0, 0.0, 0.0, 0.0},
                                                       {1.0, 1.0, 1.1, 0.5}}};
  expect(!envelope.setPoints(invalidHandle.data(), invalidHandle.size()),
         "handle outside its segment is rejected");

  expect(envelopePresetCount() >= 4, "multiple curve presets are available");
  for(std::size_t presetIndex = 0; presetIndex < envelopePresetCount(); ++presetIndex)
  {
    const auto& preset = envelopePreset(presetIndex);
    expect(envelope.setPoints(preset.points.data(), preset.pointCount),
           "each curve preset is a valid envelope");
  }

  envelope.setPoints(linear.data(), linear.size());
  EnvelopeRunner runner;
  runner.reset(100.0);
  runner.setLengthSeconds(1.0);
  runner.setAmount(0.5);
  runner.trigger();
  expectNear(runner.process(envelope), 0.5, 1.0e-12, "amount blends envelope with unity");
  for(int sample = 1; sample < 100; ++sample)
    runner.process(envelope);
  expect(!runner.isActive(), "runner stops at envelope end");
  expectNear(runner.process(envelope), 1.0, 1.0e-12, "inactive runner returns unity");

  runner.reset(100.0);
  runner.setLengthSeconds(1.0);
  runner.setAmount(1.0);
  runner.triggerAfterSamples(2);
  expectNear(runner.process(envelope), 1.0, 1.0e-12, "offset keeps first sample dry");
  expectNear(runner.process(envelope), 1.0, 1.0e-12, "offset keeps second sample dry");
  expectNear(runner.process(envelope), 0.0, 1.0e-12, "envelope starts after exact offset");

  GainSmoother smoother;
  smoother.reset(1000.0, 0.0, 1.0);
  expectNear(smoother.process(0.0), 0.0, 1.0e-12, "zero smoothing responds immediately");
  smoother.reset(1000.0, 10.0, 1.0);
  const double first = smoother.process(0.0);
  expect(first > 0.0 && first < 1.0, "smoothing produces a finite transition");
  for(int sample = 0; sample < 100; ++sample)
    smoother.process(0.0);
  expect(smoother.current() < 0.001, "smoothing converges to target");

  if(failures == 0)
    std::cout << "All envelope DSP tests passed.\n";
  return failures == 0 ? 0 : 1;
}
