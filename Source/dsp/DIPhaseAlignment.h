#pragma once
#include "DspIncludes.h"

// Approximate the bass phase of the amp's protective high-passes and the two
// built-in cabinets, without applying their bass attenuation to the DI. This is
// not a broadband inverse of nonlinear effects, modulation or an arbitrary IR.
// Raw DI at zero blend and the fully wet endpoint are selected by LatencyMix.
class DIPhaseAlignment {
public:
  void prepare(const juce::dsp::ProcessSpec& spec) {
    states.assign(spec.numChannels, {});
    const auto root = [rate = spec.sampleRate](double frequency) {
      return (float)std::sqrt(std::tan(juce::MathConstants<double>::pi * frequency / rate));
    };
    // A first-order all-pass approximates a second-order HP's phase over the
    // bass band. 0.85 is a fixed band fit, not a single-note polarity decision.
    amp25 = root(25.0 * 0.85);
    amp30 = root(30.0 * 0.85);
    tubeDC = root(2.5);
    cut40 = root(40.0);
    cab65 = root(65.0);
    for (auto& value : roots) value.reset(spec.sampleRate, 0.02);
    enable.reset(spec.sampleRate, 0.02);
    first = true;
  }

  void reset() noexcept {
    for (auto& channel : states) channel = {};
    first = true;
  }

  void configure(bool active, bool amp, bool tube, bool lowCut,
                 int cabinet, float cabinetMix) noexcept {
    const float cab = cabinet == 1 ? cab65 : cabinet == 2 ? cut40 : 0.0f;
    const std::array<float, 5> targets{{lowCut ? cut40 : 0.0f,
        amp ? amp25 : 0.0f, amp ? amp30 : 0.0f,
        amp && tube ? tubeDC : 0.0f,
        cab * juce::jlimit(0.0f, 1.0f, cabinetMix)}};
    for (size_t i = 0; i < roots.size(); ++i) {
      if (first) roots[i].setCurrentAndTargetValue(targets[i]);
      else roots[i].setTargetValue(targets[i]);
    }
    if (first) enable.setCurrentAndTargetValue(active ? 1.0f : 0.0f);
    else enable.setTargetValue(active ? 1.0f : 0.0f);
    first = false;
  }

  void beginSample(float mix) noexcept {
    // Fade the phase rotation continuously out as the blend approaches raw DI.
    // Establish it by 20% Amp: waiting until 25% left a measured 1.77 dB
    // cancellation at 10% blend. Full Wet stays unchanged.
    const double strength = enable.getNextValue() * juce::jlimit(0.0f, 1.0f, mix * 5.0f);
    for (size_t i = 0; i < roots.size(); ++i) {
      const double r = roots[i].getNextValue() * strength;
      const double square = r * r;
      k[i] = (1.0 - square) / (1.0 + square);
      g[i] = 2.0 * r / (1.0 + square);
    }
  }

  float process(size_t channel, float input) noexcept {
    double x = input;
    for (size_t i = 0; i < roots.size(); ++i) {
      auto& state = states[channel][i];
      if (g[i] == 0.0) {
        state = 0.0;
        continue;
      }
      // Normalized lossless lattice: k^2 + g^2 = 1, including during parameter
      // movement. Unlike a modulated direct-form AP, its state update is a
      // bounded rotation. Fixed-coefficient transfer is (k-z^-1)/(1-k*z^-1).
      const double y = k[i] * x - g[i] * state;
      state = g[i] * x + k[i] * state;
      x = y;
      if (!std::isfinite(state) || !std::isfinite(x)) {
        state = 0.0;
        x = std::isfinite(input) ? input : 0.0f;
      }
    }
    return (float)x;
  }

private:
  std::vector<std::array<double, 5>> states;
  std::array<juce::SmoothedValue<float>, 5> roots;
  juce::SmoothedValue<float> enable;
  std::array<double, 5> k{}, g{};
  float amp25 = 0, amp30 = 0, tubeDC = 0, cut40 = 0, cab65 = 0;
  bool first = true;
};
