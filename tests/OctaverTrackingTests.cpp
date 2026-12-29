#include "../Source/dsp/OctEnvModule.h"
#include <complex>
#include <iostream>
#include <vector>

namespace {
constexpr double pi = juce::MathConstants<double>::pi;
double magnitude(const std::vector<float>& x, double hz, double rate, double from, double length) {
  std::complex<double> sum{};
  const int begin = (int)(rate * from), n = (int)(rate * length);
  for (int i=0;i<n;++i) {
    const double w=0.5-0.5*std::cos(2*pi*i/(n-1));
    sum += (double)x[(size_t)(begin+i)]*w*std::polar(1.0,-2*pi*hz*i/rate);
  }
  return 4*std::abs(sum)/n;
}
}
// Confidence timing is a control-path measurement, not instrument latency.
int transitions(double rate) {
  LivePitchTracker tracker; tracker.prepare(rate);
  int failures = 0;
  for (double hz : {41.203445, 98.0, 30.867706, 164.813778}) {
    int lastBad = -1, firstGood = -1;
    for (int i = 0; i < (int)(rate * 0.30); ++i) {
      const double phase = 2*pi*hz*i/rate;
      const float x = (float)(0.025*(std::sin(phase)+3*std::sin(2*phase+0.4)));
      tracker.processSample(x);
      const bool correct = tracker.hasPitch() && std::abs(tracker.getPitch()/hz-1) < 0.015;
      if (!correct) lastBad = i;
      else if (firstGood < 0) firstGood = i;
    }
    const double settledMs = 1000*(lastBad+1)/rate;
    const bool ok = firstGood >= 0 && settledMs < 150;
    std::cout << (ok?"PASS ":"FAIL ") << "pitch transition rate=" << rate << " f=" << hz
              << " stable-after-ms=" << settledMs << '\n';
    failures += !ok;
  }
  for (int i = 0; i < (int)(rate*0.3); ++i) tracker.processSample(0);
  const bool silent = !tracker.hasPitch();
  std::cout << (silent?"PASS ":"FAIL ") << "silence releases pitch confidence rate=" << rate << '\n';
  failures += !silent;
  return failures;
}

int integratedHarmonics(double rate) {
  int failures = 0;
  for (double hz : {30.867706,41.203445,55.0,98.0,164.813778}) {
    OctEnvModule oct;
    oct.setLiveMode(true);oct.prepare({rate,127,1});
    oct.setOctaveOn(true);oct.setOctave1(1);oct.setOctave2(0);oct.setOctaveMix(1);
    juce::AudioBuffer<float> buffer(1,127);
    std::vector<float> output((size_t)(rate*2));
    unsigned noise = 1234567;
    for (int offset=0;offset<(int)output.size();offset+=127) {
      const int count=std::min(127,(int)output.size()-offset);
      for (int i=0;i<count;++i) {
        const double phase=2*pi*hz*(offset+i)/rate;
        noise=noise*1664525u+1013904223u;
        const double random=(double)noise/4294967295.0*2-1;
        // Quiet input, dominant second harmonic, extra third and fixed noise.
        buffer.setSample(0,i,(float)(0.0025*(std::sin(phase)+3*std::sin(2*phase+0.4)
                                      +0.3*std::sin(3*phase))+0.00003*random));
      }
      auto block=juce::dsp::AudioBlock<float>(buffer).getSubBlock(0,(size_t)count);
      juce::dsp::ProcessContextReplacing<float> ctx(block);oct.process(ctx);
      for (int i=0;i<count;++i) output[(size_t)(offset+i)]=buffer.getSample(0,i);
    }
    const double wanted=magnitude(output,hz/2,rate,1,1);
    const double wrong=magnitude(output,hz,rate,1,1);
    const bool ok=wanted>0.001 && wanted>wrong*3;
    std::cout<<(ok?"PASS ":"FAIL ")<<"integrated quiet/noisy harmonics rate="<<rate
             <<" f="<<hz<<" sub="<<wanted<<" octave-error="<<wrong<<'\n';
    failures+=!ok;
  }
  return failures;
}

int main() {
  juce::ScopedNoDenormals denormals;
  int failed=0;
  for (double rate : {44100.0,48000.0,96000.0,192000.0})
    for (double hz : {30.867706,41.203445,55.0,98.0,164.813778})
      for (double harmonic : {0.0,1.0,3.0}) {
        LiveOctaver oct;oct.prepare(rate);
        std::vector<float> sub((size_t)(rate*2));
        for (size_t i=0;i<sub.size();++i) {
          const double phase=2*pi*hz*i/rate;
          const float x=(float)(0.12/(1+harmonic)*(std::sin(phase)+harmonic*std::sin(2*phase+0.4)));
          float up;oct.processSample(x,sub[i],up);
        }
        const double wanted=magnitude(sub,hz/2,rate,1.0,1.0);
        const double wrong=magnitude(sub,hz,rate,1.0,1.0);
        const bool ok=wanted>0.005 && wanted>wrong*3;
        std::cout<<(ok?"PASS ":"FAIL ")<<"rate="<<rate<<" f="<<hz<<" second="<<harmonic<<" sub="<<wanted<<" octave-error="<<wrong<<'\n';
        failed+=!ok;
      }
  for (double rate : {44100.0,48000.0,96000.0,192000.0}) { failed += transitions(rate); failed += integratedHarmonics(rate); }
  std::cout<<"Tracking failures="<<failed<<'\n';return failed?1:0;
}
