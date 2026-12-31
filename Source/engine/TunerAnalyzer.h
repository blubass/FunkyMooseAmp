#pragma once
#include "../dsp/AudioFifo.h"
#include "../dsp/YinPitch.h"
#include <array>

// The message thread only reads the atomic result. FIFO consumption, anti-alias
// filtering, decimation and bounded YIN analysis belong to this worker.
class TunerAnalyzer final : private juce::Thread {
public:
 TunerAnalyzer(AudioFifo& source,std::atomic<bool>& active):Thread("Funky Moose tuner"),fifo(source),enabled(active){}
 ~TunerAnalyzer() override {stop();}
 void stop(){signalThreadShouldExit();notify();stopThread(-1);}
 void prepare(double rate){
  stop();decimation=juce::jmax(1,(int)std::lround(rate/3000));
  yin.prepare(rate/decimation,frameSize);
  for(auto* f:{&low1,&low2}){f->prepare({rate,1,1});f->setCutoffFrequency(350);f->reset();}
  write=filled=hop=counter=0;frequency.store(0);history.fill(0);startThread();
 }
 float getFrequency()const noexcept{return frequency.load(std::memory_order_relaxed);}
private:
 void run() override {
  bool wasOn=false;
  while(!threadShouldExit()){
   const int count=fifo.pull(input.data(),(int)input.size());
   if(!enabled.load(std::memory_order_relaxed)){
    frequency.store(0);write=filled=hop=counter=0;wasOn=false;
   }else{
    if(!wasOn){low1.reset();low2.reset();wasOn=true;}
    for(int i=0;i<count;++i){
     float x=std::isfinite(input[(size_t)i])?input[(size_t)i]:0;
     x=low2.processSample(0,low1.processSample(0,x));
     if(++counter<decimation)continue;counter=0;
     history[(size_t)write]=x;write=(write+1)%frameSize;filled=juce::jmin(frameSize,filled+1);
     if(++hop<128||filled<frameSize)continue;hop=0;
     double energy=0;for(int n=0;n<frameSize;++n){frame[(size_t)n]=history[(size_t)((write+n)%frameSize)];energy+=(double)frame[(size_t)n]*frame[(size_t)n];}
     if(energy/frameSize<3.16227766e-7){frequency.store(0);continue;}
     const auto pitch=yin.process(frame.data(),frameSize);frequency.store(pitch.valid?pitch.frequencyHz:0);
    }
   }
   if(count==0)wait(enabled.load()?5:50);
  }
 }
 static constexpr int frameSize=512;
 AudioFifo& fifo;std::atomic<bool>& enabled;YinPitch yin;
 std::array<float,1024> input{};std::array<float,frameSize> history{},frame{};
 juce::dsp::StateVariableTPTFilter<float> low1,low2;
 int write=0,filled=0,hop=0,counter=0,decimation=16;
 std::atomic<float> frequency{0};
};
