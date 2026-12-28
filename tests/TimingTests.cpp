#include "../Source/dsp/OctEnvModule.h"
#include "../Source/dsp/ModFxModule.h"
#include "../Source/dsp/SagModule.h"
#include "../Source/dsp/CompressorModule.h"
#include <iostream>
#include <vector>

namespace {
int failures = 0;
void check(bool pass, const char* name, double value = 0.0) {
  std::cout << (pass ? "PASS " : "FAIL ") << name << ": " << value << '\n';
  failures += !pass;
}
std::vector<float> sagRender(int blockSize, float polarity) {
  SagModule sag;
  sag.prepare({48000.0, 512, 2});
  sag.setSagAmount(0.4f);
  std::vector<float> output(4800);
  juce::AudioBuffer<float> buffer(2, blockSize);
  for (int offset = 0; offset < (int)output.size(); offset += blockSize) {
    const int n = std::min(blockSize, (int)output.size() - offset);
    for (int ch = 0; ch < 2; ++ch)
      for (int i = 0; i < n; ++i)
        buffer.setSample(ch, i, polarity * 0.5f);
    auto block = juce::dsp::AudioBlock<float>(buffer).getSubBlock(0, (size_t)n);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    sag.process(ctx);
    for (int i = 0; i < n; ++i)
      output[(size_t)(offset + i)] = buffer.getSample(0, i) * polarity;
  }
  return output;
}
float difference(const std::vector<float>& a, const std::vector<float>& b) {
  float error = 0.0f;
  for (size_t i = 0; i < a.size(); ++i)
    error = std::max(error, std::abs(a[i] - b[i]));
  return error;
}
}

int main() {
  const auto sag64 = sagRender(64, 1.0f);
  const auto sag512 = sagRender(512, 1.0f);
  const auto sagNegative = sagRender(64, -1.0f);
  check(difference(sag64, sag512) < 1e-6f, "Sag independent of block size", difference(sag64, sag512));
  check(difference(sag64, sagNegative) < 1e-6f, "Sag independent of polarity", difference(sag64, sagNegative));

  OctEnvModule oct;
  oct.prepare({48000.0, 512, 1});
  juce::AudioBuffer<float> buffer(1, 512);
  int peakIndex = -1;
  float peak = 0.0f;
  for (int offset = 0; offset < 2048; offset += 512) {
    buffer.clear();
    if (offset == 0) buffer.setSample(0, 0, 0.5f);
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    oct.process(ctx);
    for (int i = 0; i < 512; ++i)
      if (std::abs(buffer.getSample(0, i)) > peak) {
        peak = std::abs(buffer.getSample(0, i));
        peakIndex = offset + i;
      }
  }
  check(peakIndex == oct.getLatencyInSamples(), "Octaver off retains declared delay", peakIndex);

  // Measure the existing phase-vocoder's actual unity-pitch group delay.
  PitchShifter pitch;
  pitch.prepare(48000.0);
  std::vector<float> input(4096, 0.0f), output(4096, 0.0f);
  input[400] = 0.25f;
  pitch.process(1.0f, (int)input.size(), input.data(), output.data());
  const int pitchPeak = (int)std::distance(output.begin(), std::max_element(output.begin(), output.end()));
  std::cout << "Unity pitch impulse: measured delay=" << pitchPeak - 400
            << " declared=" << pitch.getLatency() << '\n';
  check(pitchPeak - 400 == pitch.getLatency(), "Pitch delay matches impulse", pitchPeak - 400);
  pitch.reset();
  input.resize(48000);
  output.resize(48000);
  for (size_t i = 0; i < input.size(); ++i)
    input[i] = 0.1f * std::sin((float)i * 0.02f);
  pitch.process(1.0f, (int)input.size(), input.data(), output.data());
  float unityError = 0.0f;
  for (size_t i = 2048; i < output.size(); ++i)
    unityError = std::max(unityError, std::abs(output[i] - input[i - (size_t)pitch.getLatency()]));
  check(unityError < 2e-5f, "Unity pitch preserves gain and phase over one second", unityError);

  for (bool parallel : {false, true}) {
    ModFxModule mod;
    mod.prepare({48000.0, 512, 1});
    mod.setParallel(parallel);
    mod.setChorusMix(1.0f);
    mod.setPhaserMix(1.0f);
    mod.setChorusOn(true);
    mod.setPhaserOn(true);
    juce::AudioBuffer<float> fx(1, 512);
    float error = 0.0f;
    int offStart = -1;
    for (int offset = 0; offset < 9600; offset += 512) {
      if (offset >= 4800 && offStart < 0) { mod.setChorusOn(false); mod.setPhaserOn(false); offStart = offset; }
      for (int i = 0; i < 512; ++i)
        fx.setSample(0, i, 0.2f * std::sin((float)(offset + i) * 0.05f));
      juce::dsp::AudioBlock<float> block(fx);
      juce::dsp::ProcessContextReplacing<float> ctx(block);
      mod.process(ctx);
      if (offStart >= 0)
        for (int i = 0; i < 512; ++i)
          if (offset + i >= offStart + 960) error = std::max(error, std::abs(fx.getSample(0, i) - 0.2f * std::sin((float)(offset + i) * 0.05f)));
    }
    check(error < 1e-6f, parallel ? "Parallel ModFX fades to dry within 20ms" : "Serial ModFX fades to dry within 20ms", error);
  }
  CompressorModule comp;
  comp.prepare({48000.0, 64, 1});
  comp.setPunch(true);
  comp.setAutoMakeup(true);
  comp.setThresholdDb(-36.0f);
  juce::AudioBuffer<float> compression(1, 64);
  float compStep = 0.0f, compError = 0.0f, previous = 0.0f;
  for (int offset = 0; offset < 9600; offset += 64) {
    if (offset >= 4096) comp.setCompOn(false);
    for (int i = 0; i < 64; ++i) compression.setSample(0, i, 0.2f);
    juce::dsp::AudioBlock<float> block(compression);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    comp.process(ctx);
    for (int i = 0; i < 64; ++i) {
      const float value = compression.getSample(0, i);
      if (offset >= 4096) compStep = std::max(compStep, std::abs(value - previous));
      if (offset + i >= 4096 + 2400) compError = std::max(compError, std::abs(value - 0.2f));
      previous = value;
    }
  }
  check(compError < 1e-6f && compStep < 0.001f,
        "Compressor bypass fades Punch and makeup as well as gain reduction", std::max(compStep, compError));

  return failures == 0 ? 0 : 1;
}
