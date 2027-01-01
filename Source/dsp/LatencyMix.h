#pragma once
#include "DspIncludes.h"

// Linear blend for correlated DI/effect signals. All storage is allocated in
// prepare; capture is unconditional so switching from 100% wet never reads stale DI.
class LatencyMix {
public:
  void prepare(const juce::dsp::ProcessSpec& spec, int latencySamples) {
    dry.setSize((int)spec.numChannels, (int)spec.maximumBlockSize);
    delay.setMaximumDelayInSamples(juce::jmax(1, latencySamples));
    delay.prepare(spec);
    delay.setDelay((float)latencySamples);
    mix.reset(spec.sampleRate, 0.02);
    initial = true;
  }
  void reset() {
    delay.reset();
    mix.setCurrentAndTargetValue(mix.getTargetValue());
    initial = true;
  }
  void setMix(float value) noexcept {
    value = juce::jlimit(0.0f, 1.0f, value);
    if (initial) mix.setCurrentAndTargetValue(value);
    else mix.setTargetValue(value);
  }
  void capture(juce::dsp::AudioBlock<float> input) noexcept {
    auto block = dryBlock(input.getNumSamples(), input.getNumChannels());
    block.copyFrom(input);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    delay.process(ctx);
  }
  juce::dsp::AudioBlock<float> delayedReference(size_t samples,size_t channels) noexcept {return dryBlock(samples,channels);}
  void blend(juce::dsp::AudioBlock<float> wet) noexcept {
    blendTransformed(wet, [](float) {}, [](size_t, float x) { return x; });
  }
  // Only the global DI mix supplies a phase transform. Module and hard bypass
  // continue to use the exact original blend above, with no phase processing.
  template <typename BeginSample, typename Transform>
  void blendTransformed(juce::dsp::AudioBlock<float> wet,
                        BeginSample&& beginSample, Transform&& transform) noexcept {
    auto source = dryBlock(wet.getNumSamples(), wet.getNumChannels());
    for (size_t i = 0; i < wet.getNumSamples(); ++i) {
      const float amount = mix.getNextValue();
      beginSample(amount);
      for (size_t ch = 0; ch < wet.getNumChannels(); ++ch) {
        const float d = source.getSample((int)ch, (int)i);
        const float aligned = transform(ch, d);
        const float w = wet.getSample((int)ch, (int)i);
        // Exact endpoints also prevent an unused nonfinite wet value leaking
        // through a fully bypassed/dry path via 0 * NaN.
        wet.setSample((int)ch, (int)i, amount <= 0.0f ? d :
            amount >= 1.0f ? w : aligned + amount * (w - aligned));
      }
    }
    initial = false;
  }
private:
  juce::dsp::AudioBlock<float> dryBlock(size_t samples, size_t channels) noexcept {
    return juce::dsp::AudioBlock<float>(dry).getSubsetChannelBlock(0, channels)
        .getSubBlock(0, samples);
  }
  juce::AudioBuffer<float> dry;
  juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> delay;
  juce::SmoothedValue<float> mix{1.0f};
  bool initial = true;
};
