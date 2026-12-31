#pragma once
#include "DspIncludes.h"
#include "LivePitchTracker.h"

// Monophonic, causal octave effect. No analysis frames or audio lookahead:
// a hysteretic divider supplies the sub voice, a band-limited square-law
// doubler supplies the upper voice. This intentionally has a different
// character and tracking behaviour from the Studio phase vocoder.
class LiveOctaver {
public:
  void prepare(double rate) {
    sampleRate = rate;
    pitchTracker.prepare(rate);
    const juce::dsp::ProcessSpec spec{rate, 1, 1};
    for (auto* filter : {&inputHighPass, &trackingLowPass, &upperLowPass, &subLowPass})
      filter->prepare(spec);
    inputHighPass.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    inputHighPass.setCutoffFrequency(15.0f);
    trackingLowPass.setCutoffFrequency(250.0f);
    upperLowPass.setCutoffFrequency(2000.0f);
    subLowPass.setCutoffFrequency(45.0f);
    attack = 1.0f - std::exp(-1.0f / (float)(rate * 0.001));
    release = 1.0f - std::exp(-1.0f / (float)(rate * 0.04));
    dcCoefficient = 1.0f - std::exp(-juce::MathConstants<float>::twoPi * 5.0f / (float)rate);
    frequency.reset(rate, 0.01);
    reset();
  }

  void reset() noexcept {
    for (auto* filter : {&inputHighPass, &trackingLowPass, &upperLowPass, &subLowPass})
      filter->reset();
    pitchTracker.reset();
    envelope = trackerEnvelope = upperDC = subDC = 0.0f;
    sign = 1.0f;
    armed = true;
    crossingSeen = false;
    samplesSinceCrossing = 0;
    controlCounter = 0;
    frequency.setCurrentAndTargetValue(55.0f);
    subLowPass.setCutoffFrequency(44.0f);
  }

  void processSample(float input, float& down, float& up, bool audible=true) noexcept {
    if (!std::isfinite(input)) input = 0.0f;
    // Bound the nonlinear side branch; the instrument's dry path is separate.
    input = juce::jlimit(-4.0f, 4.0f, input);
    const float filtered = inputHighPass.processSample(0, input);
    const float tracker = trackingLowPass.processSample(0, filtered);
    if (pitchTracker.processSample(filtered))
      frequency.setTargetValue(pitchTracker.getPitch());
    const float upper = audible ? upperLowPass.processSample(0, filtered) : filtered;
    const float level = std::abs(filtered);
    envelope += (level > envelope ? attack : release) * (level - envelope);
    const float trackerLevel = std::abs(tracker);
    trackerEnvelope += (trackerLevel > trackerEnvelope ? attack : release)
                       * (trackerLevel - trackerEnvelope);

    const float threshold = std::max(1.0e-5f, trackerEnvelope * 0.04f);
    const int minimumPeriod = std::max(1, (int)(pitchTracker.hasPitch()
        ? sampleRate * 0.75 / pitchTracker.getPitch() : sampleRate / 600.0));
    const int timeout = std::max(1, (int)(sampleRate / 15.0));
    samplesSinceCrossing = std::min(timeout + 1, samplesSinceCrossing + 1);
    if (tracker < -threshold) armed = true;
    if (armed && tracker > threshold && samplesSinceCrossing >= minimumPeriod) {
      if (!pitchTracker.hasPitch() && crossingSeen && samplesSinceCrossing <= timeout)
        frequency.setTargetValue(juce::jlimit(20.0f, 600.0f,
                                    (float)(sampleRate / samplesSinceCrossing)));
      crossingSeen = true;
      samplesSinceCrossing = 0;
      sign = -sign;
      armed = false;
    }
    const float cutoff = frequency.getNextValue() * 0.8f;
    // A persistent control counter makes coefficient updates independent of
    // host block boundaries. TPT updates do not allocate coefficient objects.
    if (++controlCounter == 16) {
      subLowPass.setCutoffFrequency(cutoff);
      controlCounter = 0;
    }
    const bool tracking = crossingSeen && samplesSinceCrossing <= timeout;
    const float subRaw = tracking ? sign * envelope * 0.85f : 0.0f;
    const float sub = subLowPass.processSample(0, subRaw);
    subDC += dcCoefficient * (sub - subDC);
    down = sub - subDC;

    const float doubled = envelope > 1.0e-5f
        ? 2.0f * upper * upper / std::max(envelope, 1.0e-4f) : 0.0f;
    upperDC += dcCoefficient * (doubled - upperDC);
    up = doubled - upperDC;
  }

private:
  juce::dsp::StateVariableTPTFilter<float> inputHighPass, trackingLowPass,
      upperLowPass, subLowPass;
  LivePitchTracker pitchTracker;
  juce::SmoothedValue<float> frequency{55.0f};
  double sampleRate = 48000.0;
  float attack = 0.01f, release = 0.001f, dcCoefficient = 0.001f;
  float envelope = 0.0f, trackerEnvelope = 0.0f, upperDC = 0.0f, subDC = 0.0f;
  float sign = 1.0f;
  int samplesSinceCrossing = 0, controlCounter = 0;
  bool armed = true, crossingSeen = false;
};
