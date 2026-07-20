#include "dsp/Timing.h"

namespace kissingduck::dsp
{
double lengthInQuarterNotes(MusicalLength length, int numerator, int denominator) noexcept
{
  switch(length)
  {
    case MusicalLength::Sixteenth: return 0.25;
    case MusicalLength::Eighth: return 0.5;
    case MusicalLength::Quarter: return 1.0;
    case MusicalLength::Half: return 2.0;
    case MusicalLength::Bar:
    {
      if(numerator <= 0 || denominator <= 0)
        return 4.0;
      return static_cast<double>(numerator) * 4.0 / static_cast<double>(denominator);
    }
  }
  return 1.0;
}
}
