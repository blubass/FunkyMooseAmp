#include "../Source/PluginProcessor.h"
#include "../Source/engine/FactoryPresets.h"
#include <complex>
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
double alias(bool refined){
 OutputModule out;out.setModernProcessing(refined);out.prepare({rate,128,1});out.setThickness(1);out.setAutoGain(false);out.setMonoMakerEnabled(false);
 juce::AudioBuffer<float> buffer(1,128);std::complex<double> sum{};
 for(int off=0;off<48000;off+=128){int n=std::min(128,48000-off);for(int i=0;i<n;++i)buffer.setSample(0,i,(float)(.5*std::sin((off+i)*2*pi*9000/rate)));auto b=juce::dsp::AudioBlock<float>(buffer).getSubBlock(0,n);juce::dsp::ProcessContextReplacing<float> ctx(b);out.process(ctx);for(int i=0;i<n;++i)sum+=(double)buffer.getSample(0,i)*std::polar(1.,-2*pi*3000*(off+i)/rate);}
 return 2*std::abs(sum)/48000;
}
std::vector<float> gain(bool enabled){
 OutputModule out;out.setAutoGain(enabled);out.prepare({rate,128,1});out.setMonoMakerEnabled(false);out.setThickness(1);
 juce::AudioBuffer<float> buffer(1,128);std::vector<float> result(192000);
 for(int off=0;off<192000;off+=128){for(int i=0;i<128;++i)buffer.setSample(0,i,(float)(.1*std::sin((off+i)*2*pi*55/rate)));auto b=juce::dsp::AudioBlock<float>(buffer);out.captureReference(b);b.multiplyBy(3.f);juce::dsp::ProcessContextReplacing<float> ctx(b);out.process(ctx);out.processMaster(ctx);for(int i=0;i<128;++i)result[(size_t)(off+i)]=buffer.getSample(0,i);}
 return result;
}
double rms(const std::vector<float>& x,size_t start){double energy=0;for(size_t i=start;i<x.size();++i)energy+=(double)x[i]*x[i];return std::sqrt(energy/(x.size()-start));}
}
int main(){juce::ScopedJuceInitialiser_GUI gui;juce::ScopedNoDenormals denormals;
 const auto baseline=eq(32,true);for(int size:{1,64,127,512}){const auto other=eq(size,true);float error=0;for(size_t i=6144;i<other.size();++i)error=std::max(error,std::abs(other[i]-baseline[i]));check(error<2.e-6,"Refined EQ automation is independent of host partition",error);}
 const double oldAlias=alias(false),newAlias=alias(true);std::cout<<"Output folded 3k alias original="<<oldAlias<<" refined="<<newAlias<<" improvement-dB="<<20*std::log10(oldAlias/newAlias)<<'\n';check(newAlias<oldAlias*.5,"Output residual ADAA reduces selected alias stress component by at least 6 dB");
 const auto off=gain(false),on=gain(true);double peakDifference=0;for(int i=0;i<480;++i)peakDifference=std::max(peakDifference,(double)std::abs(off[(size_t)i]-on[(size_t)i]));
 const double expected=.1/std::sqrt(2.);check(std::abs(rms(on,144000)-expected)<std::abs(rms(off,144000)-expected)*.25,"Global Auto-Gain moves loud wet signal toward pre-chain reference",rms(on,144000));check(peakDifference<1.e-7,"Slow compensation preserves the initial attack",peakDifference);
 ResidualSaturator shaper;bool finite=true;for(double x:{0.,1.e-20,-1.e-8,.001,-.1,1.,-10.}){double y=0;for(int i=0;i<10;++i)y=shaper.process(x,true);finite&=std::isfinite(y)&&std::abs(y-x/(1+std::abs(x)))<1.e-6;}check(finite,"Residual antiderivative is stable near silence and at constant input");
 FunkyMooseAudioProcessor modern,restored;check(modern.isRefinedSound(),"New instances use refined processing");juce::MemoryBlock state;modern.getStateInformation(state);restored.setStateInformation(state.getData(),(int)state.getSize());check(restored.isRefinedSound(),"Refined processing survives session roundtrip");auto legacy=modern.apvts.copyState();legacy.removeProperty("processingRevision",nullptr);auto xml=legacy.createXml();juce::AudioProcessor::copyXmlToBinary(*xml,state);restored.setStateInformation(state.getData(),(int)state.getSize());check(!restored.isRefinedSound(),"Old sessions preserve original output/Auto-Gain behavior");restored.setRefinedSound(true);restored.getStateInformation(state);modern.setStateInformation(state.getData(),(int)state.getSize());check(modern.isRefinedSound(),"Explicit sound opt-in is saved");
 check(std::size(FactoryPresets::all)==15,"All original factory presets remain present");for(const auto& preset:FactoryPresets::all){bool matches=true;modern.loadPreset(preset.name);for(size_t i=0;i<preset.count;++i){auto* parameter=modern.apvts.getParameter(preset.values[i].id);if(!parameter){matches=false;continue;}const auto wanted=parameter->convertFrom0to1(parameter->convertTo0to1((float)preset.values[i].value));matches&=std::abs(modern.apvts.getRawParameterValue(preset.values[i].id)->load()-wanted)<1.e-5;}check(matches,"All assignments retained for factory preset");}
 // Progressive confidence may lock early only when correlation is very high.
 for(double hz:{30.867706,55.,164.813778}){LivePitchTracker tracker;tracker.prepare(192000);int first=-1;for(int i=0;i<57600;++i){tracker.processSample((float)(.12*std::sin(i*2*pi*hz/192000)));if(first<0&&tracker.hasPitch()&&std::abs(tracker.getPitch()/hz-1)<.015)first=i;}double ms=1000.*(first+1)/192000;check(first>=0&&ms<76,"Progressive tracker acquires clean bass tones before former 76 ms",ms);}
 std::cout<<"Quality failures="<<failures<<'\n';return failures?1:0;
}
