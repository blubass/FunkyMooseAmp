#pragma once
#include "DspIncludes.h"
#include <array>

// Causal control-rate periodicity estimator, independent of host block size.
// This delays pitch confidence, not instrument audio. Storage is fixed and
// correlations are bounded (roughly 2 kHz analysis, one search per 4 ms).
class LivePitchTracker {
public:
  void prepare(double rate) {
    decimation = juce::jmax(1, (int)std::lround(rate / 2000.0));
    analysisRate = rate / decimation;
    minLag = juce::jmax(2, (int)(analysisRate / 600.0));
    maxLag = juce::jmin(110, (int)std::ceil(analysisRate / 25.0));
    lowPass.prepare({rate, 1, 1});
    lowPass.setCutoffFrequency(600.0f);
    reset();
  }
  void reset() noexcept {
    history.fill(0.0f);
    lowPass.reset();
    write = filled = decimationCounter = searchCounter = 0;
    valid = false;
    pitch = 55.0f;
  }
  bool processSample(float input) noexcept {
    const float filtered = lowPass.processSample(0, input);
    if (++decimationCounter < decimation) return false;
    decimationCounter = 0;
    history[(size_t)write] = filtered;
    write = (write + 1) % historySize;
    filled = juce::jmin(historySize, filled + 1);
    if (++searchCounter < 8) return false;
    searchCounter = 0;
    if (filled < minLag + window + 2) return false;
    const int available=juce::jmin(maxLag,filled-window-2);
    const double threshold=available<maxLag?.995:.90;
    std::array<double, 112> score{};
    double energy = 0.0;
    for (int i = 0; i < window; ++i) energy += sample(i) * sample(i);
    if (energy < window * 1.0e-10) { valid = false; return false; }
    double best = 0.0;
    for (int lag = minLag - 1; lag <= available + 1; ++lag) {
      double cross = 0.0, delayedEnergy = 0.0;
      for (int i = 0; i < window; ++i) {
        const double x = sample(i), y = sample(i + lag);
        cross += x * y;
        delayedEnergy += y * y;
      }
      score[(size_t)lag] = cross / std::sqrt(juce::jmax(1.0e-24, energy * delayedEnergy));

    }
    auto peakScore = [&score](int lag) {
      const double a = score[(size_t)(lag - 1)], b = score[(size_t)lag], c = score[(size_t)(lag + 1)];
      const double curvature = a - 2.0 * b + c;
      const double offset = std::abs(curvature) > 1.0e-12
          ? juce::jlimit(-0.5, 0.5, 0.5 * (a - c) / curvature) : 0.0;
      return b - 0.25 * (a - c) * offset;
    };
    for (int lag = minLag; lag <= available; ++lag)
      if (score[(size_t)lag] >= score[(size_t)(lag - 1)] && score[(size_t)lag] > score[(size_t)(lag + 1)])
        best = juce::jmax(best, peakScore(lag));
    // Earliest strong periodic peak avoids selecting a multiple of the period;
    // requiring near-best correlation rejects the half-period of a bass whose
    // second harmonic is stronger than its still-present fundamental.
    for (int lag = minLag; lag <= available; ++lag) {
      const double a = score[(size_t)(lag - 1)], b = score[(size_t)lag], c = score[(size_t)(lag + 1)];
      if (peakScore(lag) < threshold || peakScore(lag) < best * 0.985 || b < a || b <= c) continue;
      const double curvature = a - 2.0 * b + c;
      const double offset = std::abs(curvature) > 1.0e-12
          ? juce::jlimit(-0.5, 0.5, 0.5 * (a - c) / curvature) : 0.0;
      pitch = (float)juce::jlimit(25.0, 600.0, analysisRate / (lag + offset));
      valid = true;
      return true;
    }
    valid = false;
    return false;
  }
  bool hasPitch() const noexcept { return valid; }
  float getPitch() const noexcept { return pitch; }
private:
  double sample(int age) const noexcept {
    return history[(size_t)((write - 1 - age + historySize) % historySize)];
  }
  static constexpr int historySize = 192, window = 64;
  std::array<float, historySize> history{};
  juce::dsp::StateVariableTPTFilter<float> lowPass;
  double analysisRate = 2000.0;
  int decimation = 24, minLag = 3, maxLag = 80;
  int write = 0, filled = 0, decimationCounter = 0, searchCounter = 0;
  float pitch = 55.0f;
  bool valid = false;
};
