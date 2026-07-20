#include "dsp/TriggerDetector.h"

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
}

int main()
{
  using namespace kissingduck::dsp;

  TriggerDetector detector;
  detector.reset(1000.0);
  detector.configure({-6.0, 6.0, 3.0});

  expect(!detector.processSample(0.50, 0.1), "signal below threshold does not trigger");
  expect(detector.processSample(0.51, 0.1), "threshold crossing triggers at the current sample");
  expect(detector.state() == TriggerState::HoldOff, "detector enters hold-off");
  expect(detector.remainingHoldOffSamples() == 3, "hold-off is converted to exact samples");
  expect(!detector.processSample(0.9, 0.9), "first hold-off sample cannot retrigger");
  expect(!detector.processSample(0.9, 0.9), "second hold-off sample cannot retrigger");
  expect(!detector.processSample(0.9, 0.9), "third hold-off sample cannot retrigger");
  expect(detector.state() == TriggerState::HoldOff, "state remains hold-off through final protected sample");
  expect(!detector.processSample(0.9, 0.9), "high signal must release before retrigger");
  expect(detector.state() == TriggerState::WaitingForRelease, "detector waits for hysteresis release");

  expect(!detector.processSample(0.3, 0.1), "signal above release level stays disarmed");
  expect(!detector.processSample(0.24, 0.1), "signal below release level rearms without triggering");
  expect(detector.state() == TriggerState::Armed, "detector is rearmed");
  expect(detector.processSample(0.1, -0.6), "absolute right-channel peak can trigger");

  detector.reset(48000.0);
  detector.configure({0.0, 0.0, 0.0});
  expect(detector.processSample(1.0, 0.0), "zero hold-off still triggers");
  expect(!detector.processSample(1.0, 0.0), "sustained signal does not repeatedly trigger");
  expect(!detector.processSample(0.0, 0.0), "release sample only rearms");
  expect(detector.processSample(1.0, 0.0), "next rising event retriggers");

  detector.reset(48000.0);
  detector.configure({-24.0, 6.0, 0.0});
  expect(!detector.processSample(std::numeric_limits<double>::quiet_NaN(),
                                 std::numeric_limits<double>::infinity()),
         "non-finite input is treated as silence");
  expect(std::isfinite(detector.currentLevel()), "reported level remains finite");

  if(failures == 0)
    std::cout << "All trigger detector tests passed.\n";
  return failures == 0 ? 0 : 1;
}
