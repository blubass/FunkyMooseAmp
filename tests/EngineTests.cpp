#include "../Source/PluginProcessor.h"
#include <iostream>
#include <cstdlib>
#include <new>

namespace { thread_local bool trackHeap = false; thread_local size_t heapRequests = 0; }
void* operator new(std::size_t n) {
  if (trackHeap) ++heapRequests;
  if (auto* p = std::malloc(n == 0 ? 1 : n)) return p;
  throw std::bad_alloc();
}
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

namespace {
int failures = 0;
void expect(bool pass, const char* message, double value = 0.0) {
  std::cout << (pass ? "PASS " : "FAIL ") << message << ": " << value << '\n';
  failures += !pass;
}
void parameter(FunkyMooseAudioProcessor& p, const char* id, float value) {
  auto* parameter = p.apvts.getParameter(id);
  if (!parameter) { ++failures; return; }
  parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}
void clean(FunkyMooseAudioProcessor& p) {
  p.requestLiveMode(false); // Preserve this suite's original Studio reference.
  for (const char* id : {"ampOn", "tubeOn", "compOn", "octOn", "envOn", "chorusOn", "phaserOn",
                          "autoGate", "monoMakerOn", "lowCutOn", "bypass", "autoGain"})
    parameter(p, id, 0.0f);
  for (const char* id : {"masterOut", "masterMix", "compInput", "cabType", "outThickness"})
    parameter(p, id, 0.0f);
  parameter(p, "masterOn", 1.0f);
  parameter(p, "forceMonoInput", 0.0f);
}
float signal(int sample, int ch) {
  return sample < 0 ? 0.0f : 0.12f * std::sin((float)sample * (0.017f + ch * 0.003f));
}

void dryPath(double rate, int inputs, int outputs, int mode, bool live = false) {
  FunkyMooseAudioProcessor p;
  auto layout = p.getBusesLayout();
  layout.inputBuses.set(0, inputs == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo());
  layout.outputBuses.set(0, outputs == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo());
  expect(p.setBusesLayout(layout), "Supported bus layout");
  clean(p);
  p.requestLiveMode(live);
  parameter(p, "masterOut", -6.0f);
  if (mode == 1) parameter(p, "bypass", 1.0f);
  if (mode == 3) parameter(p, "masterOn", 0.0f);
  p.setRateAndBufferSizeDetails(rate, 256);
  p.prepareToPlay(rate, 256);
  const int latency = p.getLatencySamples();
  std::cout << "Rate=" << rate << " input/output=" << inputs << '/' << outputs
            << " mode=" << mode << " latency=" << latency << '\n';
  expect(latency == (live ? 18 : 1036), "Mode reports the measured algorithmic delay", latency);
  const int channels = std::max(inputs, outputs);
  const float gain = mode == 0 ? juce::Decibels::decibelsToGain(-6.0f) : 1.0f;
  juce::AudioBuffer<float> buffer(channels, 2048);
  juce::MidiBuffer midi;
  float error = 0.0f;
  heapRequests = 0;
  int offset = 0, index = 0;
  bool stableLatency = true;
  const int sizes[] = {0, 1, 7, 32, 64, 127, 512, 2048};
  while (offset < 14000) {
    const int n = sizes[index++ % 7];
    // Alternate effects while fully dry: no latency jump or stale DI is allowed.
    if (mode == 0 && offset > 5000) {
      parameter(p, "octOn", (float)(index % 2));
      parameter(p, "ampOn", (float)(index % 2));
      parameter(p, "tubeOn", (float)(index % 2));
    }
    buffer.setSize(channels, n, false, false, true);
    for (int ch = 0; ch < channels; ++ch)
      for (int i = 0; i < n; ++i)
        buffer.setSample(ch, i, ch < inputs ? signal(offset + i, ch) : 0.0f);
    trackHeap = true;
    if (mode == 2) p.processBlockBypassed(buffer, midi);
    else p.processBlock(buffer, midi);
    trackHeap = false;
    stableLatency = stableLatency && p.getLatencySamples() == latency;
    for (int ch = 0; ch < outputs; ++ch)
      for (int i = 0; i < n; ++i) {
        const int sourceChannel = inputs == 1 ? 0 : ch;
        const float expected = gain * signal(offset + i - latency, sourceChannel);
        const float actual = buffer.getSample(ch, i);
        if (!std::isfinite(actual)) { ++failures; continue; }
        error = std::max(error, std::abs(actual - expected));
      }
    offset += n;
  }
  expect(heapRequests == 0, "No counted C++ allocation in exercised processor calls", (double)heapRequests);
  expect(stableLatency, "Latency stable after switches");
  expect(error < 2e-6f, "Delayed DI / bypass and master gain match reference", error);

  // Re-prepare must clear delay histories. Check the actual impulse peak.
  parameter(p, "masterOut", 0.0f);
  parameter(p, "bypass", 0.0f);
  parameter(p, "masterOn", 1.0f);
  parameter(p, "octOn", 0.0f);
  parameter(p, "ampOn", 0.0f);
  parameter(p, "masterMix", 100.0f);
  p.prepareToPlay(rate, 256);
  int peakIndex = -1;
  float peak = 0.0f;
  for (offset = 0; offset < 4096; offset += 256) {
    buffer.setSize(channels, 256, false, false, true);
    buffer.clear();
    if (offset == 0) buffer.setSample(0, 0, 0.1f);
    p.processBlock(buffer, midi);
    for (int i = 0; i < 256; ++i)
      if (std::abs(buffer.getSample(0, i)) > peak) {
        peak = std::abs(buffer.getSample(0, i));
        peakIndex = offset + i;
      }
  }
  expect(peakIndex == latency, "Wet path impulse equals host latency after reprepare", peakIndex);
}

std::vector<float> renderMix(float mix) {
  FunkyMooseAudioProcessor p;
  clean(p);
  parameter(p, "masterMix", mix);
  p.setRateAndBufferSizeDetails(48000.0, 64);
  p.prepareToPlay(48000.0, 64);
  std::vector<float> output(8192);
  juce::AudioBuffer<float> buffer(2, 64);
  juce::MidiBuffer midi;
  for (int offset = 0; offset < (int)output.size(); offset += 64) {
    for (int ch = 0; ch < 2; ++ch)
      for (int i = 0; i < 64; ++i) buffer.setSample(ch, i, signal(offset + i, ch));
    p.processBlock(buffer, midi);
    for (int i = 0; i < 64; ++i) output[(size_t)(offset + i)] = buffer.getSample(0, i);
  }
  return output;
}
void correlatedBlend() {
  const auto dry = renderMix(0.0f);
  const auto wet = renderMix(100.0f);
  for (float amount : {0.25f, 0.5f, 0.75f}) {
    const auto blend = renderMix(amount * 100.0f);
    float error = 0.0f;
    for (size_t i = 0; i < blend.size(); ++i)
      error = std::max(error, std::abs(blend[i] - (dry[i] + amount * (wet[i] - dry[i]))));
    expect(error < 2e-6f, "Correlated DI blend equals linear combination of aligned endpoints", error);
  }
}

void blendTransitionAndPeakGuard() {
  FunkyMooseAudioProcessor p;
  clean(p);
  parameter(p, "masterMix", 100.0f);
  p.setRateAndBufferSizeDetails(48000.0, 64);
  p.prepareToPlay(48000.0, 64);
  juce::AudioBuffer<float> buffer(2, 64);
  juce::MidiBuffer midi;
  float maxStep = 0.0f, error = 0.0f, previous = 0.0f;
  for (int offset = 0; offset < 6400; offset += 64) {
    if (offset >= 4096) parameter(p, "masterMix", 0.0f);
    for (int ch = 0; ch < 2; ++ch)
      for (int i = 0; i < 64; ++i) buffer.setSample(ch, i, 0.1f);
    p.processBlock(buffer, midi);
    for (int i = 0; i < 64; ++i) {
      const float value = buffer.getSample(0, i);
      if (offset > 3000) maxStep = std::max(maxStep, std::abs(value - previous));
      if (offset + i >= 4096 + 960) error = std::max(error, std::abs(value - 0.1f));
      previous = value;
    }
  }
  expect(error < 1e-6f && maxStep < 0.00005f, "100% wet to DI uses current history and a 20ms fade", std::max(error, maxStep));
  parameter(p, "masterOut", 12.0f);
  p.prepareToPlay(48000.0, 64);
  bool finiteAndBounded = true;
  float peak = 0.0f;
  for (int offset = 0; offset < 4096; offset += 64) {
    for (int ch = 0; ch < 2; ++ch)
      for (int i = 0; i < 64; ++i) buffer.setSample(ch, i, 0.8f);
    p.processBlock(buffer, midi);
    for (int i = 0; i < 64; ++i) {
      const float value = buffer.getSample(0, i);
      finiteAndBounded &= std::isfinite(value) && std::abs(value) <= 0.99f;
      peak = std::max(peak, std::abs(value));
    }
  }
  expect(finiteAndBounded && peak > 0.98f, "Final peak protection includes boosted DI", peak);
}

void bypassTransition() {
  FunkyMooseAudioProcessor p;
  clean(p);
  parameter(p, "masterOut", -12.0f);
  p.setRateAndBufferSizeDetails(48000.0, 64);
  p.prepareToPlay(48000.0, 64);
  juce::AudioBuffer<float> buffer(2, 64);
  juce::MidiBuffer midi;
  float maxStep = 0.0f, previous = 0.0f;
  for (int offset = 0; offset < 12000; offset += 64) {
    parameter(p, "bypass", offset >= 4096 && offset < 8192 ? 1.0f : 0.0f);
    for (int ch = 0; ch < 2; ++ch)
      for (int i = 0; i < 64; ++i) buffer.setSample(ch, i, 0.1f);
    p.processBlock(buffer, midi);
    for (int i = 0; i < 64; ++i) {
      const float value = buffer.getSample(0, i);
      if (offset > 3000) maxStep = std::max(maxStep, std::abs(value - previous));
      previous = value;
    }
  }
  expect(maxStep < 0.0002f, "Global bypass crossfade has no abrupt gain jump", maxStep);
}

void phaseEndpointsAndAutomation(bool live, int blockSize) {
  for (float endpoint : {0.0f, 100.0f}) {
    FunkyMooseAudioProcessor aligned, original;
    for (auto* p : {&aligned, &original}) {
      clean(*p); p->requestLiveMode(live);
      for (auto id : {"ampOn", "lowCutOn", "tubeOn", "compOn", "punch"}) parameter(*p, id, 1);
      parameter(*p, "cabType", 1); parameter(*p, "masterMix", endpoint);
      p->setRateAndBufferSizeDetails(48000, blockSize); p->prepareToPlay(48000, blockSize);
    }
    parameter(original, "diPhaseAlign", 0);
    juce::AudioBuffer<float> a(2, blockSize), b(2, blockSize);
    juce::MidiBuffer midi;
    float error = 0;
    heapRequests = 0;
    for (int offset = 0; offset < 24000; offset += blockSize) {
      for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < blockSize; ++i) {
        const auto x = signal(offset + i, ch);
        a.setSample(ch, i, x); b.setSample(ch, i, x);
      }
      trackHeap = true;
      aligned.processBlock(a, midi); original.processBlock(b, midi);
      trackHeap = false;
      for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < blockSize; ++i)
        error = std::max(error, std::abs(a.getSample(ch, i) - b.getSample(ch, i)));
    }
    expect(error == 0, endpoint == 0 ? "0% Amp is sample-exact raw DI with phase on/off, including active tone filters"
                                     : "100% Amp is sample-exact wet with phase on/off", error);
    expect(heapRequests == 0, "Phase endpoint processor calls make no counted C++ allocation", (double)heapRequests);
  }
  FunkyMooseAudioProcessor p;
  clean(p); p.requestLiveMode(live);
  parameter(p, "ampOn", 1); parameter(p, "cabType", 1); parameter(p, "masterMix", 0);
  p.setRateAndBufferSizeDetails(48000, blockSize); p.prepareToPlay(48000, blockSize);
  juce::AudioBuffer<float> buffer(2, blockSize);
  juce::MidiBuffer midi;
  float previous = 0, maxStep = 0;
  bool finite = true;
  heapRequests = 0;
  for (int offset = 0; offset < 96000; offset += blockSize) {
    if (offset >= 12000 && offset < 36000) parameter(p, "masterMix", 50);
    else if (offset >= 36000 && offset < 60000) parameter(p, "masterMix", 100);
    else if (offset >= 60000) parameter(p, "masterMix", 0);
    parameter(p, "diPhaseAlign", offset >= 24000 && offset < 30000 ? 0 : 1);
    for (int i = 0; i < blockSize; ++i) {
      const auto t = juce::MathConstants<double>::twoPi * (offset + i) / 48000;
      const float x = (float)(0.005 + 0.06 * std::sin(55 * t) + 0.03 * std::sin(110 * t)
                                + 0.02 * std::sin(220 * t) + 0.005 * std::sin(1000 * t));
      for (int ch = 0; ch < 2; ++ch) buffer.setSample(ch, i, x);
    }
    trackHeap = true; p.processBlock(buffer, midi); trackHeap = false;
    for (int i = 0; i < blockSize; ++i) {
      const auto x = buffer.getSample(0, i);
      finite &= std::isfinite(x);
      if (offset > 6000) maxStep = std::max(maxStep, std::abs(x - previous));
      previous = x;
    }
  }
  expect(finite && maxStep < 0.004f, "Active phase/mix automation on bass multitone plus DC has no abrupt sample jump", maxStep);
  expect(heapRequests == 0, "Active phase/mix automation makes no counted C++ allocation", (double)heapRequests);
}
}

int main() {
  juce::ScopedJuceInitialiser_GUI juce;
  for (bool live : {false, true}) {
    for (double rate : {44100.0, 48000.0, 96000.0, 192000.0})
      for (int mode = 0; mode < 4; ++mode)
        dryPath(rate, mode % 2 == 0 ? 1 : 2, 2, mode, live);
    dryPath(48000.0, 1, 1, 0, live);
    dryPath(48000.0, 2, 1, 0, live);
  }
  correlatedBlend();
  blendTransitionAndPeakGuard();
  bypassTransition();
  for (bool live : {true, false}) for (int size : {32, 64}) phaseEndpointsAndAutomation(live, size);
  std::cout << "Processor failures=" << failures << '\n';
  return failures == 0 ? 0 : 1;
}
