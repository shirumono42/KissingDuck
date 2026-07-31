#pragma once

#include "IControl.h"
#include "dsp/EnvelopePresets.h"

#include <functional>

namespace kissingduck::ui
{
class EnvelopePresetControl final : public iplug::igraphics::IControl
{
public:
  using SelectCallback = std::function<void(const kissingduck::dsp::EnvelopePreset&)>;

  EnvelopePresetControl(const iplug::igraphics::IRECT& bounds, SelectCallback callback);

  void ClearSelection();
  void Draw(iplug::igraphics::IGraphics& graphics) override;
  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& modifiers) override;

private:
  iplug::igraphics::IRECT cardBounds(std::size_t index) const noexcept;
  int hitTest(float x, float y) const noexcept;
  void drawThumbnail(iplug::igraphics::IGraphics& graphics,
                     const iplug::igraphics::IRECT& bounds,
                     const kissingduck::dsp::EnvelopePreset& preset) const;

  SelectCallback mCallback;
  int mSelectedPreset = 0;
};
}
