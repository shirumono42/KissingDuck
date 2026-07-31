#include "dsp/EnvelopePresets.h"

#include <array>
#include <cassert>

namespace kissingduck::dsp
{
namespace
{
constexpr std::array<EnvelopePreset, 4> kPresets {{
  {
    "PUMP",
    "Classic recovery",
    {{{0.0, 0.22, 0.0, 0.22},
      {0.18, 0.22, 0.09, 0.22},
      {1.0, 1.0, 0.59, 0.98}}},
    3,
  },
  {
    "TIGHT",
    "Fast release",
    {{{0.0, 0.08, 0.0, 0.08},
      {0.08, 0.08, 0.04, 0.08},
      {0.45, 0.95, 0.20, 0.90},
      {1.0, 1.0, 0.73, 1.0}}},
    4,
  },
  {
    "SWELL",
    "Rounded movement",
    {{{0.0, 0.36, 0.0, 0.36},
      {0.24, 0.17, 0.12, 0.22},
      {0.72, 0.90, 0.48, 0.62},
      {1.0, 1.0, 0.87, 0.98}}},
    4,
  },
  {
    "GATE",
    "Late recovery",
    {{{0.0, 0.05, 0.0, 0.05},
      {0.22, 0.05, 0.11, 0.05},
      {0.31, 0.96, 0.265, 0.55},
      {1.0, 1.0, 0.66, 1.0}}},
    4,
  },
}};
}

std::size_t envelopePresetCount() noexcept
{
  return kPresets.size();
}

const EnvelopePreset& envelopePreset(std::size_t index) noexcept
{
  assert(index < kPresets.size());
  return kPresets[index < kPresets.size() ? index : 0];
}
}
