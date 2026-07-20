#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace kissingduck::visualization
{
static_assert(std::atomic<float>::is_always_lock_free,
              "Scope samples must be lock-free on the supported platform.");
static_assert(std::atomic<std::uint64_t>::is_always_lock_free,
              "Scope write index must be lock-free on the supported platform.");

constexpr std::size_t kScopeSamples = 256;

struct ScopeSnapshot
{
  std::array<float, kScopeSamples> trigger {};
  std::array<float, kScopeSamples> output {};
  std::array<bool, kScopeSamples> triggerEvents {};
  float threshold = 0.0f;
  bool thresholdVisible = false;
  std::size_t validSamples = 0;
};

class ScopeBuffer final
{
public:
  void Reset(double sampleRate) noexcept
  {
    mStride = std::max(1, static_cast<int>(std::lround(std::max(1.0, sampleRate) / 3000.0)));
    mCountdown = 0;
    mPendingTrigger = false;
    mWriteCount.store(0, std::memory_order_relaxed);
  }

  void Push(double trigger, double output, bool triggerEvent, double threshold,
            bool showThreshold) noexcept
  {
    mPendingTrigger = mPendingTrigger || triggerEvent;
    if(mCountdown++ < mStride - 1)
      return;
    mCountdown = 0;

    const std::uint64_t write = mWriteCount.load(std::memory_order_relaxed);
    const std::size_t slot = static_cast<std::size_t>(write % kScopeSamples);
    mTrigger[slot].store(clampSample(trigger), std::memory_order_relaxed);
    mOutput[slot].store(clampSample(output), std::memory_order_relaxed);
    mTriggerEvents[slot].store(mPendingTrigger, std::memory_order_relaxed);
    mThreshold.store(static_cast<float>(std::clamp(threshold, 0.0, 1.0)),
                     std::memory_order_relaxed);
    mThresholdVisible.store(showThreshold, std::memory_order_relaxed);
    mPendingTrigger = false;
    mWriteCount.store(write + 1, std::memory_order_release);
  }

  ScopeSnapshot Snapshot() const noexcept
  {
    ScopeSnapshot snapshot;
    const std::uint64_t write = mWriteCount.load(std::memory_order_acquire);
    snapshot.validSamples = static_cast<std::size_t>(
      std::min<std::uint64_t>(write, kScopeSamples));
    const std::uint64_t first = write - snapshot.validSamples;

    for(std::size_t index = 0; index < snapshot.validSamples; ++index)
    {
      const std::size_t slot = static_cast<std::size_t>((first + index) % kScopeSamples);
      snapshot.trigger[index] = mTrigger[slot].load(std::memory_order_relaxed);
      snapshot.output[index] = mOutput[slot].load(std::memory_order_relaxed);
      snapshot.triggerEvents[index] = mTriggerEvents[slot].load(std::memory_order_relaxed);
    }
    snapshot.threshold = mThreshold.load(std::memory_order_relaxed);
    snapshot.thresholdVisible = mThresholdVisible.load(std::memory_order_relaxed);
    return snapshot;
  }

private:
  static float clampSample(double sample) noexcept
  {
    if(!std::isfinite(sample))
      return 0.0f;
    return static_cast<float>(std::clamp(sample, -1.0, 1.0));
  }

  std::array<std::atomic<float>, kScopeSamples> mTrigger {};
  std::array<std::atomic<float>, kScopeSamples> mOutput {};
  std::array<std::atomic<bool>, kScopeSamples> mTriggerEvents {};
  std::atomic<float> mThreshold {0.0f};
  std::atomic<bool> mThresholdVisible {false};
  std::atomic<std::uint64_t> mWriteCount {0};
  int mStride = 16;
  int mCountdown = 0;
  bool mPendingTrigger = false;
};
}
