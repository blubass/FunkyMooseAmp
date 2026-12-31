#include "../Source/PluginProcessor.h"
#include <iostream>
#include <limits>
namespace {int failures=0;void check(bool v,const char* s){std::cout<<(v?"PASS ":"FAIL ")<<s<<'\n';failures+=!v;}}
int main(){juce::ScopedJuceInitialiser_GUI gui;juce::ScopedNoDenormals no;
 for(bool processor:{false,true}){
  FunkyMooseAudioProcessor p;p.setRateAndBufferSizeDetails(48000,64);p.prepareToPlay(48000,64);
  OutputModule out;out.setMonoMakerEnabled(true);out.setMonoMakerFreq(80);out.prepare({48000,64,2});
  juce::AudioBuffer<float> buffer(2,64);juce::MidiBuffer midi;double energy=0;bool finite=true;
  for(int block=0;block<1000;++block){for(int ch=0;ch<2;++ch)for(int i=0;i<64;++i)buffer.setSample(ch,i,(float)(.1*std::sin((block*64+i)*juce::MathConstants<double>::twoPi*55/48000)*(ch?.7:1.)));
   if(block==0){buffer.setSample(0,0,std::numeric_limits<float>::quiet_NaN());buffer.setSample(1,1,std::numeric_limits<float>::infinity());buffer.setSample(0,2,std::numeric_limits<float>::max());}
   if(processor)p.processBlock(buffer,midi);else{auto b=juce::dsp::AudioBlock<float>(buffer);juce::dsp::ProcessContextReplacing<float> ctx(b);out.process(ctx);out.processMaster(ctx);}
   for(int ch=0;ch<2;++ch)for(int i=0;i<64;++i){const float x=buffer.getSample(ch,i);finite&=std::isfinite(x);if(block>900)energy+=(double)x*x;}
  }
  check(finite,processor?"Processor output remains finite after invalid input":"Output module remains finite after invalid input");
  check(energy>.001,processor?"Processor recovers audible finite signal after invalid input":"Output filters recover audible finite signal after invalid input");
 }
 return failures?1:0;
}
