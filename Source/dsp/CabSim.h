#pragma once
#include "DspIncludes.h"
#include "../engine/IRLoader.h"

class CabSim {
public:
  enum Type { Bypass = 0, Cab4x10 = 1, Cab1x15 = 2, CustomIR = 3 };
  CabSim() = default;
  ~CabSim() { delete current; delete previous; } // processor lifetime, not audio
  void setIRSource(IRLoader& source) noexcept { loader = &source; }
  void prepare(const juce::dsp::ProcessSpec& spec) {
    delete current; current = nullptr; delete previous; previous = nullptr;
    for (auto* b : {&dry, &four, &fifteen, &ir, &oldIR})
      b->setSize((int)spec.numChannels, (int)spec.maximumBlockSize);
    profile4.prepare(spec, true); profile15.prepare(spec, false);
    for (auto& value : weights) { value.reset(spec.sampleRate, .02); value.setCurrentAndTargetValue(0); }
    mix.reset(spec.sampleRate, .02); mix.setCurrentAndTargetValue(targetMix);
    irFade.reset(spec.sampleRate, .02); irFade.setCurrentAndTargetValue(1);
    first = true; transition = false;
  }
  void reset() {
    profile4.reset(); profile15.reset();
    if (current && current->convolution) current->convolution->reset();
    if (previous && previous->convolution) previous->convolution->reset();
  }
  void setCabType(int value) noexcept { type = juce::jlimit(0,3,value); }
  void setMix(float value) noexcept { targetMix = juce::jlimit(0.f,1.f,value); }
  float getLatencySamples() const noexcept { return 0; }
  void process(const juce::dsp::ProcessContextReplacing<float>& ctx) {
    auto out = ctx.getOutputBlock(); const auto n = out.getNumSamples(), channels = out.getNumChannels();
    if (n == 0) return;
    if (loader && !transition) {
      if (auto* next = loader->take()) {
        if (next->specVersion != loader->getSpecVersion()) loader->retire(next);
        else {
          previous = current; current = next;
          // A prepared session starts through its IR immediately. Only live
          // replacements need a dry/old-to-new crossfade.
          transition = !first;
          irFade.setCurrentAndTargetValue(transition ? 0.f : 1.f);
          if (transition) irFade.setTargetValue(1);
        }
      }
    }
    auto view = [n,channels](juce::AudioBuffer<float>& b) {
      return juce::dsp::AudioBlock<float>(b).getSubsetChannelBlock(0,channels).getSubBlock(0,n);
    };
    auto d = view(dry), a = view(four), b = view(fifteen), c = view(ir), old = view(oldIR);
    d.copyFrom(ctx.getInputBlock()); a.copyFrom(d); b.copyFrom(d); c.copyFrom(d); old.copyFrom(d);
    profile4.process(a); profile15.process(b);
    renderIR(current,c);
    if (transition) renderIR(previous,old);
    for (int i=0;i<3;++i) {
      const float target = type == i+1 ? 1.f : 0.f;
      if (first) weights[(size_t)i].setCurrentAndTargetValue(target);
      else weights[(size_t)i].setTargetValue(target);
    }
    if (first) mix.setCurrentAndTargetValue(targetMix); else mix.setTargetValue(targetMix);
    first = false;
    for (size_t i=0;i<n;++i) {
      const float w4=weights[0].getNextValue(), w15=weights[1].getNextValue(), wIR=weights[2].getNextValue();
      const float amount=mix.getNextValue(), fade=irFade.getNextValue();
      for (size_t ch=0;ch<channels;++ch) {
        const float input=d.getSample((int)ch,(int)i);
        const float custom=transition ? old.getSample((int)ch,(int)i)+fade*(c.getSample((int)ch,(int)i)-old.getSample((int)ch,(int)i)) : c.getSample((int)ch,(int)i);
        out.setSample((int)ch,(int)i,input+amount*(w4*(a.getSample((int)ch,(int)i)-input)+w15*(b.getSample((int)ch,(int)i)-input)+wIR*(custom-input)));
      }
    }
    if (transition && !irFade.isSmoothing()) {
      // A retire slot was reserved by take(); the worker can only free more.
      if (loader) loader->retire(previous);
      previous=nullptr; transition=false;
    }
  }
private:
  struct Profile {
    using Filter=juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,juce::dsp::IIR::Coefficients<float>>;
    Filter hp,mid,lp;
    void prepare(const juce::dsp::ProcessSpec& spec,bool four) {
      for(auto* f:{&hp,&mid,&lp}) f->prepare(spec);
      using C=juce::dsp::IIR::ArrayCoefficients<float>;
      *hp.state=C::makeHighPass(spec.sampleRate,four?65.f:40.f);
      *lp.state=C::makeLowPass(spec.sampleRate,four?6500.f:4200.f);
      *mid.state=C::makePeakFilter(spec.sampleRate,four?400.f:160.f,four?.7f:1.f,four?.5f:1.4f);
      reset();
    }
    void reset(){hp.reset();mid.reset();lp.reset();}
    void process(juce::dsp::AudioBlock<float> b){juce::dsp::ProcessContextReplacing<float> ctx(b);hp.process(ctx);mid.process(ctx);lp.process(ctx);}
  };
  static void renderIR(IRLoader::Prepared* data,juce::dsp::AudioBlock<float> block) {
    if(data && data->convolution) {
      juce::dsp::ProcessContextReplacing<float> ctx(block); data->convolution->process(ctx);
      block.multiplyBy(1.99526231f);
    }
  }
  Profile profile4,profile15;
  juce::AudioBuffer<float> dry,four,fifteen,ir,oldIR;
  std::array<juce::SmoothedValue<float>,3> weights;
  juce::SmoothedValue<float> mix{1},irFade{1};
  IRLoader* loader=nullptr;
  IRLoader::Prepared *current=nullptr,*previous=nullptr;
  int type=0;float targetMix=1;bool first=true,transition=false;
  JUCE_DECLARE_NON_COPYABLE(CabSim)
};
