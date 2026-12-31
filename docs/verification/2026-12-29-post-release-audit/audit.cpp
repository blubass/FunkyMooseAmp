#include "/Users/uwearthurfelchle/Developer/WalterApp/FunkyMooseAmp/Source/dsp/OutputModule.h"
#include "/Users/uwearthurfelchle/Developer/WalterApp/FunkyMooseAmp/Source/dsp/AmpBlock.h"
#include "/Users/uwearthurfelchle/Developer/WalterApp/FunkyMooseAmp/Source/dsp/OctEnvModule.h"
#include "/Users/uwearthurfelchle/Developer/WalterApp/FunkyMooseAmp/Source/dsp/CabSim.h"
#include "/Users/uwearthurfelchle/Developer/WalterApp/FunkyMooseAmp/Source/dsp/YinPitch.h"
#include <stdexcept>
#define CHECK(x) do { if (!(x)) throw std::runtime_error("Failed audit invariant: " #x); } while(false)
#include <chrono>
#include <fstream>
#include <iostream>
#include <vector>
#include <algorithm>
constexpr double rate=48000, pi=3.141592653589793;
using Clock=std::chrono::steady_clock;
float stimulus(int n){return float(0.13*std::sin(n*2*pi*55/rate)+0.04*std::sin(n*2*pi*131/rate));}
std::vector<float> output(bool autoGain){
 OutputModule out;out.prepare({rate,128,1});out.setAutoGain(autoGain);out.setGainDecibels(0);out.setMonoMakerEnabled(false);out.setThickness(1.3f);
 juce::AudioBuffer<float> buffer(1,128);std::vector<float> result(48000);
 for(int off=0;off<48000;off+=128){int n=std::min(128,48000-off);for(int i=0;i<n;++i)buffer.setSample(0,i,stimulus(off+i));auto block=juce::dsp::AudioBlock<float>(buffer).getSubBlock(0,n);juce::dsp::ProcessContextReplacing<float> ctx(block);out.process(ctx);out.processMaster(ctx);for(int i=0;i<n;++i)result[off+i]=buffer.getSample(0,i);}
 return result;
}
std::vector<float> eq(int size){
 AmpBlock wrapped;wrapped.prepare({rate,512,1});auto& amp=wrapped.getAmp();amp.setAmpOn(true);amp.setTubeOn(false);amp.setVolumeDb(0);amp.setInputGainDb(0);amp.setAutoGain(false);
 juce::AudioBuffer<float> buffer(1,512);std::vector<float> result(48000);
 for(int off=0;off<48000;off+=size){if(off==6144)amp.setBassDb(12);int n=std::min(size,48000-off);for(int i=0;i<n;++i)buffer.setSample(0,i,stimulus(off+i));auto block=juce::dsp::AudioBlock<float>(buffer).getSubBlock(0,n);juce::dsp::ProcessContextReplacing<float> ctx(block);wrapped.process(ctx);for(int i=0;i<n;++i)result[off+i]=buffer.getSample(0,i);}
 return result;
}
void bench(bool enabled,int size){
 OctEnvModule oct;oct.setLiveMode(true);oct.prepare({rate,(juce::uint32)size,2});oct.setOctaveOn(enabled);oct.setOctave1(.4f);oct.setOctave2(.4f);oct.setOctaveMix(.5f);oct.setEnvelopeOn(false);
 juce::AudioBuffer<float> buffer(2,size);auto b=juce::dsp::AudioBlock<float>(buffer);juce::dsp::ProcessContextReplacing<float> ctx(b);std::vector<double> times;times.reserve(10000);double sum=0;
 for(int block=-500;block<10000;++block){for(int i=0;i<size;++i){float x=stimulus((block+500)*size+i);buffer.setSample(0,i,x);buffer.setSample(1,i,x*.93f);}auto start=Clock::now();oct.process(ctx);auto end=Clock::now();if(block>=0)times.push_back(std::chrono::duration<double,std::micro>(end-start).count());sum+=buffer.getSample(0,size-1);}
 std::sort(times.begin(),times.end());std::cout<<"octaver enabled="<<enabled<<" block="<<size<<" median_us="<<times[5000]<<" p99_us="<<times[9899]<<" p999_us="<<times[9989]<<" max_us="<<times.back()<<" checksum="<<sum<<'\n';
}
void outputAlias(){
 OutputModule out;out.prepare({rate,128,1});out.setGainDecibels(0);out.setMonoMakerEnabled(false);out.setThickness(1);
 juce::AudioBuffer<float> buffer(1,128);double real=0,imag=0;
 for(int off=0;off<48000;off+=128){int n=std::min(128,48000-off);for(int i=0;i<n;++i)buffer.setSample(0,i,float(.5*std::sin((off+i)*2*pi*9000/rate)));auto block=juce::dsp::AudioBlock<float>(buffer).getSubBlock(0,n);juce::dsp::ProcessContextReplacing<float> ctx(block);out.process(ctx);for(int i=0;i<n;++i){double value=buffer.getSample(0,i);CHECK(std::isfinite(value));real+=value*std::cos((off+i)*2*pi*3000/rate);imag-=value*std::sin((off+i)*2*pi*3000/rate);}}
 double amp=2*std::sqrt(real*real+imag*imag)/48000;std::cout<<"base_rate_output_9k_input_peak_0.5_folded_3k_amplitude="<<amp<<" dbfs="<<20*std::log10(amp)<<'\n';
}
void tunerAndPitch(){
 YinPitch yin;yin.prepare(rate,8192);std::vector<float> x(8192);for(int i=0;i<8192;++i)x[i]=stimulus(i);std::vector<double> elapsed;
 for(int run=0;run<7;++run){auto start=Clock::now();auto result=yin.process(x.data(),8192);auto end=Clock::now();elapsed.push_back(std::chrono::duration<double,std::milli>(end-start).count());CHECK(result.valid);}
 std::sort(elapsed.begin(),elapsed.end());std::cout<<"tuner_8192_median_ms="<<elapsed[3]<<" max_ms="<<elapsed.back()<<" pairs_per_frame="<<(8192LL*8191/2)<<'\n';
 for(double hz:{30.867706,55.0,164.813778}){LivePitchTracker tracker;tracker.prepare(rate*4);int first=-1;for(int i=0;i<int(rate*4*.3);++i){tracker.processSample(float(.12*std::sin(i*2*pi*hz/(rate*4))));if(first<0&&tracker.hasPitch()&&std::abs(tracker.getPitch()/hz-1)<.015)first=i;}std::cout<<"tracker_frequency="<<hz<<" first_correct_confidence_ms="<<1000*(first+1)/(rate*4)<<'\n';CHECK(first>=0);}
}
int main(int argc,char** argv){juce::ScopedNoDenormals denormals;if(argc==2&&std::string(argv[1])=="--alias-only"){outputAlias();return 0;}
 auto a=output(false),b=output(true);float error=0;for(size_t i=0;i<a.size();++i)error=std::max(error,std::abs(a[i]-b[i]));std::cout<<"output_autogain_max_difference="<<error<<'\n';for(float v:a)CHECK(std::isfinite(v));CHECK(*std::max_element(a.begin(),a.end())>.01f);
 a=eq(32);b=eq(512);error=0;double sum=0;for(size_t i=6144;i<a.size();++i){float d=a[i]-b[i];error=std::max(error,std::abs(d));sum+=d*d;}std::cout<<"eq_32_vs_512_automation_max_difference="<<error<<" rms_difference="<<std::sqrt(sum/(a.size()-6144))<<'\n';
 juce::File bad("/private/tmp/fm-audit-1.41.2/invalid.wav");bad.replaceWithText("invalid WAV test fixture, no audio");{CabSim cab;cab.prepare({rate,128,1});bool accepted=cab.loadCustomIr(bad.getFullPathName());std::cout<<"invalid_existing_wav_accepted="<<accepted<<" loaded_flag="<<cab.isCustomIrLoaded<<'\n';}
 tunerAndPitch();if(argc==2&&std::string(argv[1])=="--checks-only")return 0;
 for(int trial=0;trial<3;++trial){std::cout<<"trial="<<trial<<'\n';for(int size:{32,64,128})for(bool enabled:{false,true})bench(enabled,size);}
 return 0;
}
