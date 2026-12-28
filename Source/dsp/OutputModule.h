#pragma once

#include "../JuceIncludes.h"
#include <atomic>
#include <cmath>

//==============================================================================
// Output / Master Module
//
// Responsibilities:
// - Apply output gain (post everything).
// - Peak safety clip (gentle).
// - Provide RMS metering taps (input RMS and output RMS) to the processor.
// - Mono Maker (Side HPF).
// - Auto Gain Compensation.
//
//==============================================================================
class OutputModule {
public:
  void prepare(const juce::dsp::ProcessSpec &spec) {
    sampleRate = spec.sampleRate;

    outGain.reset();
    outGain.prepare(spec);
    outGain.setRampDurationSeconds(0.05);
    outGain.setGainDecibels(outDb);
    outGain.reset();

    // Mono Maker (high-pass on the side channel only)
    auto sideSpec = spec;
    sideSpec.numChannels = 1;
    sideHighPass.prepare(sideSpec);
    sideHighPass.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    sideHighPass.setCutoffFrequency(20.0f);
    sideHighPass.reset();

    sampleRate = spec.sampleRate;
    lastMonoMakerFreq = -1.0f;
    prepared = true;
  }

  void reset() {
    outGain.reset();
    sideHighPass.reset();
    inRmsSmooth = 0.0f;
    outRmsSmooth = 0.0f;
    autoGainComp = 1.0f;
    lastMonoMakerFreq = -1.0f;
  }

  void setMonoMakerFreq(float freq) noexcept {
    const auto maxFreq =
        sampleRate > 0.0 ? (float)juce::jmin(400.0, sampleRate * 0.45) : 400.0f;
    monoMakerFreq = juce::jlimit(20.0f, maxFreq, freq);
  }

  void setMonoMakerEnabled(bool enabled) noexcept {
    monoMakerEnabled = enabled;
  }

  void setAutoGain(bool enabled) noexcept { autoGainEnabled = enabled; }
  void setGainDecibels(float db) noexcept { outDb = db; }
  void setSafetyClipThreshold(float th) noexcept { safetyClipThreshold = th; }
  void setThickness(float amount) noexcept { thickness = juce::jlimit(1.0f, 1.4f, amount); }
  void resetAutoGainComp() noexcept { autoGainComp = 1.0f; }

  // Thread-safe access for UI
  float getInRms() const noexcept {
    return inRmsAtomic.load(std::memory_order_relaxed);
  }
  float getOutRms() const noexcept {
    return outRmsAtomic.load(std::memory_order_relaxed);
  }

  // Call once per block at the end of the chain.
  void process(const juce::dsp::ProcessContextReplacing<float> &ctx) {
    if (!prepared)
      return;

    // 0. Mono Maker (Pre Output Gain)
    if (monoMakerEnabled && monoMakerFreq > 20.0f) {
      updateMonoMaker();

      juce::dsp::AudioBlock<float> block = ctx.getOutputBlock();
      if (block.getNumChannels() == 2) {
        // Convert L/R -> M/S
        for (size_t i = 0; i < block.getNumSamples(); ++i) {
          float l = block.getSample(0, (int)i);
          float r = block.getSample(1, (int)i);
          float m = (l + r) * 0.5f;
          float s = (l - r) * 0.5f;

          block.setSample(0, (int)i, m);
          block.setSample(1, (int)i, s);
        }

        // High Pass filter on Side (Channel 1)
        auto sideBlock = block.getSingleChannelBlock(1);
        juce::dsp::ProcessContextReplacing<float> sideCtx(sideBlock);
        sideHighPass.process(sideCtx);

        // Convert M/S -> L/R
        for (size_t i = 0; i < block.getNumSamples(); ++i) {
          float m = block.getSample(0, (int)i);
          float s = block.getSample(1, (int)i);
          float l = m + s;
          float r = m - s;

          block.setSample(0, (int)i, l);
          block.setSample(1, (int)i, r);
        }
      }
    }

    // Character processing belongs to the wet path; common master gain and
    // peak protection run only after the global DI blend via processMaster().
    auto &buffer = ctx.getOutputBlock();

    const int n = (int)buffer.getNumSamples();
    const int chs = (int)buffer.getNumChannels();
    float inSum = 0.0f;

    // --- GLOBAL OUTPUT SOFT CLIPPER ("Dicker Bass" Fix) ---
    for (int ch = 0; ch < chs; ++ch) {
      auto *x = buffer.getChannelPointer(ch);
      for (int i = 0; i < n; ++i) {
        const float vPre = x[i];
        inSum += vPre * vPre;

        // Soft Clipping with tunable drive (Thickness)
        float v = vPre * thickness;
        v = v / (1.0f + std::abs(v));

        x[i] = v;
      }
    }

    // RMS
    const float denom = float(juce::jmax(1, n * chs));
    const float inRms = std::sqrt(inSum / denom);
    const float tau = 0.02f; // Faster RMS for snappier meters
    const float alpha = (sampleRate > 0.0)
                            ? (1.0f - std::exp(-float(n) /
                                                float(sampleRate * tau)))
                            : 0.1f;
    inRmsSmooth += alpha * (inRms - inRmsSmooth);
    inRmsAtomic.store(inRmsSmooth, std::memory_order_relaxed);

  }

  void processMaster(const juce::dsp::ProcessContextReplacing<float>& ctx) {
    outGain.setGainDecibels(outDb);
    outGain.process(ctx);
    auto block = ctx.getOutputBlock();
    double sum = 0.0;
    for (size_t ch = 0; ch < block.getNumChannels(); ++ch) {
      auto* samples = block.getChannelPointer(ch);
      for (size_t i = 0; i < block.getNumSamples(); ++i) {
        const float value = std::isfinite(samples[i]) ? samples[i] : 0.0f;
        samples[i] = juce::jlimit(-safetyClipThreshold, safetyClipThreshold, value);
        sum += (double)samples[i] * samples[i];
      }
    }
    const auto count = block.getNumSamples() * block.getNumChannels();
    const float rms = count > 0 ? (float)std::sqrt(sum / (double)count) : 0.0f;
    const float alpha = 1.0f - std::exp(-(float)block.getNumSamples() / (float)(sampleRate * 0.02));
    outRmsSmooth += alpha * (rms - outRmsSmooth);
    outRmsAtomic.store(outRmsSmooth, std::memory_order_relaxed);
  }

private:
  juce::dsp::Gain<float> outGain;
  double sampleRate{44100.0};
  bool prepared{false};

  float inRmsSmooth{0.0f};
  float outRmsSmooth{0.0f};

  float outDb = 0.0f;
  float thickness = 1.08f;
  float safetyClipThreshold = 1.0f;
  std::atomic<float> inRmsAtomic{0.0f};
  std::atomic<float> outRmsAtomic{0.0f};

  // Mono Maker
  float monoMakerFreq = 0.0f;
  bool monoMakerEnabled = true;
  juce::dsp::StateVariableTPTFilter<float> sideHighPass;
  float lastMonoMakerFreq = -1.0f;

  // Auto Gain
  bool autoGainEnabled = false;
  float autoGainComp = 1.0f;

  void updateMonoMaker() {
    if (std::abs(monoMakerFreq - lastMonoMakerFreq) < 0.1f)
      return;

    sideHighPass.setCutoffFrequency(monoMakerFreq);
    lastMonoMakerFreq = monoMakerFreq;
  }


};
