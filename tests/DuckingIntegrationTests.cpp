#include "dsp/Envelope.h"
#include "dsp/TriggerDetector.h"

#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
void requireNear(double actual, double expected, const char* message)
{
  if(std::abs(actual - expected) > 1.0e-12)
  {
    std::cerr << "FAILED: " << message << " (actual=" << actual
              << ", expected=" << expected << ")\n";
    std::exit(EXIT_FAILURE);
  }
}
}

int main()
{
  using namespace kissingduck::dsp;

  constexpr double sampleRate = 1000.0;
  Envelope envelope;
  const std::array<EnvelopePoint, 2> points {{{0.0, 0.0, 0.0, 0.0},
                                                {1.0, 1.0, 0.5, 0.5}}};
  if(!envelope.setPoints(points.data(), points.size()))
    return EXIT_FAILURE;

  TriggerDetector detector;
  detector.reset(sampleRate);
  detector.configure({-6.0, 6.0, 0.0});

  EnvelopeRunner runner;
  runner.reset(sampleRate);
  runner.setLengthSeconds(0.010);
  runner.setAmount(1.0);

  GainSmoother smoother;
  smoother.reset(sampleRate, 0.0, 1.0);

  std::array<double, 16> output {};
  for(std::size_t sample = 0; sample < output.size(); ++sample)
  {
    const double sidechain = sample == 3 ? 1.0 : 0.0;
    if(detector.processSample(sidechain, 0.0))
      runner.triggerAfterSamples(2);
    output[sample] = smoother.process(runner.process(envelope));
  }

  requireNear(output[0], 1.0, "main signal is dry before the trigger");
  requireNear(output[2], 1.0, "sample immediately before trigger is dry");
  requireNear(output[3], 1.0, "first offset sample is dry");
  requireNear(output[4], 1.0, "second offset sample is dry");
  requireNear(output[5], 0.0, "ducking begins at the exact delayed sample");
  requireNear(output[6], 0.1, "envelope advances one sample at a time");
  requireNear(output[15], 1.0, "gain returns to unity at envelope end");

  std::cout << "Ducking integration test passed\n";
  return EXIT_SUCCESS;
}
