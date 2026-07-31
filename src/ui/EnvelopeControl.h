#pragma once

#include "IControl.h"
#include "dsp/Envelope.h"
#include "visualization/ScopeBuffer.h"

#include <functional>
#include <vector>

namespace kissingduck::ui
{
class EnvelopeControl final : public iplug::igraphics::IControl
{
public:
  using ChangeCallback = std::function<void(const kissingduck::dsp::EnvelopePoint*, std::size_t)>;

  EnvelopeControl(const iplug::igraphics::IRECT& bounds, ChangeCallback callback,
                  const kissingduck::visualization::ScopeBuffer* scope);

  void SetPoints(const kissingduck::dsp::EnvelopePoint* points, std::size_t count);
  void Draw(iplug::igraphics::IGraphics& graphics) override;
  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& modifiers) override;
  void OnMouseDrag(float x, float y, float deltaX, float deltaY,
                   const iplug::igraphics::IMouseMod& modifiers) override;
  void OnMouseDblClick(float x, float y, const iplug::igraphics::IMouseMod& modifiers) override;
  void OnMouseWheel(float x, float y, const iplug::igraphics::IMouseMod& modifiers,
                    float delta) override;
  bool OnKeyDown(float x, float y, const iplug::IKeyPress& key) override;

private:
  iplug::igraphics::IRECT plotBounds() const noexcept;
  int hitTestPoint(float x, float y) const noexcept;
  int hitTestHandle(float x, float y) const noexcept;
  double normalizedX(float x) const noexcept;
  double normalizedGain(float y) const noexcept;
  float screenX(double position) const noexcept;
  float screenY(double gain) const noexcept;
  void clampIncomingHandle(std::size_t rightIndex) noexcept;
  void pushUndoState();
  bool undo();
  bool redo();
  void publish();

  using PointList = std::vector<kissingduck::dsp::EnvelopePoint>;
  std::vector<kissingduck::dsp::EnvelopePoint> mPoints;
  std::vector<PointList> mUndoHistory;
  std::vector<PointList> mRedoHistory;
  ChangeCallback mCallback;
  const kissingduck::visualization::ScopeBuffer* mScope = nullptr;
  int mSelectedPoint = -1;
  int mSelectedHandle = -1;
  bool mDragHistoryCaptured = false;
};
}
