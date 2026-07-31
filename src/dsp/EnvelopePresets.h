#pragma once

#include "dsp/Envelope.h"

#include <array>
#include <cstddef>

namespace kissingduck::dsp
{
constexpr std::size_t kEnvelopePresetPointCapacity = 5;

struct EnvelopePreset
{
  const char* name = "";
  const char* description = "";
  std::array<EnvelopePoint, kEnvelopePresetPointCapacity> points {};
  std::size_t pointCount = 0;
};

std::size_t envelopePresetCount() noexcept;
const EnvelopePreset& envelopePreset(std::size_t index) noexcept;
}
