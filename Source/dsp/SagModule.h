#pragma once

#include "../JuceIncludes.h"
#include <algorithm>

//==============================================================================
// Sag Module: Tube Power Supply Collapse Simulation
//
// Mimics the effect of a tube amp's power supply sagging under load.
// Uses a fast Attack and slow Release envelope follower to reduce gain
// when signal peaks occur.
//==============================================================================
class SagModule {
public:
  void prepare(const juce::dsp::ProcessSpec &spec) {
    sampleRate = spec.sampleRate;
    setAttackMs(5.0f);
    setReleaseMs(100.0f);
    setSagAmount(0.05f);
    reset();
    prepared = true;
  }

  void setAttackMs(float ms) noexcept {
    ms = juce::jlimit(5.0f, 10.0f, ms);
    attackCoeff = 1.0f - std::exp(-1.0f / (sampleRate * ms / 1000.0f));
  }

  void setReleaseMs(float ms) noexcept {
    ms = juce::jlimit(80.0f, 150.0f, ms);
    releaseCoeff = 1.0f - std::exp(-1.0f / (sampleRate * ms / 1000.0f));
  }

  void setSagAmount(float amount) noexcept {
    sagAmount = juce::jlimit(0.0f, 0.5f, amount);
  }

  void reset() noexcept { globalEnv = 0.0f; }

  void process(const juce::dsp::ProcessContextReplacing<float> &ctx) {
    if (!prepared)
      return;

    auto &block = ctx.getOutputBlock();
    const size_t numCh = block.getNumChannels();
    const size_t numSamples = block.getNumSamples();

    // Sample-clocked, stereo-linked energy follower. Positive and negative
    // half-waves must contribute equally; host block boundaries are irrelevant.
    for (size_t i = 0; i < numSamples; ++i) {
      float energy = 0.0f;
      for (size_t ch = 0; ch < numCh; ++ch) {
        const float s = block.getSample((int)ch, (int)i);
        if (std::isfinite(s)) energy = std::max(energy, s * s);
      }
      if (!std::isfinite(energy)) energy = 1.0f;
      const float coefficient = energy > globalEnv ? attackCoeff : releaseCoeff;
      globalEnv += coefficient * (energy - globalEnv);
      const float gain = juce::jlimit(0.5f, 1.0f,
                                      1.0f - std::sqrt(globalEnv) * sagAmount);
      for (size_t ch = 0; ch < numCh; ++ch)
        block.getChannelPointer(ch)[i] *= gain;
    }
  }

private:
  double sampleRate = 44100.0;
  float attackCoeff = 0.1f;
  float releaseCoeff = 0.01f;
  float sagAmount = 0.05f;
  float globalEnv = 0.0f;
  bool prepared = false;
};
