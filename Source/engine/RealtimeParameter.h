#pragma once
#include <atomic>
// DSP sees genuine host changes immediately, or the latest MIDI value. Deferred
// UI echoes must never overwrite a newer audio-thread MIDI/host value.
struct RealtimeParameter {
  std::atomic<float> host{0}, midi{0};
  std::atomic<bool> overridden{false};
  float load() const noexcept {
    return overridden.load(std::memory_order_acquire)
        ? midi.load(std::memory_order_relaxed) : host.load(std::memory_order_acquire);
  }
};
