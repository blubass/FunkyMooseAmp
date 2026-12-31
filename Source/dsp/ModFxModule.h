#pragma once

#include "DspIncludes.h"

//==============================================================================
// Modulation FX Module: Phaser + Chorus
//
// - Header-only, no extra CMake changes.
// - Keeps all phaser/chorus state out of PluginProcessor.
// - Uses JUCE dsp::Phaser and dsp::Chorus.
//
class ModFxModule {
public:
  void prepare(const juce::dsp::ProcessSpec &spec) {
    phaser.setMix(1.0f);
    chorus.setMix(1.0f);
    phaser.prepare(spec);
    chorus.prepare(spec);
    chorusCrossover.prepare(spec);

    // Chorus defaults (TC-ish fast)
    chorus.setCentreDelay(15.0f);
    chorus.setMix(1.0f);
    chorus.setFeedback(0.0f);
    chorusCrossover.setCutoffFrequency(chCrossoverHz);

    // Init Smoothers
    phMixSm.reset(spec.sampleRate, 0.05); // 50ms ramp
    chMixSm.reset(spec.sampleRate, 0.05);

    // Smoothers for On/Off to avoid clicks
    phOnSm.reset(spec.sampleRate, 0.02);
    chOnSm.reset(spec.sampleRate, 0.02);

    // Prepare temp buffer for parallel processing
    tempBuffer.setSize((int)spec.numChannels, (int)spec.maximumBlockSize);
    phaserBuffer.setSize((int)spec.numChannels, (int)spec.maximumBlockSize);
    dryBuffer.setSize((int)spec.numChannels, (int)spec.maximumBlockSize);
    lastPhRate = lastPhCol = lastChRate = lastChDepth = lastChCrossoverHz = -1.0f;
    chorusLowBuffer.setSize((int)spec.numChannels, (int)spec.maximumBlockSize);

    crossoverSmooth.reset(spec.sampleRate,.05);crossoverSmooth.setCurrentAndTargetValue(chCrossoverHz);controlCounter=0;
    prepared = true;
  }

  void reset() {
    phaser.reset();
    chorus.reset();
    chorusCrossover.reset();
  }

  void process(const juce::dsp::ProcessContextReplacing<float> &ctx) {
    auto main = ctx.getOutputBlock();
    const auto n = main.getNumSamples();
    const auto channels = main.getNumChannels();
    if (!prepared || n == 0) return;
    updateParams();
    auto dry = juce::dsp::AudioBlock<float>(dryBuffer).getSubsetChannelBlock(0, channels).getSubBlock(0, n);
    auto ph = juce::dsp::AudioBlock<float>(phaserBuffer).getSubsetChannelBlock(0, channels).getSubBlock(0, n);
    auto chBlock = juce::dsp::AudioBlock<float>(tempBuffer).getSubsetChannelBlock(0, channels).getSubBlock(0, n);
    dry.copyFrom(main);
    ph.copyFrom(main);
    juce::dsp::ProcessContextReplacing<float> phContext(ph);
    phaser.process(phContext);

    if (isParallel) {
      chBlock.copyFrom(dry);
    } else {
      for (size_t i = 0; i < n; ++i) {
        const float amount = phOnSm.getNextValue() * phMixSm.getNextValue();
        for (size_t ch = 0; ch < channels; ++ch) {
          const float d = dry.getSample((int)ch, (int)i);
          chBlock.setSample((int)ch, (int)i, d + amount * (ph.getSample((int)ch, (int)i) - d));
        }
      }
      // In serial mode the chorus blends against the phaser's result.
      dry.copyFrom(chBlock);
    }
    processChorusBand(chBlock);
    for (size_t i = 0; i < n; ++i) {
      const float chorusOn = chOnSm.getNextValue();
      const float chorusMix = chMixSm.getNextValue() * chorusOn;
      const float phaserOn = isParallel ? phOnSm.getNextValue() : 0.0f;
      const float phaserMix = isParallel ? phMixSm.getNextValue() * phaserOn : 0.0f;
      const float norm = std::max(1.0f, phaserOn + chorusOn);
      for (size_t ch = 0; ch < channels; ++ch) {
        const float d = dry.getSample((int)ch, (int)i);
        const float chorusDelta = chorusMix * (chBlock.getSample((int)ch, (int)i) - d);
        const float phaserDelta = phaserMix * (ph.getSample((int)ch, (int)i) - d);
        main.setSample((int)ch, (int)i, d + (isParallel ? (chorusDelta + phaserDelta) / norm : chorusDelta));
      }
    }
  }

  void updateParams() {
    // Mix and enable ramps advance once per audio frame in process().

    // Only update Rate/Feedback if they haven't been set recently or changed
    // These maps are fast, but the underlying dsp classes might do re-allocs or
    // heavy state resets
    if (std::abs(phRate01 - lastPhRate) > 0.001f ||
        std::abs(phColour01 - lastPhCol) > 0.001f) {
      phaser.setRate(juce::jmap(phRate01, 0.1f, 10.0f));
      phaser.setFeedback(juce::jmap(phColour01, -0.6f, 0.6f));
      lastPhRate = phRate01;
      lastPhCol = phColour01;
    }

    if (std::abs(chRate01 - lastChRate) > 0.001f ||
        std::abs(chDepth01 - lastChDepth) > 0.001f) {
      chorus.setRate(juce::jmap(chRate01, 0.1f, 5.0f));
      chorus.setDepth(juce::jlimit(0.0f, 1.0f, chDepth01));
      lastChRate = chRate01;
      lastChDepth = chDepth01;
    }

  }

  void setPhaserOn(bool on) noexcept {
    phOnSm.setTargetValue(on ? 1.0f : 0.0f);
  }
  void setPhaserRate(float v) noexcept { phRate01 = v; }
  void setPhaserMix(float v) noexcept { phMixSm.setTargetValue(v); }
  void setPhaserColour(float v) noexcept { phColour01 = v; }

  void setChorusOn(bool on) noexcept {
    chOnSm.setTargetValue(on ? 1.0f : 0.0f);
  }
  void setChorusRate(float v) noexcept { chRate01 = v; }
  void setChorusDepth(float v) noexcept { chDepth01 = v; }
  void setChorusMix(float v) noexcept { chMixSm.setTargetValue(v); }
  void setChorusCrossover(float hz) noexcept {
    chCrossoverHz = juce::jlimit(80.0f, 800.0f, hz);
  }

  void setModernProcessing(bool value) noexcept {refined=value;}
  void setParallel(bool parallel) noexcept { isParallel = parallel; }

private:
  void updateChorusCrossover() {
    if (std::abs(chCrossoverHz - lastChCrossoverHz) > 0.5f) {
      chorusCrossover.setCutoffFrequency(chCrossoverHz);
      lastChCrossoverHz = chCrossoverHz;
    }
  }

  void processChorusBand(juce::dsp::AudioBlock<float> block) {
    if(!refined)updateChorusCrossover();
    crossoverSmooth.setTargetValue(chCrossoverHz);

    juce::dsp::AudioBlock<float> lowBlock(chorusLowBuffer);
    auto lowSub = lowBlock.getSubsetChannelBlock(0, block.getNumChannels()).getSubBlock(0, block.getNumSamples());

    for(size_t i=0;i<block.getNumSamples();++i) {
      if(refined) {
        const float frequency=crossoverSmooth.getNextValue();
        if(controlCounter++==0&&std::abs(frequency-lastChCrossoverHz)>.05f){chorusCrossover.setCutoffFrequency(frequency);lastChCrossoverHz=frequency;}
        if(controlCounter==16)controlCounter=0;
      }
      for(size_t ch=0;ch<block.getNumChannels();++ch) {
        float low=0,high=0;chorusCrossover.processSample((int)ch,block.getSample((int)ch,(int)i),low,high);
        lowSub.setSample((int)ch,(int)i,low);block.setSample((int)ch,(int)i,high);
      }
    }

    juce::dsp::ProcessContextReplacing<float> chorusCtx(block);
    chorus.process(chorusCtx);
    block.add(lowSub);
  }

  juce::dsp::Phaser<float> phaser;
  juce::dsp::Chorus<float> chorus;
  juce::dsp::LinkwitzRileyFilter<float> chorusCrossover;
  bool prepared{false};
  bool refined=true;int controlCounter=0;juce::SmoothedValue<float> crossoverSmooth{180};

  // Smoothers for Mix parameters
  juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> phMixSm{0.0f};
  juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> chMixSm{0.0f};

  // Smoothers for On/Off bypass
  juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> phOnSm{0.0f};
  juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> chOnSm{0.0f};

  float phRate01 = 0.5f;
  float phColour01 = 0.5f;
  float chRate01 = 0.5f;
  float chDepth01 = 0.5f;
  float chCrossoverHz = 180.0f;

  // Cache for parameter updates
  float lastPhRate = -1.0f;
  float lastPhCol = -1.0f;
  float lastChRate = -1.0f;
  float lastChDepth = -1.0f;
  float lastChCrossoverHz = -1.0f;

  bool isParallel = false;
  juce::AudioBuffer<float> tempBuffer, phaserBuffer, dryBuffer;
  juce::AudioBuffer<float> chorusLowBuffer;
};
