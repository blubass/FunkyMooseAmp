#include "../Source/PluginProcessor.h"
#include <iostream>
#include <thread>
#include <new>
#include <cstdlib>
namespace { thread_local bool audio=false; thread_local int allocations=0,deletions=0; int failed=0;
void check(bool v,const char* name){std::cout<<(v?"PASS ":"FAIL ")<<name<<'\n';failed+=!v;}
void set(FunkyMooseAudioProcessor& p,const char* id,float v){auto* a=p.apvts.getParameter(id);a->setValueNotifyingHost(a->convertTo0to1(v));}
}
void* operator new(size_t n){if(audio)++allocations;if(auto* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](size_t n){return ::operator new(n);}void operator delete(void* p)noexcept{if(audio&&p)++deletions;std::free(p);}void operator delete[](void* p)noexcept{::operator delete(p);}void operator delete(void* p,size_t)noexcept{::operator delete(p);}void operator delete[](void* p,size_t)noexcept{::operator delete(p);}
#if defined(FUNKY_RTSAN) && defined(__clang__)
#define FM_RT [[clang::nonblocking]]
#else
#define FM_RT
#endif
void render(FunkyMooseAudioProcessor& p,juce::AudioBuffer<float>& b,juce::MidiBuffer& m) FM_RT {p.processBlock(b,m);}
void renderCab(CabSim& cab,const juce::dsp::ProcessContextReplacing<float>& ctx) FM_RT {cab.process(ctx);}
int main(int argc,char** argv){juce::ScopedJuceInitialiser_GUI gui;
 FunkyMooseAudioProcessor p;p.setRateAndBufferSizeDetails(48000,64);p.prepareToPlay(48000,64);
 juce::AudioBuffer<float> buffer(2,64);buffer.clear();juce::MidiBuffer midi;
 std::vector<juce::uint8> sysex(16384,1);sysex.front()=0xf0;sysex.back()=0xf7;midi.addEvent(sysex.data(),(int)sysex.size(),0);
 midi.addEvent(juce::MidiMessage::controllerEvent(1,1,127),32);
 allocations=deletions=0;audio=true;render(p,buffer,midi);audio=false;
 check(allocations==0&&deletions==0,"MIDI/SysEx callback has no counted C++ allocation or deletion");
 check(p.envRangeParam->load()==100.f,"MIDI controls DSP without servicing UI messages");
 check(p.apvts.getRawParameterValue("envRange")->load()!=100.f,"Host/UI notification is deferred");
 juce::MemoryBlock state;p.getStateInformation(state);FunkyMooseAudioProcessor restored;restored.setStateInformation(state.getData(),(int)state.getSize());
 check(restored.apvts.getRawParameterValue("envRange")->load()==100.f,"State snapshot includes unflushed MIDI value");
 set(p,"envRange",0);check(p.envRangeParam->load()==0,"Host can restore the pre-MIDI value before UI notification");
 midi.clear();midi.addEvent(juce::MidiMessage::controllerEvent(1,1,127),0);buffer.clear();render(p,buffer,midi);
 check(p.apvts.getParameter("envRange")->getValue()==1.f,"Host-visible parameter agrees with unflushed MIDI");
 p.serviceControlUpdates();check(p.apvts.getRawParameterValue("envRange")->load()==100.f,"Control timer publishes latest MIDI value");
 set(p,"envRange",.25f);check(p.envRangeParam->load()==.25f,"Genuine host automation supersedes MIDI override");
 midi.clear();midi.addEvent(juce::MidiMessage::noteOn(1,51,(juce::uint8)100),0);midi.addEvent(juce::MidiMessage::noteOn(1,51,(juce::uint8)100),32);buffer.clear();render(p,buffer,midi);
 check(p.bypassParam->load()==0,"Two unflushed MIDI pad toggles cancel each other");
 // A gain event midway through a buffer must leave its prefix unchanged.
 FunkyMooseAudioProcessor reference,target;
 for(auto* q:{&reference,&target}){q->setRateAndBufferSizeDetails(48000,64);set(*q,"masterMix",0);set(*q,"masterOut",0);q->prepareToPlay(48000,64);}
 int gainIndex=-1;for(size_t i=0;i<target.parameterIDs.size();++i)if(target.parameterIDs[i]=="masterOut")gainIndex=(int)i;
 target.ccToParamIndex[12].store(gainIndex);
 juce::AudioBuffer<float> a(2,64),b(2,64);juce::MidiBuffer none,event;event.addEvent(juce::MidiMessage::controllerEvent(1,12,0),32);
 bool prefix=true,suffix=false;
 for(int block=0;block<40;++block){for(int ch=0;ch<2;++ch)for(int i=0;i<64;++i)a.setSample(ch,i,.1f);b.makeCopyOf(a);render(reference,a,none);render(target,b,block==20?event:none);if(block==20){for(int i=0;i<32;++i)prefix&=a.getSample(0,i)==b.getSample(0,i);for(int i=33;i<64;++i)suffix|=a.getSample(0,i)!=b.getSample(0,i);}}
 check(prefix&&suffix,"MIDI sample offset changes only the event suffix");
 IRLoader loader;CabSim cab;cab.setIRSource(loader);juce::dsp::ProcessSpec spec{48000,64,2};loader.configure(spec);cab.prepare(spec);
 auto directory=argc>1?juce::File(argv[1]):juce::File::getCurrentWorkingDirectory().getChildFile("control-fixtures");
 check(directory.createDirectory().wasOk(),"IR fixture directory is writable");
 auto file=directory.getNonexistentChildFile("fm-ir-check",".wav");check(file.replaceWithText("invalid WAV"),"Invalid WAV fixture really exists");
 auto wait=[&](IRLoader::Status status){for(int i=0;i<1000&&loader.getStatus()!=status;++i)std::this_thread::sleep_for(std::chrono::milliseconds(2));return loader.getStatus()==status;};
 loader.request(file.getFullPathName());check(wait(IRLoader::Status::error),"Invalid existing WAV is rejected with a load error");file.deleteFile();
 {juce::WavAudioFormat format;std::unique_ptr<juce::OutputStream> stream=file.createOutputStream();
  auto writer=format.createWriterFor(stream,juce::AudioFormatWriterOptions{}.withSampleRate(48000).withNumChannels(1).withBitsPerSample(24));
  juce::AudioBuffer<float> impulse(1,128);impulse.clear();impulse.setSample(0,0,-1);impulse.setSample(0,40,.25f);
  check(writer&&writer->writeFromAudioSampleBuffer(impulse,0,128),"IR engineering fixture written");}
 loader.request(file.getFullPathName());check(wait(IRLoader::Status::ready),"Valid IR is prepared on worker");cab.setCabType(3);
 auto block=juce::dsp::AudioBlock<float>(buffer);juce::dsp::ProcessContextReplacing<float> ctx(block);
 bool finite=true,initialIR=false;allocations=deletions=0;
 for(int i=0;i<100;++i){buffer.clear();buffer.setSample(0,0,.1f);audio=true;renderCab(cab,ctx);audio=false;if(i==0)initialIR=buffer.getSample(0,0)<0;for(int ch=0;ch<2;++ch)for(int s=0;s<64;++s)finite&=std::isfinite(buffer.getSample(ch,s));}
 check(initialIR,"Prepared restored IR is fully active from the first rendered sample");
 check(finite&&allocations==0&&deletions==0,"Prepared IR adoption/crossfade performs no counted allocation or deletion");
 auto validPath=loader.getPath();auto missing=file.getSiblingFile("fm-missing-ir.wav");loader.request(missing.getFullPathName());check(wait(IRLoader::Status::error)&&loader.getPath()==validPath,"Failed replacement retains last valid IR path");
 loader.request({});check(wait(IRLoader::Status::empty),"IR clear is queued without accessing active DSP");file.deleteFile();
 std::cout<<"Failures="<<failed<<'\n';return failed?1:0;
}
