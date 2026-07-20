#include "dsp/Timing.h"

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
  using kissingduck::dsp::MusicalLength;
  using kissingduck::dsp::lengthInQuarterNotes;

  requireNear(lengthInQuarterNotes(MusicalLength::Sixteenth, 4, 4), 0.25,
              "sixteenth note is independent of time signature");
  requireNear(lengthInQuarterNotes(MusicalLength::Half, 7, 8), 2.0,
              "half note is independent of time signature");
  requireNear(lengthInQuarterNotes(MusicalLength::Bar, 4, 4), 4.0,
              "4/4 bar has four quarter notes");
  requireNear(lengthInQuarterNotes(MusicalLength::Bar, 5, 4), 5.0,
              "5/4 bar has five quarter notes");
  requireNear(lengthInQuarterNotes(MusicalLength::Bar, 7, 8), 3.5,
              "7/8 bar has three and a half quarter notes");
  requireNear(lengthInQuarterNotes(MusicalLength::Bar, 6, 8), 3.0,
              "6/8 bar has three quarter notes");
  requireNear(lengthInQuarterNotes(MusicalLength::Bar, 0, 0), 4.0,
              "invalid host time signature uses safe 4/4 fallback");

  std::cout << "Timing tests passed\n";
  return EXIT_SUCCESS;
}
