#include "ui/EnvelopeControl.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace kissingduck::ui
{
using namespace iplug::igraphics;

namespace
{
const IColor kEditorBackground {255, 12, 18, 25};
const IColor kGridColor {255, 36, 49, 60};
const IColor kEnvelopeColor {255, 92, 229, 190};
const IColor kNodeColor {255, 229, 240, 246};
const IColor kSelectedColor {255, 255, 190, 92};
const IColor kTriggerScopeColor {130, 255, 190, 92};
const IColor kOutputScopeColor {105, 92, 229, 190};
const IColor kTriggerMarkerColor {150, 255, 190, 92};
constexpr std::size_t kMaximumUiPoints = 16;
}

EnvelopeControl::EnvelopeControl(const IRECT& bounds, ChangeCallback callback,
                                 const kissingduck::visualization::ScopeBuffer* scope)
  : IControl(bounds)
  , mPoints {{0.0, 0.25, 0.0}, {0.18, 0.25, 0.0}, {1.0, 1.0, 0.35}}
  , mCallback(std::move(callback))
  , mScope(scope)
{
  mDblAsSingleClick = false;
  SetTooltip("Double-click: add point | Drag: move | Right-click: delete | Shift: free timing");
}

void EnvelopeControl::SetPoints(const kissingduck::dsp::EnvelopePoint* points, std::size_t count)
{
  if(points == nullptr || count < 2 || count > kMaximumUiPoints)
    return;

  mPoints.assign(points, points + count);
  mUndoHistory.clear();
  mRedoHistory.clear();
  mSelectedPoint = -1;
  SetDirty(false);
}

void EnvelopeControl::Draw(IGraphics& graphics)
{
  const auto plot = plotBounds();
  graphics.FillRoundRect(kEditorBackground, mRECT, 10.0f);

  if(mScope != nullptr)
  {
    const auto snapshot = mScope->Snapshot();
    const float centerY = plot.MH();
    const float amplitude = plot.H() * 0.42f;
    if(snapshot.validSamples > 1)
    {
      for(std::size_t index = 1; index < snapshot.validSamples; ++index)
      {
        const float x0 = plot.L + plot.W() * static_cast<float>(index - 1)
                                  / static_cast<float>(snapshot.validSamples - 1);
        const float x1 = plot.L + plot.W() * static_cast<float>(index)
                                  / static_cast<float>(snapshot.validSamples - 1);
        graphics.DrawLine(kTriggerScopeColor, x0,
                          centerY - snapshot.trigger[index - 1] * amplitude,
                          x1, centerY - snapshot.trigger[index] * amplitude, nullptr, 1.0f);
        graphics.DrawLine(kOutputScopeColor, x0,
                          centerY - snapshot.output[index - 1] * amplitude,
                          x1, centerY - snapshot.output[index] * amplitude, nullptr, 1.0f);
        if(snapshot.triggerEvents[index])
          graphics.DrawLine(kTriggerMarkerColor, x1, plot.T, x1, plot.B, nullptr, 1.0f);
      }
    }

    if(snapshot.thresholdVisible)
    {
      const float thresholdOffset = snapshot.threshold * amplitude;
      graphics.DrawLine(kTriggerMarkerColor, plot.L, centerY - thresholdOffset,
                        plot.R, centerY - thresholdOffset, nullptr, 0.75f);
      graphics.DrawLine(kTriggerMarkerColor, plot.L, centerY + thresholdOffset,
                        plot.R, centerY + thresholdOffset, nullptr, 0.75f);
    }
  }

  for(int column = 0; column <= 16; ++column)
  {
    const float x = plot.L + (plot.W() * static_cast<float>(column) / 16.0f);
    const auto color = column % 4 == 0 ? kGridColor.WithOpacity(0.9f) : kGridColor.WithOpacity(0.45f);
    graphics.DrawLine(color, x, plot.T, x, plot.B, nullptr, column % 4 == 0 ? 1.2f : 0.7f);
  }
  for(int row = 0; row <= 4; ++row)
  {
    const float y = plot.T + (plot.H() * static_cast<float>(row) / 4.0f);
    graphics.DrawLine(kGridColor.WithOpacity(0.75f), plot.L, y, plot.R, y, nullptr, 0.8f);
  }

  kissingduck::dsp::Envelope envelope;
  if(envelope.setPoints(mPoints.data(), mPoints.size()))
  {
    constexpr int segments = 192;
    float previousX = screenX(0.0);
    float previousY = screenY(envelope.evaluate(0.0));
    for(int index = 1; index <= segments; ++index)
    {
      const double phase = static_cast<double>(index) / segments;
      const float x = screenX(phase);
      const float y = screenY(envelope.evaluate(phase));
      graphics.DrawLine(kEnvelopeColor, previousX, previousY, x, y, nullptr, 3.0f);
      previousX = x;
      previousY = y;
    }
  }

  for(std::size_t index = 0; index < mPoints.size(); ++index)
  {
    const auto color = static_cast<int>(index) == mSelectedPoint ? kSelectedColor : kNodeColor;
    graphics.FillCircle(color, screenX(mPoints[index].position), screenY(mPoints[index].gain),
                        static_cast<int>(index) == mSelectedPoint ? 7.0f : 5.5f);
  }

  if(mSelectedPoint >= 0 && mSelectedPoint < static_cast<int>(mPoints.size()))
  {
    const auto& point = mPoints[static_cast<std::size_t>(mSelectedPoint)];
    char details[128] {};
    std::snprintf(details, sizeof(details), "Time %.3f  |  Gain %.1f%%  |  Curve %+.2f",
                  point.position, point.gain * 100.0, point.tension);
    graphics.DrawText(IText(11.0f, kSelectedColor, "Roboto-Regular", EAlign::Near),
                      details, IRECT(plot.L + 8.0f, plot.T + 6.0f, plot.R, plot.T + 28.0f));
  }
}

void EnvelopeControl::OnMouseDown(float x, float y, const IMouseMod& modifiers)
{
  mSelectedPoint = hitTest(x, y);
  mDragHistoryCaptured = false;
  if(modifiers.R && mSelectedPoint > 0
     && mSelectedPoint < static_cast<int>(mPoints.size()) - 1)
  {
    pushUndoState();
    mPoints.erase(mPoints.begin() + mSelectedPoint);
    mSelectedPoint = -1;
    publish();
  }
  SetDirty(false);
}

void EnvelopeControl::OnMouseDrag(float x, float y, float, float, const IMouseMod& modifiers)
{
  if(mSelectedPoint < 0 || mSelectedPoint >= static_cast<int>(mPoints.size()))
    return;

  if(!mDragHistoryCaptured)
  {
    pushUndoState();
    mDragHistoryCaptured = true;
  }

  auto& point = mPoints[static_cast<std::size_t>(mSelectedPoint)];
  point.gain = normalizedGain(y);
  if(mSelectedPoint > 0 && mSelectedPoint < static_cast<int>(mPoints.size()) - 1)
  {
    double position = normalizedX(x);
    if(!modifiers.S)
      position = std::round(position * 16.0) / 16.0;
    const double minimum = mPoints[static_cast<std::size_t>(mSelectedPoint - 1)].position + 0.001;
    const double maximum = mPoints[static_cast<std::size_t>(mSelectedPoint + 1)].position - 0.001;
    point.position = std::clamp(position, minimum, maximum);
  }
  publish();
  SetDirty(false);
}

void EnvelopeControl::OnMouseDblClick(float x, float y, const IMouseMod&)
{
  if(hitTest(x, y) >= 0 || mPoints.size() >= kMaximumUiPoints)
    return;

  kissingduck::dsp::EnvelopePoint point {normalizedX(x), normalizedGain(y), 0.0};
  const auto insertion = std::lower_bound(
    mPoints.begin(), mPoints.end(), point.position,
    [](const auto& candidate, double position) { return candidate.position < position; });
  if(insertion == mPoints.begin() || insertion == mPoints.end())
    return;
  pushUndoState();
  mSelectedPoint = static_cast<int>(std::distance(mPoints.begin(), insertion));
  mPoints.insert(insertion, point);
  publish();
  SetDirty(false);
}

void EnvelopeControl::OnMouseWheel(float, float, const IMouseMod&, float delta)
{
  if(mSelectedPoint <= 0 || mSelectedPoint >= static_cast<int>(mPoints.size()))
    return;

  pushUndoState();
  auto& point = mPoints[static_cast<std::size_t>(mSelectedPoint)];
  point.tension = std::clamp(point.tension + (delta > 0.0f ? 0.05 : -0.05), -1.0, 1.0);
  publish();
  SetDirty(false);
}

bool EnvelopeControl::OnKeyDown(float, float, const iplug::IKeyPress& key)
{
  if(key.C && key.VK == iplug::kVK_Z)
  {
    const bool changed = key.S ? redo() : undo();
    if(changed)
    {
      publish();
      SetDirty(false);
    }
    return true;
  }
  if(key.C && key.VK == iplug::kVK_Y)
  {
    if(redo())
    {
      publish();
      SetDirty(false);
    }
    return true;
  }
  if((key.VK == iplug::kVK_DELETE || key.VK == iplug::kVK_BACK) && mSelectedPoint > 0
     && mSelectedPoint < static_cast<int>(mPoints.size()) - 1)
  {
    pushUndoState();
    mPoints.erase(mPoints.begin() + mSelectedPoint);
    mSelectedPoint = -1;
    publish();
    SetDirty(false);
    return true;
  }
  return false;
}

IRECT EnvelopeControl::plotBounds() const noexcept
{
  return mRECT.GetPadded(-18.0f);
}

int EnvelopeControl::hitTest(float x, float y) const noexcept
{
  int closest = -1;
  float closestSquared = 12.0f * 12.0f;
  for(std::size_t index = 0; index < mPoints.size(); ++index)
  {
    const float deltaX = x - screenX(mPoints[index].position);
    const float deltaY = y - screenY(mPoints[index].gain);
    const float distanceSquared = deltaX * deltaX + deltaY * deltaY;
    if(distanceSquared <= closestSquared)
    {
      closestSquared = distanceSquared;
      closest = static_cast<int>(index);
    }
  }
  return closest;
}

double EnvelopeControl::normalizedX(float x) const noexcept
{
  const auto plot = plotBounds();
  return std::clamp(static_cast<double>((x - plot.L) / plot.W()), 0.0, 1.0);
}

double EnvelopeControl::normalizedGain(float y) const noexcept
{
  const auto plot = plotBounds();
  return std::clamp(static_cast<double>((plot.B - y) / plot.H()), 0.0, 1.0);
}

float EnvelopeControl::screenX(double position) const noexcept
{
  const auto plot = plotBounds();
  return plot.L + plot.W() * static_cast<float>(position);
}

float EnvelopeControl::screenY(double gain) const noexcept
{
  const auto plot = plotBounds();
  return plot.B - plot.H() * static_cast<float>(gain);
}

void EnvelopeControl::pushUndoState()
{
  constexpr std::size_t maximumHistory = 64;
  if(mUndoHistory.size() >= maximumHistory)
    mUndoHistory.erase(mUndoHistory.begin());
  mUndoHistory.push_back(mPoints);
  mRedoHistory.clear();
}

bool EnvelopeControl::undo()
{
  if(mUndoHistory.empty())
    return false;
  mRedoHistory.push_back(mPoints);
  mPoints = std::move(mUndoHistory.back());
  mUndoHistory.pop_back();
  mSelectedPoint = -1;
  return true;
}

bool EnvelopeControl::redo()
{
  if(mRedoHistory.empty())
    return false;
  mUndoHistory.push_back(mPoints);
  mPoints = std::move(mRedoHistory.back());
  mRedoHistory.pop_back();
  mSelectedPoint = -1;
  return true;
}

void EnvelopeControl::publish()
{
  if(mCallback)
    mCallback(mPoints.data(), mPoints.size());
}
}
