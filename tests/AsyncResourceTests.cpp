#include "../Source/dsp/CabSim.h"
#include "../Source/dsp/OctEnvModule.h"
#include "../Source/engine/TunerAnalyzer.h"
#include <iostream>
#include <thread>
#include <chrono>
namespace {int failed=0;void check(bool v,const char* s,double metric=0){std::cout<<(v?"PASS ":"FAIL ")<<s<<" metric="<<metric<<'\n';failed+=!v;}}
int main(int argc,char** argv){juce::ScopedNoDenormals denormals;
 auto dir=argc>1?juce::File(argv[1]):juce::File::getCurrentWorkingDirectory().getChildFile("async-fixtures");check(dir.createDirectory().wasOk(),"Async fixture directory available");
 auto one=dir.getNonexistentChildFile("one",".wav"),two=dir.getNonexistentChildFile("two",".wav");
 auto fixture=[](const juce::File& file,float delayed){juce::WavAudioFormat format;std::unique_ptr<juce::OutputStream> stream=file.createOutputStream();auto writer=format.createWriterFor(stream,juce::AudioFormatWriterOptions{}.withSampleRate(48000).withNumChannels(1).withBitsPerSample(24));juce::AudioBuffer<float> data(1,512);data.clear();data.setSample(0,0,1);data.setSample(0,128,delayed);return writer&&writer->writeFromAudioSampleBuffer(data,0,512);};
 check(fixture(one,.3f)&&fixture(two,-.25f),"Finite IR stress fixtures written");
 {IRLoader loader;CabSim cab;cab.setIRSource(loader);loader.request(one.getFullPathName());loader.configure({48000,64,2});cab.prepare({48000,64,2});cab.setCabType(3);
  check(loader.getStatus()==IRLoader::Status::ready,"IR is ready before first restored/offline callback");
  std::atomic<bool> stop{false},finite{true};std::atomic<int> blocks{0};
  std::thread audio([&]{juce::ScopedNoDenormals no;juce::AudioBuffer<float> buffer(2,64);auto b=juce::dsp::AudioBlock<float>(buffer);juce::dsp::ProcessContextReplacing<float> ctx(b);while(!stop.load()){for(int ch=0;ch<2;++ch)for(int i=0;i<64;++i)buffer.setSample(ch,i,.05f);cab.process(ctx);for(int ch=0;ch<2;++ch)for(int i=0;i<64;++i)if(!std::isfinite(buffer.getSample(ch,i)))finite.store(false);blocks.fetch_add(1);}});
  bool requests=true;for(int n=0;n<24;++n){loader.request((n%2?one:two).getFullPathName());for(int wait=0;wait<1000&&loader.getStatus()==IRLoader::Status::loading;++wait)std::this_thread::sleep_for(std::chrono::milliseconds(1));requests&=loader.getStatus()==IRLoader::Status::ready;std::this_thread::sleep_for(std::chrono::milliseconds(2));}
  loader.request({});std::this_thread::sleep_for(std::chrono::milliseconds(10));stop.store(true);audio.join();check(finite&&requests&&blocks>0,"Concurrent worker IR swaps, fades and clear remain finite",blocks.load());
 }
 one.deleteFile();two.deleteFile();
 for(double rate:{44100.,48000.,96000.,192000.}){
  AudioFifo fifo;fifo.prepare(1,16384);std::atomic<bool> enabled{true};TunerAnalyzer worker(fifo,enabled);worker.prepare(rate);
  std::array<float,512> input{};const double hz=30.867706;bool acquired=false;
  for(int off=0;off<(int)(rate*.5);off+=512){for(int i=0;i<512;++i)input[(size_t)i]=(float)(.1*std::sin((off+i)*juce::MathConstants<double>::twoPi*hz/rate));while(fifo.getNumReady()>12000)std::this_thread::sleep_for(std::chrono::milliseconds(2));fifo.push(input.data(),512);std::this_thread::sleep_for(std::chrono::milliseconds(4));const float f=worker.getFrequency();acquired|=f>0&&std::abs(1200*std::log2(f/hz))<10;}
  for(int i=0;i<100&&!acquired;++i){std::this_thread::sleep_for(std::chrono::milliseconds(2));const float f=worker.getFrequency();acquired=f>0&&std::abs(1200*std::log2(f/hz))<10;}
  check(acquired,"Decimated background tuner tracks Low B",rate);
  enabled.store(false);std::this_thread::sleep_for(std::chrono::milliseconds(60));check(worker.getFrequency()==0,"Disabled tuner publishes no stale pitch");worker.stop();
 }
 OctEnvModule asleep,awake;
 for(auto* oct:{&asleep,&awake}){oct->setLiveMode(true);oct->prepare({48000,64,1});oct->setOctave1(.4f);oct->setOctave2(.4f);oct->setOctaveMix(.5f);}
 awake.setVoiceSleepEnabled(false);juce::AudioBuffer<float> a(1,64),b(1,64);float maxError=0;
 for(int off=0;off<48000;off+=64){if(off==24000){asleep.setOctaveOn(true);awake.setOctaveOn(true);}for(int i=0;i<64;++i)a.setSample(0,i,(float)(.1*std::sin((off+i)*juce::MathConstants<double>::twoPi*55/48000)));b.makeCopyOf(a);auto x=juce::dsp::AudioBlock<float>(a),y=juce::dsp::AudioBlock<float>(b);juce::dsp::ProcessContextReplacing<float> c(x),d(y);asleep.process(c);awake.process(d);if(off>=24000)for(int i=0;i<64;++i)maxError=std::max(maxError,std::abs(a.getSample(0,i)-b.getSample(0,i)));}
 check(maxError<.003f,"Voice sleep resumes within bounded synthetic fade difference",maxError);
 std::cout<<"Async failures="<<failed<<'\n';return failed?1:0;
}
