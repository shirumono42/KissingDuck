#include "SideContour.h"

#include "IControls.h"
#include "IPlug_include_in_plug_src.h"

#include <algorithm>
#include <cmath>

SideContour::SideContour(const InstanceInfo& info)
  : Plugin(info, MakeConfig(kNumParams, kNumPresets))
{
  GetParam(kAmount)->InitPercentage("Amount", 75.0);
  GetParam(kTriggerMode)->InitEnum("Trigger", static_cast<int>(TriggerMode::Repeat),
                                   {"Repeat", "Sidechain", "MIDI", "Input"});
  GetParam(kLength)->InitEnum("Length", static_cast<int>(EnvelopeLength::Quarter),
                              {"1/16", "1/8", "1/4", "1/2", "1 bar"});
  GetParam(kSmooth)->InitDouble("Smooth", 3.0, 0.0, 30.0, 0.1, "ms");
  GetParam(kThreshold)->InitDouble("Threshold", -24.0, -60.0, 0.0, 0.1, "dB");
  GetParam(kHysteresis)->InitDouble("Hysteresis", 6.0, 0.0, 24.0, 0.1, "dB");
  GetParam(kHoldOff)->InitDouble("Hold-off", 80.0, 0.0, 500.0, 1.0, "ms");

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
namespace
{
double beatsForLength(int length) noexcept
{
  switch(static_cast<EnvelopeLength>(length))
  {
    case EnvelopeLength::Sixteenth: return 0.25;
    case EnvelopeLength::Eighth: return 0.5;
    case EnvelopeLength::Quarter: return 1.0;
    case EnvelopeLength::Half: return 2.0;
    case EnvelopeLength::Bar: return 4.0;
  }
  return 1.0;
}
}

void SideContour::OnReset()
{
  const double sampleRate = GetSampleRate();
  mRunner.reset(sampleRate);
  mSmoother.reset(sampleRate, GetParam(kSmooth)->Value(), 1.0);
  mAudioTrigger.reset(sampleRate);
  mMidiTriggerCount = 0;
}

void SideContour::GetBusName(ERoute direction, int busIdx, int, WDL_String& name) const
{
  if(direction == ERoute::kInput)
    name.Set(busIdx == 0 ? "Main Input" : "Sidechain");
  else
    name.Set("Main Output");
}

void SideContour::ProcessMidiMsg(const IMidiMsg& message)
{
  if(message.StatusMsg() != IMidiMsg::kNoteOn || message.Velocity() <= 0)
    return;

  if(mMidiTriggerCount >= kMaximumMidiTriggersPerBlock)
  {
    mDroppedMidiTriggers.fetch_add(1, std::memory_order_relaxed);
    return;
  }

  const int offset = std::max(0, message.mOffset);
  int insertAt = mMidiTriggerCount;
  while(insertAt > 0 && mMidiTriggerOffsets[insertAt - 1] > offset)
  {
    mMidiTriggerOffsets[insertAt] = mMidiTriggerOffsets[insertAt - 1];
    --insertAt;
  }
  mMidiTriggerOffsets[insertAt] = offset;
  ++mMidiTriggerCount;
}

void SideContour::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
  const auto mode = static_cast<TriggerMode>(GetParam(kTriggerMode)->Int());
  const double amount = GetParam(kAmount)->Value() * 0.01;
  const double tempo = std::max(1.0, GetTempo());
  const double beats = beatsForLength(GetParam(kLength)->Int());
  const double lengthSeconds = beats * 60.0 / tempo;

  mRunner.setLengthSeconds(lengthSeconds);
  mRunner.setAmount(amount);
  mSmoother.setSmoothingMilliseconds(GetParam(kSmooth)->Value());
  mAudioTrigger.configure({GetParam(kThreshold)->Value(),
                           GetParam(kHysteresis)->Value(),
                           GetParam(kHoldOff)->Value()});

  const int channels = NOutChansConnected();
  const bool mainRightConnected = IsChannelConnected(ERoute::kInput, 1);
  const bool sidechainLeftConnected = IsChannelConnected(ERoute::kInput, 2);
  const bool sidechainRightConnected = IsChannelConnected(ERoute::kInput, 3);
  const double samplesPerBeat = GetSampleRate() * 60.0 / tempo;
  const double blockPpq = GetPPQPos();
  int nextMidiTrigger = 0;

  for(int sampleIndex = 0; sampleIndex < nFrames; ++sampleIndex)
  {
    double targetGain = 1.0;

    if(mode == TriggerMode::Repeat)
    {
      if(GetTransportIsRunning() && std::isfinite(blockPpq) && blockPpq >= 0.0)
      {
        const double ppq = blockPpq + (static_cast<double>(sampleIndex) / samplesPerBeat);
        double phase = std::fmod(ppq, beats) / beats;
        if(phase < 0.0)
          phase += 1.0;
        const double envelopeGain = mEnvelope.evaluate(phase);
        targetGain = 1.0 - (amount * (1.0 - envelopeGain));
      }
    }
    else
    {
      bool shouldTrigger = false;
      if(mode == TriggerMode::Midi)
      {
        while(nextMidiTrigger < mMidiTriggerCount
              && mMidiTriggerOffsets[nextMidiTrigger] <= sampleIndex)
        {
          shouldTrigger = true;
          ++nextMidiTrigger;
        }
      }
      else if(mode == TriggerMode::Sidechain)
      {
        const double left = sidechainLeftConnected ? inputs[2][sampleIndex] : 0.0;
        const double right = sidechainRightConnected ? inputs[3][sampleIndex] : left;
        shouldTrigger = mAudioTrigger.processSample(left, right);
      }
      else if(mode == TriggerMode::Input)
      {
        const double left = inputs[0][sampleIndex];
        const double right = mainRightConnected ? inputs[1][sampleIndex] : left;
        shouldTrigger = mAudioTrigger.processSample(left, right);
      }

      if(shouldTrigger)
        mRunner.trigger();
      targetGain = mRunner.process(mEnvelope);
    }

    const double gain = mSmoother.process(targetGain);
    for(int channel = 0; channel < channels; ++channel)
      outputs[channel][sampleIndex] = inputs[channel][sampleIndex] * gain;
  }

  mMidiTriggerCount = 0;
}
#endif
