#include "SideContour.h"

#include "IControls.h"
#include "IPlug_include_in_plug_src.h"

SideContour::SideContour(const InstanceInfo& info)
  : Plugin(info, MakeConfig(kNumParams, kNumPresets))
{
  GetParam(kAmount)->InitPercentage("Amount", 75.0);

#if IPLUG_DSP
  SetChannelLabel(ERoute::kInput, 0, "Main L");
  SetChannelLabel(ERoute::kInput, 1, "Main R");
  SetChannelLabel(ERoute::kInput, 2, "Sidechain L");
  SetChannelLabel(ERoute::kInput, 3, "Sidechain R");
#endif

#if IPLUG_EDITOR
  mMakeGraphicsFunc = [&]() {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS,
                        GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
  };

  mLayoutFunc = [&](IGraphics* graphics) {
    graphics->AttachCornerResizer(EUIResizerMode::Scale, false);
    graphics->AttachPanelBackground(IColor(255, 16, 21, 28));
    graphics->LoadFont("Roboto-Regular", ROBOTO_FN);

    const auto bounds = graphics->GetBounds().GetPadded(-28.0f);
    const IText titleText(34.0f, IColor(255, 234, 240, 246), "Roboto-Regular", EAlign::Near);
    const IText statusText(18.0f, IColor(255, 140, 220, 198), "Roboto-Regular", EAlign::Near);
    graphics->AttachControl(new ITextControl(bounds.GetFromTop(48.0f), "SideContour", titleText));
    graphics->AttachControl(new ITextControl(bounds.GetFromTop(100.0f).GetFromBottom(28.0f),
                                              "Project foundation - DSP and trigger modules follow",
                                              statusText));
  };
#endif
}

#if IPLUG_DSP
void SideContour::GetBusName(ERoute direction, int busIdx, int, WDL_String& name) const
{
  if(direction == ERoute::kInput)
    name.Set(busIdx == 0 ? "Main Input" : "Sidechain");
  else
    name.Set("Main Output");
}

void SideContour::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
  const int channels = NOutChansConnected();
  for(int channel = 0; channel < channels; ++channel)
  {
    for(int sampleIndex = 0; sampleIndex < nFrames; ++sampleIndex)
      outputs[channel][sampleIndex] = inputs[channel][sampleIndex];
  }
}
#endif
