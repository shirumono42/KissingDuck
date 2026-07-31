#include "KissingDuck.h"

#include "IControls.h"
#include "IPlug_include_in_plug_src.h"
#include "diagnostics/UserLog.h"
#include "ui/EnvelopeControl.h"
#include "ui/EnvelopePresetControl.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace diagnostics = kissingduck::diagnostics;

namespace
{
double clamp01(double value) noexcept
{
  return std::clamp(value, 0.0, 1.0);
}

double legacyTensionHandleGain(double leftGain, double rightGain, double tension) noexcept
{
  const double shapedMidpoint = std::pow(0.5, std::exp2(-std::clamp(tension, -1.0, 1.0) * 4.0));
  const double midpoint = leftGain + ((rightGain - leftGain) * shapedMidpoint);
  return clamp01((2.0 * midpoint) - (0.5 * (leftGain + rightGain)));
}
}

KissingDuck::KissingDuck(const InstanceInfo& info)
  : Plugin(info, MakeConfig(kNumParams, kNumPresets))
{
  GetParam(kAmount)->InitPercentage("Amount", 75.0);
  GetParam(kTriggerMode)->InitEnum("Trigger", static_cast<int>(TriggerMode::Repeat),
                                   {"Repeat", "Sidechain", "MIDI", "Input"});
  GetParam(kLength)->InitEnum("Length", static_cast<int>(kissingduck::dsp::MusicalLength::Quarter),
                              {"1/16", "1/8", "1/4", "1/2", "1 bar"});
  GetParam(kSmooth)->InitDouble("Smooth", 3.0, 0.0, 30.0, 0.1, "ms");
  GetParam(kStartOffset)->InitDouble("Start Offset", 0.0, 0.0, 100.0, 0.1, "ms");
  GetParam(kThreshold)->InitDouble("Threshold", -24.0, -60.0, 0.0, 0.1, "dB");
  GetParam(kHysteresis)->InitDouble("Hysteresis", 6.0, 0.0, 24.0, 0.1, "dB");
  GetParam(kHoldOff)->InitDouble("Hold-off", 80.0, 0.0, 500.0, 1.0, "ms");

  constexpr std::array<kissingduck::dsp::EnvelopePoint, 3> defaultEnvelope {{
    {0.0, 0.25, 0.0, 0.25}, {0.18, 0.25, 0.09, 0.25}, {1.0, 1.0, 0.59, 1.0}
  }};
  SetEnvelopePointsFromUI(defaultEnvelope.data(), defaultEnvelope.size());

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
    graphics->LoadFont("Roboto-Regular", ROBOTO_FN);
    graphics->AttachPanelBackground(IColor(255, 15, 21, 28));

    const IColor textColor(255, 232, 239, 245);
    const IColor mutedColor(255, 143, 158, 171);
    const IColor accentColor(255, 92, 229, 190);
    const IColor panelColor(255, 24, 32, 41);
    const IText titleText(30.0f, textColor, "Roboto-Regular", EAlign::Near);
    const IText sectionText(13.0f, mutedColor, "Roboto-Regular", EAlign::Near);
    const IText statusText(14.0f, accentColor, "Roboto-Regular", EAlign::Far);
    const IVStyle style = DEFAULT_STYLE
      .WithColor(kBG, panelColor)
      .WithColor(kFG, IColor(255, 57, 73, 87))
      .WithColor(kPR, accentColor)
      .WithColor(kFR, IColor(255, 87, 104, 119))
      .WithColor(kHL, IColor(255, 255, 190, 92))
      .WithLabelText(IText(12.0f, mutedColor, "Roboto-Regular"))
      .WithValueText(IText(13.0f, textColor, "Roboto-Regular"));

    graphics->AttachControl(new ITextControl(IRECT(30, 18, 350, 58), "KissingDuck", titleText));
    graphics->AttachControl(new ITextControl(IRECT(590, 20, 950, 55), "Ready", statusText),
                            kStatusControlTag);

    graphics->AttachControl(new ITextControl(IRECT(30, 64, 250, 84), "TRIGGER SOURCE", sectionText));
    graphics->AttachControl(new IVTabSwitchControl(
      IRECT(30, 86, 530, 126), kTriggerMode,
      {"REPEAT", "SIDECHAIN", "MIDI", "INPUT"}, "", style));

    graphics->AttachControl(new ITextControl(IRECT(555, 64, 750, 84), "ENVELOPE LENGTH", sectionText));
    graphics->AttachControl(new IVTabSwitchControl(
      IRECT(555, 86, 950, 126), kLength,
      {"1/16", "1/8", "1/4", "1/2", "1 BAR"}, "", style));

    graphics->AttachControl(new ITextControl(
      IRECT(30, 142, 670, 165), "GAIN ENVELOPE  ·  DRAG BLUE HANDLES FOR CURVES", sectionText));
    graphics->AttachControl(new kissingduck::ui::EnvelopeControl(
      IRECT(30, 166, 685, 520),
      [this](const auto* points, std::size_t count) {
        SetEnvelopePointsFromUI(points, count);
        if(auto* ui = GetUI())
        {
          if(auto* presetControl = ui->GetControlWithTag(kEnvelopePresetControlTag))
            presetControl->As<kissingduck::ui::EnvelopePresetControl>()->ClearSelection();
        }
      },
      &mScope),
      kEnvelopeControlTag);

    graphics->AttachControl(new ITextControl(IRECT(715, 142, 950, 165), "QUICK / DETECTOR", sectionText));
    graphics->AttachControl(new IVKnobControl(IRECT(710, 170, 820, 280), kAmount, "AMOUNT", style, true));
    graphics->AttachControl(new IVKnobControl(IRECT(835, 170, 945, 280), kSmooth, "SMOOTH", style, true));
    graphics->AttachControl(new IVKnobControl(IRECT(710, 292, 820, 402), kStartOffset, "START OFFSET", style, true));
    graphics->AttachControl(new IVKnobControl(IRECT(835, 292, 945, 402), kThreshold, "THRESHOLD", style, true));
    graphics->AttachControl(new IVKnobControl(IRECT(710, 414, 820, 524), kHysteresis, "HYSTERESIS", style, true));
    graphics->AttachControl(new IVKnobControl(IRECT(835, 414, 945, 524), kHoldOff, "HOLD-OFF", style, true));

    graphics->AttachControl(new ITextControl(
      IRECT(30, 532, 300, 552), "CURVE PRESETS", sectionText));
    graphics->AttachControl(new kissingduck::ui::EnvelopePresetControl(
      IRECT(30, 555, 685, 635),
      [this](const auto& preset) {
        SetEnvelopePointsFromUI(preset.points.data(), preset.pointCount);
        updateEnvelopeControlFromState();
      }),
      kEnvelopePresetControlTag);

    const IText helpText(12.0f, mutedColor, "Roboto-Regular", EAlign::Near);
    graphics->AttachControl(new ITextControl(
      IRECT(32, 650, 948, 676),
      "Double-click: add node  |  Drag circle: move  |  Drag blue handle: curve  |  Delete  |  Ctrl+Z/Y",
      helpText));
    graphics->AttachControl(new ITextControl(
      IRECT(32, 680, 948, 704),
      "Sidechain: enable the plug-in side-chain in Cubase, then send your kick to it.",
      IText(12.0f, accentColor, "Roboto-Regular", EAlign::Near)));
  };
#endif
}

void KissingDuck::OnUIOpen()
{
  updateEnvelopeControlFromState();
}

bool KissingDuck::SerializeState(IByteChunk& chunk) const
{
  constexpr std::uint32_t magic = 0x4B445331; // "KDS1"
  constexpr std::uint32_t version = 3;
  const auto count = static_cast<std::uint32_t>(
    mEnvelopePointCount.load(std::memory_order_acquire));
  if(count < 2 || count > kissingduck::dsp::kMaxEnvelopePoints)
    return false;

  chunk.Put(&magic);
  chunk.Put(&version);
  chunk.Put(&count);
  for(std::uint32_t index = 0; index < count; ++index)
  {
    const double position = mEnvelopePositions[index].load(std::memory_order_relaxed);
    const double gain = mEnvelopeGains[index].load(std::memory_order_relaxed);
    const double handlePosition = mEnvelopeHandlePositions[index].load(std::memory_order_relaxed);
    const double handleGain = mEnvelopeHandleGains[index].load(std::memory_order_relaxed);
    chunk.Put(&position);
    chunk.Put(&gain);
    chunk.Put(&handlePosition);
    chunk.Put(&handleGain);
  }
  return SerializeParams(chunk);
}

int KissingDuck::UnserializeState(const IByteChunk& chunk, int startPos)
{
  constexpr std::uint32_t expectedMagic = 0x4B445331;
  constexpr std::uint32_t legacyVersion = 2;
  constexpr std::uint32_t currentVersion = 3;
  std::uint32_t magic = 0;
  std::uint32_t version = 0;
  std::uint32_t count = 0;
  const auto invalidState = []() {
    diagnostics::UserLog::Append(diagnostics::Level::Error,
      "Could not restore plug-in state because it was invalid or unsupported. / プラグイン状態が破損しているか未対応のため復元できませんでした。");
    return -1;
  };

  startPos = chunk.Get(&magic, startPos);
  if(startPos < 0)
    return invalidState();
  startPos = chunk.Get(&version, startPos);
  if(startPos < 0)
    return invalidState();
  startPos = chunk.Get(&count, startPos);
  if(startPos < 0 || magic != expectedMagic ||
     (version != legacyVersion && version != currentVersion) ||
     count < 2 || count > kissingduck::dsp::kMaxEnvelopePoints)
    return invalidState();

  std::array<kissingduck::dsp::EnvelopePoint, kissingduck::dsp::kMaxEnvelopePoints> points {};
  std::array<double, kissingduck::dsp::kMaxEnvelopePoints> legacyTensions {};
  for(std::uint32_t index = 0; index < count; ++index)
  {
    startPos = chunk.Get(&points[index].position, startPos);
    if(startPos < 0)
      return invalidState();
    startPos = chunk.Get(&points[index].gain, startPos);
    if(startPos < 0)
      return invalidState();
    if(version == legacyVersion)
    {
      startPos = chunk.Get(&legacyTensions[index], startPos);
      if(startPos < 0)
        return invalidState();
    }
    else
    {
      startPos = chunk.Get(&points[index].handlePosition, startPos);
      if(startPos < 0)
        return invalidState();
      startPos = chunk.Get(&points[index].handleGain, startPos);
      if(startPos < 0)
        return invalidState();
    }
  }

  if(version == legacyVersion)
  {
    points[0].handlePosition = points[0].position;
    points[0].handleGain = points[0].gain;
    for(std::uint32_t index = 1; index < count; ++index)
    {
      const auto& left = points[index - 1];
      auto& right = points[index];
      right.handlePosition = (left.position + right.position) * 0.5;
      right.handleGain = legacyTensionHandleGain(left.gain, right.gain, legacyTensions[index]);
    }
  }

  kissingduck::dsp::Envelope validationEnvelope;
  if(!validationEnvelope.setPoints(points.data(), count))
    return invalidState();

  SetEnvelopePointsFromUI(points.data(), count);
  updateEnvelopeControlFromState();
  return UnserializeParams(chunk, startPos);
}

void KissingDuck::OnIdle()
{
  const auto mode = static_cast<TriggerMode>(GetParam(kTriggerMode)->Int());
  const bool connected = mSidechainConnected.load(std::memory_order_relaxed);
  const double gain = std::clamp(mCurrentGain.load(std::memory_order_relaxed), 1.0e-9, 1.0);
  const double reductionDb = -20.0 * std::log10(gain);
  const unsigned int dropped = mDroppedMidiTriggers.exchange(0, std::memory_order_relaxed);

  if(!mDiagnosticsStarted)
  {
    diagnostics::UserLog::Append(diagnostics::Level::Info,
      "KissingDuck 0.1.0 started. / KissingDuck 0.1.0 を開始しました。");
    diagnostics::UserLog::Append(diagnostics::Level::Info,
      "Log file / ログ: " + diagnostics::UserLog::PathForDisplay());
    mDiagnosticsStarted = true;
    mLastLoggedSidechainState = connected;
  }
  else if(connected != mLastLoggedSidechainState)
  {
    diagnostics::UserLog::Append(
      connected ? diagnostics::Level::Info : diagnostics::Level::Warning,
      connected
        ? "Sidechain connected. / サイドチェインが接続されました。"
        : "Sidechain disconnected. Check Cubase routing. / サイドチェインが切断されました。Cubaseのルーティングを確認してください。");
    mLastLoggedSidechainState = connected;
  }

  if(dropped > 0)
  {
    diagnostics::UserLog::Append(diagnostics::Level::Warning,
      "MIDI trigger queue was full; " + std::to_string(dropped) +
      " event(s) were ignored. / MIDIトリガー待ち行列が満杯のためイベントを無視しました。");
  }

#if IPLUG_EDITOR
  auto* graphics = GetUI();
  if(graphics == nullptr)
    return;

  char status[192] {};
  if(dropped > 0)
    std::snprintf(status, sizeof(status), "MIDI queue full: %u events ignored", dropped);
  else if(mode == TriggerMode::Sidechain && !connected)
    std::snprintf(status, sizeof(status), "Sidechain not connected");
  else
    std::snprintf(status, sizeof(status), "Gain reduction %.1f dB%s", reductionDb,
                  mode == TriggerMode::Sidechain ? "  |  Sidechain connected" : "");

  if(auto* control = graphics->GetControlWithTag(kStatusControlTag))
    control->As<ITextControl>()->SetStr(status);
  if(auto* control = graphics->GetControlWithTag(kEnvelopeControlTag))
    control->SetDirty(false);
#endif
}

void KissingDuck::updateEnvelopeControlFromState()
{
#if IPLUG_EDITOR
  auto* graphics = GetUI();
  if(graphics == nullptr)
    return;

  const std::size_t count = mEnvelopePointCount.load(std::memory_order_acquire);
  if(count < 2 || count > kissingduck::dsp::kMaxEnvelopePoints)
    return;

  std::array<kissingduck::dsp::EnvelopePoint, kissingduck::dsp::kMaxEnvelopePoints> points {};
  for(std::size_t index = 0; index < count; ++index)
  {
    points[index] = {
      mEnvelopePositions[index].load(std::memory_order_relaxed),
      mEnvelopeGains[index].load(std::memory_order_relaxed),
      mEnvelopeHandlePositions[index].load(std::memory_order_relaxed),
      mEnvelopeHandleGains[index].load(std::memory_order_relaxed),
    };
  }

  if(auto* control = graphics->GetControlWithTag(kEnvelopeControlTag))
    control->As<kissingduck::ui::EnvelopeControl>()->SetPoints(points.data(), count);
#endif
}

void KissingDuck::SetEnvelopePointsFromUI(const kissingduck::dsp::EnvelopePoint* points,
                                          std::size_t count) noexcept
{
  if(points == nullptr || count < 2 || count > kissingduck::dsp::kMaxEnvelopePoints)
    return;

  mEnvelopePointCount.store(0, std::memory_order_release);
  for(std::size_t index = 0; index < count; ++index)
  {
    mEnvelopePositions[index].store(points[index].position, std::memory_order_relaxed);
    mEnvelopeGains[index].store(points[index].gain, std::memory_order_relaxed);
    mEnvelopeHandlePositions[index].store(points[index].handlePosition, std::memory_order_relaxed);
    mEnvelopeHandleGains[index].store(points[index].handleGain, std::memory_order_relaxed);
  }
  mEnvelopePointCount.store(count, std::memory_order_release);
}

void KissingDuck::syncEnvelopeFromUI() noexcept
{
  const std::size_t count = mEnvelopePointCount.load(std::memory_order_acquire);
  if(count < 2 || count > kissingduck::dsp::kMaxEnvelopePoints)
    return;

  std::array<kissingduck::dsp::EnvelopePoint, kissingduck::dsp::kMaxEnvelopePoints> points {};
  for(std::size_t index = 0; index < count; ++index)
  {
    points[index] = {
      mEnvelopePositions[index].load(std::memory_order_relaxed),
      mEnvelopeGains[index].load(std::memory_order_relaxed),
      mEnvelopeHandlePositions[index].load(std::memory_order_relaxed),
      mEnvelopeHandleGains[index].load(std::memory_order_relaxed),
    };
  }
  mEnvelope.setPoints(points.data(), count);
}

#if IPLUG_DSP
void KissingDuck::OnReset()
{
  const double sampleRate = GetSampleRate();
  mRunner.reset(sampleRate);
  mSmoother.reset(sampleRate, GetParam(kSmooth)->Value(), 1.0);
  mAudioTrigger.reset(sampleRate);
  mScope.Reset(sampleRate);
  mMidiTriggerCount = 0;
}

void KissingDuck::GetBusName(ERoute direction, int busIdx, int, WDL_String& name) const
{
  if(direction == ERoute::kInput)
    name.Set(busIdx == 0 ? "Main Input" : "Sidechain");
  else
    name.Set("Main Output");
}

void KissingDuck::ProcessMidiMsg(const IMidiMsg& message)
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

void KissingDuck::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
  syncEnvelopeFromUI();
  const auto mode = static_cast<TriggerMode>(GetParam(kTriggerMode)->Int());
  const double amount = GetParam(kAmount)->Value() * 0.01;
  const double tempo = std::max(1.0, GetTempo());
  int timeSignatureNumerator = 4;
  int timeSignatureDenominator = 4;
  GetTimeSig(timeSignatureNumerator, timeSignatureDenominator);
  const double beats = kissingduck::dsp::lengthInQuarterNotes(
    static_cast<kissingduck::dsp::MusicalLength>(GetParam(kLength)->Int()),
    timeSignatureNumerator, timeSignatureDenominator);
  const double lengthSeconds = beats * 60.0 / tempo;
  const double startOffsetSeconds = GetParam(kStartOffset)->Value() * 0.001;
  const int startOffsetSamples = static_cast<int>(
    std::lround(startOffsetSeconds * GetSampleRate()));
  const double startOffsetBeats = startOffsetSeconds * tempo / 60.0;

  mRunner.setLengthSeconds(lengthSeconds);
  mRunner.setAmount(amount);
  mSmoother.setSmoothingMilliseconds(GetParam(kSmooth)->Value());
  mAudioTrigger.configure({GetParam(kThreshold)->Value(),
                           GetParam(kHysteresis)->Value(),
                           GetParam(kHoldOff)->Value()});
  const double thresholdLinear = std::pow(10.0, GetParam(kThreshold)->Value() / 20.0);

  const int channels = NOutChansConnected();
  const bool mainRightConnected = IsChannelConnected(ERoute::kInput, 1);
  const bool sidechainLeftConnected = IsChannelConnected(ERoute::kInput, 2);
  const bool sidechainRightConnected = IsChannelConnected(ERoute::kInput, 3);
  mSidechainConnected.store(sidechainLeftConnected || sidechainRightConnected,
                            std::memory_order_relaxed);
  const double samplesPerBeat = GetSampleRate() * 60.0 / tempo;
  const double blockPpq = GetPPQPos();
  int nextMidiTrigger = 0;

  for(int sampleIndex = 0; sampleIndex < nFrames; ++sampleIndex)
  {
    double targetGain = 1.0;
    double triggerSample = 0.0;
    bool triggerEvent = false;

    if(mode == TriggerMode::Repeat)
    {
      if(GetTransportIsRunning() && std::isfinite(blockPpq) && blockPpq >= 0.0)
      {
        const double ppq = blockPpq + (static_cast<double>(sampleIndex) / samplesPerBeat)
                           - startOffsetBeats;
        double phase = std::fmod(ppq, beats) / beats;
        if(phase < 0.0)
          phase += 1.0;
        triggerEvent = phase < mLastVisualizationPhase;
        mLastVisualizationPhase = phase;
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
        triggerSample = std::abs(left) >= std::abs(right) ? left : right;
        shouldTrigger = mAudioTrigger.processSample(left, right);
      }
      else if(mode == TriggerMode::Input)
      {
        const double left = inputs[0][sampleIndex];
        const double right = mainRightConnected ? inputs[1][sampleIndex] : left;
        triggerSample = std::abs(left) >= std::abs(right) ? left : right;
        shouldTrigger = mAudioTrigger.processSample(left, right);
      }

      if(shouldTrigger)
        mRunner.triggerAfterSamples(startOffsetSamples);
      triggerEvent = shouldTrigger;
      targetGain = mRunner.process(mEnvelope);
    }

    const double gain = mSmoother.process(targetGain);
    for(int channel = 0; channel < channels; ++channel)
      outputs[channel][sampleIndex] = inputs[channel][sampleIndex] * gain;
    const double scopeOutput = channels > 0 ? outputs[0][sampleIndex] : 0.0;
    const bool audioTriggerMode =
      mode == TriggerMode::Sidechain || mode == TriggerMode::Input;
    mScope.Push(triggerSample, scopeOutput, triggerEvent, thresholdLinear, audioTriggerMode);
  }

  mMidiTriggerCount = 0;
  mCurrentGain.store(mSmoother.current(), std::memory_order_relaxed);
}
#endif
