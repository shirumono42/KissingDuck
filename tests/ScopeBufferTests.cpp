#include "visualization/ScopeBuffer.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
void require(bool condition, const char* message)
{
  if(!condition)
  {
    std::cerr << "FAILED: " << message << '\n';
    std::exit(EXIT_FAILURE);
  }
}

bool near(float left, float right, float tolerance = 1.0e-5f)
{
  return std::abs(left - right) <= tolerance;
}
}

int main()
{
  using kissingduck::visualization::ScopeBuffer;
  using kissingduck::visualization::kScopeSamples;

  ScopeBuffer scope;
  scope.Reset(3000.0);
  scope.Push(0.5, -0.25, true, 0.125, true);
  auto snapshot = scope.Snapshot();
  require(snapshot.validSamples == 1, "first sample is available");
  require(near(snapshot.trigger[0], 0.5f), "trigger sample is preserved");
  require(near(snapshot.output[0], -0.25f), "output sample is preserved");
  require(snapshot.triggerEvents[0], "trigger marker is preserved");
  require(snapshot.thresholdVisible && near(snapshot.threshold, 0.125f),
          "threshold state is preserved");

  scope.Push(std::numeric_limits<double>::quiet_NaN(),
             std::numeric_limits<double>::infinity(), false, 0.25, false);
  snapshot = scope.Snapshot();
  require(near(snapshot.trigger[1], 0.0f) && near(snapshot.output[1], 0.0f),
          "non-finite samples are sanitized");
  require(!snapshot.thresholdVisible, "threshold can be hidden");

  scope.Reset(3000.0);
  for(std::size_t index = 0; index < 300; ++index)
    scope.Push(static_cast<double>(index) / 300.0, 0.0, false, 0.0, false);
  snapshot = scope.Snapshot();
  require(snapshot.validSamples == kScopeSamples, "snapshot uses fixed capacity");
  require(near(snapshot.trigger.front(), 44.0f / 300.0f),
          "oldest samples are overwritten");
  require(near(snapshot.trigger.back(), 299.0f / 300.0f),
          "newest sample is retained");

  std::cout << "Scope buffer tests passed\n";
  return EXIT_SUCCESS;
}
