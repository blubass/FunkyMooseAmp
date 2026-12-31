#pragma once
#include "DspIncludes.h"
class SmoothLowCut {
public:
 void prepare(const juce::dsp::ProcessSpec& spec){filter.prepare(spec);*filter.state=juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(spec.sampleRate,40.f);dry.setSize((int)spec.numChannels,(int)spec.maximumBlockSize);amount.reset(spec.sampleRate,.02);amount.setCurrentAndTargetValue(enabled?1.f:0.f);}
 void reset(){filter.reset();}
 void setEnabled(bool value)noexcept{enabled=value;}
 void process(const juce::dsp::ProcessContextReplacing<float>& ctx){auto out=ctx.getOutputBlock();auto d=juce::dsp::AudioBlock<float>(dry).getSubsetChannelBlock(0,out.getNumChannels()).getSubBlock(0,out.getNumSamples());d.copyFrom(ctx.getInputBlock());filter.process(ctx);amount.setTargetValue(enabled?1.f:0.f);for(size_t i=0;i<out.getNumSamples();++i){float mix=amount.getNextValue();for(size_t ch=0;ch<out.getNumChannels();++ch){float x=d.getSample((int)ch,(int)i),y=out.getSample((int)ch,(int)i);out.setSample((int)ch,(int)i,mix<=0?x:mix>=1?y:x+mix*(y-x));}}}
private:
 juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,juce::dsp::IIR::Coefficients<float>> filter;
 juce::AudioBuffer<float> dry;juce::SmoothedValue<float> amount{0};bool enabled=false;
};
