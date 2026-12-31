#pragma once
#include "DspIncludes.h"

// JUCE's block IIR path snaps Intel states below 1e-8 at every call. Tiny host
// partitions therefore alter the filter response. Refined processing uses the
// sample path under ScopedNoDenormals; Original keeps JUCE's former block path.
class SampleClockedIIR {
public:
  using Filter = juce::dsp::IIR::Filter<float>;
  juce::dsp::IIR::Coefficients<float>::Ptr state{new juce::dsp::IIR::Coefficients<float>()};

  void prepare(const juce::dsp::ProcessSpec& spec) {
    filters.removeRange((int)spec.numChannels, filters.size());
    while (filters.size() < (int)spec.numChannels) filters.add(new Filter(state));
    auto mono = spec;
    mono.numChannels = 1;
    for (auto* filter : filters) filter->prepare(mono);
  }

  void reset() noexcept { for (auto* filter : filters) filter->reset(); }

  void process(const juce::dsp::ProcessContextReplacing<float>& ctx, bool refined) noexcept {
    auto block = ctx.getOutputBlock();
    jassert(block.getNumChannels() <= (size_t)filters.size());
    for (size_t ch = 0; ch < block.getNumChannels(); ++ch) {
      auto& filter = *filters[(int)ch];
      if (refined) {
        auto* samples = block.getChannelPointer(ch);
        for (size_t i = 0; i < block.getNumSamples(); ++i) {
          const float input = samples[i], output = filter.processSample(input);
          samples[i] = ctx.isBypassed ? input : output;
        }
      } else {
        auto mono = block.getSingleChannelBlock(ch);
        juce::dsp::ProcessContextReplacing<float> monoContext(mono);
        monoContext.isBypassed = ctx.isBypassed;
        filter.process(monoContext);
      }
    }
  }

private:
  juce::OwnedArray<Filter> filters;
};
