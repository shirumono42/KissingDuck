#pragma once

namespace kissingduck::dsp
{
enum class MusicalLength
{
  Sixteenth = 0,
  Eighth,
  Quarter,
  Half,
  Bar,
};

double lengthInQuarterNotes(MusicalLength length, int timeSignatureNumerator,
                            int timeSignatureDenominator) noexcept;
}
