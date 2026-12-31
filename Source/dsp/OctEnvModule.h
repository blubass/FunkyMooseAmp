#pragma once

#include "DspIncludes.h"
#include "PitchShifter.h"
#include "LiveOctaver.h"
#include <cmath>
#include <vector>

//==============================================================================
/**
    Octaver + Envelope Filter module.
    Clean Digital Pitch Shifting (Modern Algorithm).
*/
//==============================================================================
class OctEnvModule {
public:
  void prepare(const juce::dsp::ProcessSpec &spec) {
    sampleRate = (float)spec.sampleRate;
    maxBlockSize = (int)spec.maximumBlockSize;
    numChannels = (int)spec.numChannels;

    shifter.prepare(sampleRate);
    shifterUp.prepare(sampleRate);
    // Keep the new nonlinear octave voices oversampled too. Two internal
    // channels carry sub/up, not stereo; the unprocessed instrument is delayed
    // separately so its punch is unchanged when the octave blend is zero.
    liveOS = std::make_unique<juce::dsp::Oversampling<float>>(2, 2,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    liveOS->initProcessing(spec.maximumBlockSize);
    liveVoiceBuffer.setSize(2, (int)spec.maximumBlockSize);
    liveOctaver.prepare(sampleRate * liveOS->getOversamplingFactor());

    envFilter.reset();
    envFilter.prepare(spec);
    envFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);

    oct1Sm.reset(sampleRate, 0.05);
    oct2Sm.reset(sampleRate, 0.05);
    octMixSm.reset(sampleRate, 0.05);
    octEnable.reset(sampleRate, 0.02);
    envEnable.reset(sampleRate, 0.02);
    octEnable.setCurrentAndTargetValue(octOn ? 1.0f : 0.0f);
    envEnable.setCurrentAndTargetValue(envOn ? 1.0f : 0.0f);

    preShifterHPF.prepare(spec);
    preShifterHPF.coefficients =
        juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, 60.0f);

    reset();

    // Ensure scratch buffers are ready
    dryScratch.assign((size_t)maxBlockSize, 0.0f);
    subScratch.assign((size_t)maxBlockSize, 0.0f);
    upScratch.assign((size_t)maxBlockSize, 0.0f);

    prepared = true;

    dryDelayLine.assign((size_t)(delayLineSize * numChannels), 0.0f);
    delayPtr = 0;
  }

  void reset() {
    octEnv = 0.0f;
    envFollower = 0.0f;
    envFilter.reset();
    shifter.reset();
    shifterUp.reset();
    liveOctaver.reset();
    if (liveOS) liveOS->reset();
    preShifterHPF.reset();
    std::fill(dryDelayLine.begin(), dryDelayLine.end(), 0.0f);
    delayPtr = 0;
  }

  void setOctaveOn(bool on) noexcept {
    octOn = on;
    octEnable.setTargetValue(on ? 1.0f : 0.0f);
  }
  void setOctave1(float v) noexcept { oct1Sm.setTargetValue(v); }
  void setOctave2(float v) noexcept { oct2Sm.setTargetValue(v); }
  void setOctaveMix(float v) noexcept { octMixSm.setTargetValue(v); }

  void setEnvelopeOn(bool on) noexcept {
    envOn = on;
    envEnable.setTargetValue(on ? 1.0f : 0.0f);
  }
  void setEnvAttack(float v) noexcept { envAttack01 = v; }
  void setEnvDecay(float v) noexcept { envDecay01 = v; }
  void setEnvRange(float v) noexcept { envRange01 = v; }

  // Change only while the processor is suspended/preparing, never via an
  // ordinary effect toggle. The host and DI delays must change with this mode.
  void setVoiceSleepEnabled(bool value) noexcept {voiceSleep=value;}
  void setLiveMode(bool live) noexcept { liveMode = live; }
  int getLatencyInSamples() const {
    return liveMode ? (liveOS ? (int)std::lround(liveOS->getLatencyInSamples()) : 0)
                    : shifter.getLatency();
  }

  void process(const juce::dsp::ProcessContextReplacing<float> &ctx) {
    if (!prepared)
      return;

    juce::dsp::AudioBlock<float> &buffer = ctx.getOutputBlock();
    const int nSamp = (int)buffer.getNumSamples();
    if (nSamp <= 0 || nSamp > maxBlockSize)
      return;

    juce::ScopedNoDenormals noDenormals;

    const int chs =
        juce::jmin((int)buffer.getNumChannels(), juce::jmax(1, numChannels));

    // Keep analysis and delay history moving even while disabled. Both octave
    // voices therefore restart on current audio, not on a stale FFT frame.
    auto* left = buffer.getChannelPointer(0);
    for (int i = 0; i < nSamp; ++i) {
      const float mono = chs > 1 ? 0.5f * (left[i] + buffer.getSample(1, i)) : left[i];
      if (liveMode) {
        liveVoiceBuffer.setSample(0, i, mono);
        liveVoiceBuffer.setSample(1, i, mono);
      } else {
        dryScratch[(size_t)i] = preShifterHPF.processSample(mono);
      }
    }
    const bool audible=!voiceSleep||octEnable.getCurrentValue()>0||octEnable.isSmoothing();
    if (liveMode) {
      auto voices = juce::dsp::AudioBlock<float>(liveVoiceBuffer).getSubBlock(0, (size_t)nSamp);
      auto oversampled = liveOS->processSamplesUp(voices);
      auto* sub = oversampled.getChannelPointer(0);
      auto* up = oversampled.getChannelPointer(1);
      for (size_t i = 0; i < oversampled.getNumSamples(); ++i)
        liveOctaver.processSample(sub[i], sub[i], up[i],audible);
      if(audible) {
        liveOS->processSamplesDown(voices);
        juce::FloatVectorOperations::copy(subScratch.data(), voices.getChannelPointer(0), nSamp);
        juce::FloatVectorOperations::copy(upScratch.data(), voices.getChannelPointer(1), nSamp);
      } else {
        std::fill_n(subScratch.data(),nSamp,0.f);std::fill_n(upScratch.data(),nSamp,0.f);
      }
    } else {
      shifter.process(0.5f, nSamp, dryScratch.data(), subScratch.data());
      shifterUp.process(2.0f, nSamp, dryScratch.data(), upScratch.data());
    }

    const float attackCoef = std::exp(-1.0f / (sampleRate * (0.005f + envAttack01 * 0.05f)));
    const float releaseCoef = std::exp(-1.0f / (sampleRate * (0.05f + envDecay01 * 0.5f)));
    for (int i = 0; i < nSamp; ++i) {
      const float voice1 = oct1Sm.getNextValue();
      const float voice2 = oct2Sm.getNextValue();
      const float amount = octMixSm.getNextValue() * octEnable.getNextValue();
      const float octave = 1.1f * (voice1 * subScratch[(size_t)i] + voice2 * upScratch[(size_t)i]);
      const int read = (delayPtr - getLatencyInSamples() + delayLineSize) % delayLineSize;
      for (int ch = 0; ch < chs; ++ch) {
        dryDelayLine[(size_t)(delayPtr * numChannels + ch)] = buffer.getSample(ch, i);
        const float dry = dryDelayLine[(size_t)(read * numChannels + ch)];
        buffer.setSample(ch, i, dry + amount * (octave - dry));
      }
      delayPtr = (delayPtr + 1) % delayLineSize;

      float detected = 0.0f;
      for (int ch = 0; ch < chs; ++ch)
        detected = std::max(detected, std::abs(buffer.getSample(ch, i)));
      const float coefficient = detected > envFollower ? attackCoef : releaseCoef;
      envFollower = detected + coefficient * (envFollower - detected);
      const float cutoff = juce::jlimit(40.0f, std::min(12000.0f, sampleRate * 0.45f),
                                        150.0f + 5500.0f * envRange01 * envFollower);
      envFilter.setCutoffFrequency(cutoff);
      envFilter.setResonance(juce::jmap(envRange01, 0.0f, 1.0f, 2.0f, 8.0f));
      const float envelopeMix = envEnable.getNextValue();
      for (int ch = 0; ch < chs; ++ch) {
        const float dry = buffer.getSample(ch, i);
        const float wet = envFilter.processSample(ch, dry);
        buffer.setSample(ch, i, dry + envelopeMix * (wet - dry));
      }
    }
  }

private:
  static inline float softClipTanh(float x, float k) noexcept {
    const float a = std::tanh(k);
    return std::tanh(k * x) / (a != 0.0f ? a : 1.0f);
  }


  float sampleRate{44100.0f};
  int maxBlockSize{512};
  int numChannels{2};
  bool prepared{false};

  PitchShifter shifter;
  PitchShifter shifterUp;
  LiveOctaver liveOctaver;
  std::unique_ptr<juce::dsp::Oversampling<float>> liveOS;
  juce::AudioBuffer<float> liveVoiceBuffer;
  bool liveMode = false;
  bool voiceSleep=true;
  std::vector<float> dryScratch;
  std::vector<float> subScratch;
  std::vector<float> upScratch;

  // Parameters
  bool octOn = false;
  juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> oct1Sm{0.0f};
  juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> oct2Sm{0.0f};
  juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> octMixSm{0.0f};

  juce::SmoothedValue<float> octEnable{0.0f}, envEnable{0.0f};
  bool envOn = false;
  float envAttack01 = 0.0f;
  float envDecay01 = 0.0f;
  float envRange01 = 0.0f;

  // Octaver state
  float octEnv{0.0f};

  // Envelope State
  juce::dsp::StateVariableTPTFilter<float> envFilter;
  float envFollower{0.0f};

  // Pre-Shifter HPF for tracking stability
  juce::dsp::IIR::Filter<float> preShifterHPF;

  // Latency compensation for Dry Signal
  // NOTE: ensure this size > shifter.getLatency() at all samplerates
  static const int delayLineSize = 4096;
  std::vector<float> dryDelayLine;
  int delayPtr = 0;
};
