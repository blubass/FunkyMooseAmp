#pragma once

#include "DspIncludes.h"
#include "ResidualSaturator.h"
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
    monoFade.reset(spec.sampleRate,.02);monoFade.setCurrentAndTargetValue(monoMakerEnabled&&monoMakerFreq>20?1.f:0.f);
    monoFrequency.reset(spec.sampleRate,.05);monoFrequency.setCurrentAndTargetValue(juce::jmax(20.f,monoMakerFreq));monoControl=0;
    reference.setSize((int)spec.numChannels,(int)spec.maximumBlockSize);
    saturators.resize(spec.numChannels);
    for(auto& shaper:saturators)shaper.reset();
    enableComp.reset(spec.sampleRate,.02);enableComp.setCurrentAndTargetValue(autoGainEnabled&&refined?1.f:0.f);
    modernBlend.reset(spec.sampleRate,.02);modernBlend.setCurrentAndTargetValue(refined?1.f:0.f);
    energyCoefficient=1-std::exp(-1/(spec.sampleRate*.4));
    gainCoefficient=1-std::exp(-1/(spec.sampleRate*.5));
    referenceEnergy=wetEnergy=0;gainTarget=autoGainComp=1;control=0;activeSamples=0;
    prepared = true;
  }

  void reset() {
    outGain.reset();
    sideHighPass.reset();
    inRmsSmooth = 0.0f;
    outRmsSmooth = 0.0f;
    autoGainComp = gainTarget = 1.0f;
    for(auto& shaper:saturators)shaper.reset();
    referenceEnergy=wetEnergy=0;control=0;activeSamples=0;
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
  void resetAutoGainComp() noexcept { referenceEnergy=wetEnergy=0;activeSamples=0; }
  void setModernProcessing(bool value) noexcept { refined=value; }
  void captureReference(juce::dsp::AudioBlock<float> source) noexcept {
    referenceAvailable=true;
    for(size_t ch=0;ch<source.getNumChannels();++ch)
      for(size_t i=0;i<source.getNumSamples();++i) {
        const float x=source.getSample(ch,(int)i);
        reference.setSample((int)ch,(int)i,std::isfinite(x)?juce::jlimit(-16.f,16.f,x):0.f);
      }
  }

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

    // Sanitize before the stateful M/S filter, rather than hiding poisoned
    // state with a finite-output guard after processing.
    auto safeBlock=ctx.getOutputBlock();
    for(size_t ch=0;ch<safeBlock.getNumChannels();++ch)
      for(size_t i=0;i<safeBlock.getNumSamples();++i) {
        const float x=safeBlock.getSample(ch,(int)i);
        safeBlock.setSample(ch,(int)i,std::isfinite(x)?juce::jlimit(-1.e12f,1.e12f,x):0.f);
      }

    // 0. Mono Maker (Pre Output Gain)
    if (!refined && monoMakerEnabled && monoMakerFreq > 20.0f) {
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

    if(refined) {
      auto block=ctx.getOutputBlock();
      monoFade.setTargetValue(monoMakerEnabled&&monoMakerFreq>20?1.f:0.f);
      monoFrequency.setTargetValue(juce::jmax(20.f,monoMakerFreq));
      for(size_t i=0;i<block.getNumSamples();++i) {
        const float frequency=monoFrequency.getNextValue(),amount=monoFade.getNextValue();
        if(monoControl++==0 && std::abs(frequency-lastMonoMakerFreq)>.1f){sideHighPass.setCutoffFrequency(frequency);lastMonoMakerFreq=frequency;}
        if(monoControl==32)monoControl=0;
        if(block.getNumChannels()==2) {
          const float l=block.getSample(0,(int)i),r=block.getSample(1,(int)i);
          const float mid=.5f*(l+r),side=.5f*(l-r),filtered=sideHighPass.processSample(0,side);
          const float blended=side+amount*(filtered-side);
          block.setSample(0,(int)i,mid+blended);block.setSample(1,(int)i,mid-blended);
        }
      }
    }

    // Character processing belongs to the wet path; common master gain and
    // peak protection run only after the global DI blend via processMaster().
    auto &buffer = ctx.getOutputBlock();

    const int n = (int)buffer.getNumSamples();
    const int chs = (int)buffer.getNumChannels();
    double inSum = 0.0;
    enableComp.setTargetValue(autoGainEnabled&&refined?1.f:0.f);
    modernBlend.setTargetValue(refined?1.f:0.f);
    for(int i=0;i<n;++i) {
      double inputPower=0,processedPower=0;
      const float modern=modernBlend.getNextValue();
      for(int ch=0;ch<chs;++ch) {
        const float input=std::isfinite(buffer.getSample(ch,i))?buffer.getSample(ch,i):0.f;
        const float referenceSample=referenceAvailable?reference.getSample(ch,i):input;
        inSum+=(double)(refined?referenceSample:input)*(refined?referenceSample:input);
        const double x=juce::jlimit(-64.0,64.0,(double)input*thickness);
        const float old=input*thickness;
        const float legacy=std::isfinite(old)?old/(1.f+std::abs(old)):0.f;
        const double improved=saturators[(size_t)ch].process(x,modern>0);
        const float value=modern<=0?legacy:modern>=1?(float)improved:(float)(legacy+modern*(improved-legacy));
        buffer.setSample(ch,i,value);
        const float ref=referenceAvailable?reference.getSample(ch,i):input;
        inputPower+=std::isfinite(ref)?(double)ref*ref:0;
        processedPower+=(double)value*value;
      }
      referenceEnergy+=energyCoefficient*(inputPower/chs-referenceEnergy);
      wetEnergy+=energyCoefficient*(processedPower/chs-wetEnergy);
      if(referenceEnergy>1.e-6)activeSamples=std::min(activeSamples+1,(int)(sampleRate*.1)+1);
      if(!autoGainEnabled||!refined)gainTarget=1;
      else if(activeSamples>(int)(sampleRate*.1)&&referenceEnergy>1.e-6&&wetEnergy>1.e-10)
        gainTarget=juce::jlimit(.25,4.0,std::sqrt(referenceEnergy/wetEnergy));
      autoGainComp+=(float)(gainCoefficient*(gainTarget-autoGainComp));
      const float compensation=1+enableComp.getNextValue()*(autoGainComp-1);
      for(int ch=0;ch<chs;++ch)buffer.setSample(ch,i,buffer.getSample(ch,i)*compensation);
    }
    referenceAvailable=false;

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
  double referenceEnergy=0,wetEnergy=0,energyCoefficient=0,gainCoefficient=0,gainTarget=1;
  int control=0,activeSamples=0;
  bool refined=true,referenceAvailable=false;
  juce::AudioBuffer<float> reference;
  std::vector<ResidualSaturator> saturators;
  juce::SmoothedValue<float> enableComp{0},modernBlend{1},monoFade{0},monoFrequency{20};
  int monoControl=0;

  void updateMonoMaker() {
    if (std::abs(monoMakerFreq - lastMonoMakerFreq) < 0.1f)
      return;

    sideHighPass.setCutoffFrequency(monoMakerFreq);
    lastMonoMakerFreq = monoMakerFreq;
  }


};
