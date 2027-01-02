#include "../Source/PluginProcessor.h"
#include <iostream>

namespace {
void set(FunkyMooseAudioProcessor& p, const char* id, float value) {
  auto* parameter = p.apvts.getParameter(id);
  parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}
double render(bool amp, int cab, float mix, double frequency, double* phase = nullptr) {
  FunkyMooseAudioProcessor p;
  for (auto id : {"tubeOn", "compOn", "octOn", "envOn", "chorusOn", "phaserOn",
                  "autoGate", "monoMakerOn", "lowCutOn", "autoGain"}) set(p, id, 0);
  set(p, "ampOn", amp ? 1 : 0);
  set(p, "cabType", (float)cab);
  set(p, "irMix", 100);
  set(p, "masterMix", mix);
  set(p, "masterOut", 0);
  set(p, "outThickness", 0);
  p.requestLiveMode(true);
  p.setRateAndBufferSizeDetails(44100, 64);
  p.prepareToPlay(44100, 64);
  juce::AudioBuffer<float> buffer(2, 64);
  juce::MidiBuffer midi;
  double sum = 0;
  double sine = 0, cosine = 0;
  int count = 0;
  for (int offset = 0; offset < 44100 * 3; offset += 64) {
    for (int ch = 0; ch < 2; ++ch)
      for (int i = 0; i < 64; ++i)
        buffer.setSample(ch, i, 0.12589254f * (float)std::sin(
          2 * juce::MathConstants<double>::pi * frequency * (offset + i) / 44100));
    p.processBlock(buffer, midi);
    if (offset >= 44100 * 2)
      for (int i = 0; i < 64; ++i) {
        const double x = buffer.getSample(0, i);
        sum += x * x;
        const auto angle = 2 * juce::MathConstants<double>::pi * frequency * (offset + i) / 44100;
        sine += x * std::sin(angle);
        cosine += x * std::cos(angle);
        ++count;
      }
  }
  if (phase != nullptr) *phase = std::atan2(cosine, sine);
  return std::sqrt(sum / count);
}
}
int main() {
  juce::ScopedJuceInitialiser_GUI gui;
  // Ablation report: isolate cabinet filtering from the amp. This deliberately
  // reports measurements rather than concealing a known defect with a pass limit.
  for (bool amp : {false, true})
    for (int cab : {0, 1, 2})
      for (double hz : {30.8677, 41.2034, 50.0, 55.0, 110.0}) {
        double dryPhase = 0, wetPhase = 0;
        const auto dry = render(amp, cab, 0, hz, &dryPhase);
        const auto wet = render(amp, cab, 100, hz, &wetPhase);
        const auto half = render(amp, cab, 50, hz);
        if (!std::isfinite(dry + wet + half) || dry <= 0 || wet <= 0 || half <= 0) return 1;
        const auto phase = std::remainder(wetPhase - dryPhase, 2 * juce::MathConstants<double>::pi);
        std::cout << "amp=" << amp << " cab=" << cab << " Hz=" << hz
                  << " dry=" << juce::Decibels::gainToDecibels(dry)
                  << " wet=" << juce::Decibels::gainToDecibels(wet)
                  << " half=" << juce::Decibels::gainToDecibels(half)
                  << " half_vs_quiet_endpoint="
                  << juce::Decibels::gainToDecibels(half / std::min(dry, wet))
                  << " phase_deg=" << phase * 180 / juce::MathConstants<double>::pi
                  << " uncorrected_equal_level_prediction_db="
                  << juce::Decibels::gainToDecibels(std::abs(std::cos(phase / 2))) << '\n';
      }
  return 0;
}
