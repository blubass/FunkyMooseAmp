#define JUCE_SNAP_TO_ZERO(n) if (! ((n) < -1.0e-8f || (n) > 1.0e-8f)) (n) = 0;
#include "/Users/uwearthurfelchle/Developer/WalterApp/FunkyMooseAmp/Source/dsp/AmpBlock.h"
#include <iostream>
#include <vector>
namespace {
constexpr double rate=48000,pi=juce::MathConstants<double>::pi;int failures=0;
void check(bool value,const char* message,double metric=0){std::cout<<(value?"PASS ":"FAIL ")<<message<<" metric="<<metric<<'\n';failures+=!value;}
float signal(int i){return (float)(.13*std::sin(i*2*pi*55/rate)+.04*std::sin(i*2*pi*131/rate));}
std::vector<float> eq(int size,bool refined){
 AmpBlock block;block.getAmp().setModernProcessing(refined);block.prepare({rate,512,1});auto& amp=block.getAmp();amp.setAmpOn(true);amp.setTubeOn(false);amp.setAutoGain(false);amp.setVolumeDb(0);amp.setInputGainDb(0);
 juce::AudioBuffer<float> buffer(1,512);std::vector<float> result(48000);
 for(int off=0;off<48000;){if(off==6144)amp.setBassDb(12);int n=std::min(size,48000-off);if(off<6144)n=std::min(n,6144-off);for(int i=0;i<n;++i)buffer.setSample(0,i,signal(off+i));auto b=juce::dsp::AudioBlock<float>(buffer).getSubBlock(0,n);juce::dsp::ProcessContextReplacing<float> ctx(b);block.process(ctx);for(int i=0;i<n;++i)result[(size_t)(off+i)]=buffer.getSample(0,i);off+=n;}
 return result;
}
}
int main(){juce::ScopedNoDenormals no;auto base=eq(32,true);for(int size:{1,64,127,512}){auto x=eq(size,true);float error=0;for(size_t i=6144;i<x.size();++i)error=std::max(error,std::abs(x[i]-base[i]));std::cout<<size<<" maxerror="<<error<<"\n";} }
