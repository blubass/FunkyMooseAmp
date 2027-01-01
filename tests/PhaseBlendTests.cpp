#include "../Source/PluginProcessor.h"
#include <complex>
#include <iostream>

namespace {
int failures = 0;
void check(bool pass, const char* message, double value = 0) {
  std::cout << (pass ? "PASS " : "FAIL ") << message << ": " << value << '\n';
  failures += !pass;
}
void set(FunkyMooseAudioProcessor& p, const char* id, float value) {
  auto* parameter = p.apvts.getParameter(id);
  if (!parameter) { ++failures; return; }
  parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}
constexpr std::array<double, 12> frequencies{{31, 41, 50, 55, 82, 110, 220, 440, 880, 1760, 3520, 7040}};
struct Setup {
  double rate = 44100;
  bool live = true, amp = true, phase = true, tube = false, lowCut = false, capturePreset = false;
  int cab = 1, block = 64;
  float mix = 50, cabMix = 100;
};
struct Render {
  std::array<std::complex<double>, frequencies.size()> tones{};
  double rms = 0;
  int latency = 0;
};
Render render(const Setup& s) {
  FunkyMooseAudioProcessor p;
  for (auto id : {"tubeOn", "compOn", "octOn", "envOn", "chorusOn", "phaserOn",
                  "autoGate", "monoMakerOn", "lowCutOn", "autoGain", "ampAutoGain"}) set(p, id, 0);
  set(p, "ampOn", s.amp ? 1 : 0);
  set(p, "tubeOn", s.tube ? 1 : 0);
  set(p, "lowCutOn", s.lowCut ? 1 : 0);
  set(p, "cabType", (float)s.cab);
  set(p, "irMix", s.cabMix);
  set(p, "masterMix", s.mix);
  set(p, "masterOut", 0);
  set(p, "outThickness", 0);
  set(p, "diPhaseAlign", s.phase ? 1 : 0);
  if (s.capturePreset) {
    set(p, "compOn", 1); set(p, "punch", 1); set(p, "compRatio", 1);
    set(p, "compAutoMakeup", 1); set(p, "ampAutoGain", 1); set(p, "autoGain", 1);
    set(p, "outThickness", 20); set(p, "autoGate", 1);
  }
  p.requestLiveMode(s.live);
  p.setRateAndBufferSizeDetails(s.rate, s.block);
  p.prepareToPlay(s.rate, s.block);
  Render result;
  result.latency = p.getLatencySamples();
  juce::AudioBuffer<float> buffer(2, s.block);
  juce::MidiBuffer midi;
  const int begin = (int)s.rate * (s.capturePreset ? 5 : 1);
  const int end = begin + (int)s.rate;
  for (int offset = 0; offset < end; offset += s.block) {
    const int count = std::min(s.block, end - offset);
    buffer.setSize(2, count, false, false, true);
    for (int i = 0; i < count; ++i) {
      double x = 0;
      if (s.capturePreset) x = 0.12589254 * std::sin(juce::MathConstants<double>::twoPi * 50 * (offset + i) / s.rate);
      else for (auto hz : frequencies) x += 0.0005 * std::sin(juce::MathConstants<double>::twoPi * hz * (offset + i) / s.rate);
      for (int ch = 0; ch < 2; ++ch) buffer.setSample(ch, i, (float)x);
    }
    p.processBlock(buffer, midi);
    for (int i = 0; i < count; ++i) {
      const auto n = offset + i;
      if (n < begin) continue;
      const double x = buffer.getSample(0, i);
      if (!std::isfinite(x)) { ++failures; continue; }
      result.rms += x * x / s.rate;
      for (size_t f = 0; f < frequencies.size(); ++f) {
        if (s.capturePreset && f != 2) continue; // Only the 50 Hz bin is used here.
        const auto angle = juce::MathConstants<double>::twoPi * frequencies[f] * n / s.rate;
        result.tones[f] += x * std::complex<double>(std::cos(angle), -std::sin(angle)) * (2 / s.rate);
      }
    }
  }
  result.rms = std::sqrt(result.rms);
  return result;
}
double loss(double actual, double expected) { return 20 * std::log10(std::max(actual, 1.e-20) / std::max(expected, 1.e-20)); }

void bassGrid(bool legacy) {
  double worst = 0, upperDifference = 0;
  int points = 0;
  for (double rate : {44100., 48000., 96000.}) for (bool live : {true, false})
    for (bool amp : {false, true}) for (int cab : {0, 1, 2}) {
      Setup s; s.rate = rate; s.live = live; s.amp = amp; s.cab = cab; s.phase = !legacy;
      s.mix = 0; const auto dry = render(s);
      s.mix = 100; const auto wet = render(s);
      s.mix = 50; const auto half = render(s);
      check(half.latency == (live ? 18 : 1036), "Phase correction adds no buffering latency", half.latency);
      for (size_t i = 0; i < frequencies.size(); ++i) {
        const auto expected = 0.5 * (std::abs(dry.tones[i]) + std::abs(wet.tones[i]));
        const auto error = loss(std::abs(half.tones[i]), expected);
        if (frequencies[i] <= 110) {
          worst = std::min(worst, error); ++points;
          if (error < -1.5) std::cout << "BASS rate=" << rate << " live=" << live << " amp=" << amp << " cab=" << cab << " Hz=" << frequencies[i] << " loss=" << error << '\n';
        } else {
          const auto old = std::abs((dry.tones[i] + wet.tones[i]) * 0.5);
          upperDifference = std::min(upperDifference, loss(std::abs(half.tones[i]), old));
        }
      }
    }
  check(points == 216, "Bass grid covers 3 rates, both modes, amp on/off and all built-in cabinets", points);
  check(worst >= -1.5, "31–110 Hz blend stays within 1.5 dB of coherent endpoint magnitude", worst);
  check(upperDifference >= -1.0, "220–7040 Hz is not worsened by more than 1 dB versus the old sum", upperDifference);
}

void capturedPreset(bool legacy) {
  for (bool live : {true, false}) {
    Setup s; s.live = live; s.capturePreset = true;
    s.mix = 0; const auto dry = render(s);
    s.mix = 100; const auto wet = render(s);
    s.mix = 50; s.phase = false; const auto old = render(s);
    const auto reference = (dry.rms + wet.rms) * 0.5;
    check(loss(old.rms, reference) < -15, "Original 50 Hz Cubase-style preset cancellation is reproduced", loss(old.rms, reference));
    for (float mix : {5.f, 8.f, 10.f, 12.f, 15.f, 20.f, 25.f, 50.f, 75.f, 90.f, 95.f}) {
      s.mix = mix; s.phase = !legacy; const auto aligned = render(s);
      const auto ideal = dry.rms + (mix / 100) * (wet.rms - dry.rms);
      std::cout << "CAPTURE live=" << live << " mix=" << mix << " dry=" << juce::Decibels::gainToDecibels(dry.rms)
                << " wet=" << juce::Decibels::gainToDecibels(wet.rms)
                << " old_half=" << juce::Decibels::gainToDecibels(old.rms)
                << " aligned=" << juce::Decibels::gainToDecibels(aligned.rms) << '\n';
      check(loss(aligned.rms, ideal) >= -1.5, "Corrected 50 Hz preset blend loses at most 1.5 dB across the knob", loss(aligned.rms, ideal));
    }
  }
}

void filterVariants() {
  double worst = 0;
  for (int cab : {0, 1, 2}) for (bool tube : {false, true}) for (bool cut : {false, true}) {
    Setup s; s.cab = cab; s.tube = tube; s.lowCut = cut;
    s.mix = 0; const auto dry = render(s);
    s.mix = 100; const auto wet = render(s);
    s.mix = 50; const auto half = render(s);
    for (size_t i = 0; i < 6; ++i)
      worst = std::min(worst, loss(std::abs(half.tones[i]), 0.5 * (std::abs(dry.tones[i]) + std::abs(wet.tones[i]))));
  }
  check(worst >= -1.5, "Bass alignment also covers Tube / Low Cut combinations", worst);
  for (float mix : {0.f, 25.f, 50.f, 75.f}) {
    Setup s; s.cabMix = mix;
    s.mix = 0; const auto dry = render(s);
    s.mix = 100; const auto wet = render(s);
    s.mix = 50; const auto half = render(s);
    for (size_t i = 0; i < 6; ++i)
      worst = std::min(worst, loss(std::abs(half.tones[i]), 0.5 * (std::abs(dry.tones[i]) + std::abs(wet.tones[i]))));
  }
  check(worst >= -1.5, "Bass alignment follows partial built-in cabinet mix too", worst);
}

void stateCompatibility() {
  FunkyMooseAudioProcessor p, restored;
  check(p.apvts.getRawParameterValue("diPhaseAlign")->load() == 1, "New instances enable phase alignment");
  set(p, "diPhaseAlign", 0);
  juce::MemoryBlock block; p.getStateInformation(block);
  restored.setStateInformation(block.getData(), (int)block.getSize());
  check(restored.apvts.getRawParameterValue("diPhaseAlign")->load() == 0, "Explicit phase-off survives session restore");
  set(p, "diPhaseAlign", 1); p.getStateInformation(block);
  restored.setStateInformation(block.getData(), (int)block.getSize());
  check(restored.apvts.getRawParameterValue("diPhaseAlign")->load() == 1, "Explicit phase-on survives session restore");
  auto old = p.apvts.copyState(); old.setProperty("processingRevision", 2, nullptr);
  old.removeChild(old.getChildWithProperty("id", "diPhaseAlign"), nullptr);
  auto xml = old.createXml(); juce::AudioProcessor::copyXmlToBinary(*xml, block);
  restored.setStateInformation(block.getData(), (int)block.getSize());
  check(restored.isRefinedSound() && restored.apvts.getRawParameterValue("diPhaseAlign")->load() == 0,
        "Old Refined sessions keep the prior unaligned blend until explicit opt-in");
  auto* last = dynamic_cast<juce::RangedAudioParameter*>(p.getParameters().getLast());
  check(last && last->getParameterID() == "diPhaseAlign", "New host parameter is appended after all existing parameters");
}

void latticeEnergy() {
  DIPhaseAlignment phase; phase.prepare({48000., 64, 2});
  double inputEnergy = 0, outputEnergy = 0;
  juce::Random random(31337);
  for (int n = 0; n < 48000; ++n) {
    if (n % 17 == 0) phase.configure(n % 3 != 0, n % 5 != 0, n % 7 != 0,
        n % 11 != 0, (n / 17) % 4, (float)((n / 17) % 101) / 100);
    phase.beginSample((float)(n % 1001) / 1000);
    for (size_t ch = 0; ch < 2; ++ch) {
      const float x = 0.1f * (random.nextFloat() - 0.5f);
      const float y = phase.process(ch, x);
      inputEnergy += (double)x * x; outputEnergy += (double)y * y;
      if (!std::isfinite(y)) ++failures;
    }
  }
  check(outputEnergy <= inputEnergy + 1.e-5, "Normalized lattice remains energy bounded under fast coefficient automation", outputEnergy / inputEnergy);
}
}

int main(int argc, char** argv) {
  juce::ScopedJuceInitialiser_GUI gui;
  const bool legacy = argc > 1 && juce::String(argv[1]) == "--legacy";
  stateCompatibility(); latticeEnergy(); bassGrid(legacy); capturedPreset(legacy);
  if (!legacy) filterVariants();
  std::cout << "Phase blend failures=" << failures << '\n';
  return failures == 0 ? 0 : 1;
}
