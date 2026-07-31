#include "ui/EnvelopePresetControl.h"

#include "dsp/Envelope.h"

#include <algorithm>
#include <utility>

namespace kissingduck::ui
{
using namespace iplug::igraphics;

namespace
{
const IColor kPanelColor {255, 19, 28, 37};
const IColor kCardColor {255, 27, 39, 51};
const IColor kSelectedCardColor {255, 47, 71, 82};
const IColor kBorderColor {255, 61, 82, 95};
const IColor kSelectedBorderColor {255, 255, 190, 92};
const IColor kCurveColor {255, 92, 229, 190};
const IColor kTextColor {255, 232, 239, 245};
const IColor kMutedColor {255, 143, 158, 171};
constexpr float kCardGap = 8.0f;
}

EnvelopePresetControl::EnvelopePresetControl(const IRECT& bounds, SelectCallback callback)
  : IControl(bounds)
  , mCallback(std::move(callback))
{
  SetTooltip("Click a shape to replace the gain envelope");
}

void EnvelopePresetControl::ClearSelection()
{
  if(mSelectedPreset >= 0)
  {
    mSelectedPreset = -1;
    SetDirty(false);
  }
}

void EnvelopePresetControl::Draw(IGraphics& graphics)
{
  graphics.FillRoundRect(kPanelColor, mRECT, 8.0f);
  for(std::size_t index = 0; index < kissingduck::dsp::envelopePresetCount(); ++index)
  {
    const auto card = cardBounds(index);
    const bool selected = static_cast<int>(index) == mSelectedPreset;
    graphics.FillRoundRect(selected ? kSelectedCardColor : kCardColor, card, 7.0f);
    graphics.DrawRoundRect(selected ? kSelectedBorderColor : kBorderColor, card, 7.0f,
                           nullptr, selected ? 1.8f : 1.0f);

    const auto& preset = kissingduck::dsp::envelopePreset(index);
    graphics.DrawText(IText(12.0f, selected ? kSelectedBorderColor : kTextColor,
                            "Roboto-Regular", EAlign::Near),
                      preset.name, IRECT(card.L + 9.0f, card.T + 5.0f, card.R - 9.0f, card.T + 22.0f));
    graphics.DrawText(IText(9.5f, kMutedColor, "Roboto-Regular", EAlign::Near),
                      preset.description,
                      IRECT(card.L + 9.0f, card.B - 17.0f, card.R - 9.0f, card.B - 4.0f));
    drawThumbnail(graphics, IRECT(card.L + 9.0f, card.T + 24.0f, card.R - 9.0f, card.B - 20.0f),
                  preset);
  }
}

void EnvelopePresetControl::OnMouseDown(float x, float y, const IMouseMod&)
{
  const int selected = hitTest(x, y);
  if(selected < 0)
    return;

  mSelectedPreset = selected;
  if(mCallback)
    mCallback(kissingduck::dsp::envelopePreset(static_cast<std::size_t>(selected)));
  SetDirty(false);
}

IRECT EnvelopePresetControl::cardBounds(std::size_t index) const noexcept
{
  const std::size_t count = kissingduck::dsp::envelopePresetCount();
  const float available = mRECT.W() - (kCardGap * static_cast<float>(count - 1));
  const float width = available / static_cast<float>(count);
  const float left = mRECT.L + (static_cast<float>(index) * (width + kCardGap));
  return IRECT(left, mRECT.T, left + width, mRECT.B);
}

int EnvelopePresetControl::hitTest(float x, float y) const noexcept
{
  for(std::size_t index = 0; index < kissingduck::dsp::envelopePresetCount(); ++index)
  {
    const auto card = cardBounds(index);
    if(x >= card.L && x <= card.R && y >= card.T && y <= card.B)
      return static_cast<int>(index);
  }
  return -1;
}

void EnvelopePresetControl::drawThumbnail(IGraphics& graphics, const IRECT& bounds,
                                           const kissingduck::dsp::EnvelopePreset& preset) const
{
  kissingduck::dsp::Envelope envelope;
  if(!envelope.setPoints(preset.points.data(), preset.pointCount))
    return;

  graphics.DrawLine(kBorderColor.WithOpacity(0.65f), bounds.L, bounds.B, bounds.R, bounds.B,
                    nullptr, 0.7f);
  constexpr int segments = 48;
  float previousX = bounds.L;
  float previousY = bounds.B - (bounds.H() * static_cast<float>(envelope.evaluate(0.0)));
  for(int index = 1; index <= segments; ++index)
  {
    const double phase = static_cast<double>(index) / segments;
    const float x = bounds.L + (bounds.W() * static_cast<float>(phase));
    const float y = bounds.B - (bounds.H() * static_cast<float>(envelope.evaluate(phase)));
    graphics.DrawLine(kCurveColor, previousX, previousY, x, y, nullptr, 1.8f);
    previousX = x;
    previousY = y;
  }
}
}
