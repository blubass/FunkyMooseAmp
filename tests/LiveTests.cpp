#include "../Source/PluginProcessor.h"
#include <iostream>
#include <complex>
#include <thread>
#include <vector>

namespace {
int failures = 0;
void check(bool pass, const char* text, double value = 0.0) {
  std::cout << (pass ? "PASS " : "FAIL ") << text << ": " << value << '\n';
  failures += !pass;
}
void parameter(FunkyMooseAudioProcessor& p, const char* id, float value) {
  auto* param = p.apvts.getParameter(id);
  if (!param) { ++failures; return; }
  param->setValueNotifyingHost(param->convertTo0to1(value));
}
void setup(FunkyMooseAudioProcessor& p, bool live, int voice, float mix) {
  p.requestLiveMode(live);
  for (const char* id : {"autoGate", "octOn", "envOn", "chorusOn", "phaserOn", "autoGain",
                          "bypass", "ampAutoGain", "compAutoMakeup", "monoMakerOn"})
    parameter(p, id, 0.0f);
  parameter(p, "masterOn", 1.0f);
  parameter(p, "masterOut", -3.0f);
  parameter(p, "masterMix", mix);
  parameter(p, "ampOn", 1.0f);
  parameter(p, "tubeOn", voice > 0 ? 1.0f : 0.0f);
  parameter(p, "compOn", voice == 2 ? 1.0f : 0.0f);
  parameter(p, "punch", voice == 2 ? 1.0f : 0.0f);
  parameter(p, "compInput", 0.0f);
  parameter(p, "compThresh", -24.0f);
  parameter(p, "ampGain", 8.0f);
  parameter(p, "ampBass", 3.0f);
  parameter(p, "ampMid", 2.0f);
  parameter(p, "ampTreble", -2.0f);
  parameter(p, "ampVolume", -8.0f);
  parameter(p, "ampSag", 60.0f);
  parameter(p, "cabType", voice == 1 ? 2.0f : 1.0f);
  p.setRateAndBufferSizeDetails(48000.0, 64);
  p.prepareToPlay(48000.0, 64);
}

double benchmark(bool live) {
  FunkyMooseAudioProcessor p;
  setup(p, live, 2, 100.0f);
  parameter(p, "octOn", 1.0f);
  parameter(p, "octMix", 35.0f);
  juce::AudioBuffer<float> buffer(2, 64);
  juce::MidiBuffer midi;
  for (int block = 0; block < 200; ++block) {
    for (int ch = 0; ch < 2; ++ch)
      for (int i = 0; i < 64; ++i)
        buffer.setSample(ch, i, 0.15f * std::sin((float)(block * 64 + i) * 0.013f));
    p.processBlock(buffer, midi);
  }
  const auto start = juce::Time::getHighResolutionTicks();
  for (int block = 0; block < 1000; ++block) {
    for (int ch = 0; ch < 2; ++ch)
      for (int i = 0; i < 64; ++i)
        buffer.setSample(ch, i, 0.15f * std::sin((float)(block * 64 + i) * 0.013f));
    p.processBlock(buffer, midi);
  }
  return juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - start)
      * 1.0e6 / 1000.0;
}

std::vector<float> renderCore(bool live, int voice, float mix, bool autoGain = false) {
  FunkyMooseAudioProcessor p;
  setup(p, live, voice, mix);
  parameter(p, "autoGain", autoGain ? 1.f : 0.f);
  const int count = 64000;
  std::vector<float> output((size_t)count);
  juce::AudioBuffer<float> buffer(2, 64);
  juce::MidiBuffer midi;
  for (int offset = 0; offset < count; offset += 64) {
    for (int i = 0; i < 64; ++i) {
      const int sample = offset + i - 48000;
      const float t = (float)sample / 48000.0f;
      // Silence preroll settles controls. Then a synthetic bass transient with
      // a short upper attack probes tone, dynamics and peak preservation.
      const float x = sample < 0 ? 0.0f :
          0.24f * std::exp(-t * 8.0f) * std::sin(t * 55.0f * juce::MathConstants<float>::twoPi)
          + 0.10f * std::exp(-t * 150.0f) * std::cos(t * 1500.0f * juce::MathConstants<float>::twoPi);
      buffer.setSample(0, i, x);
      buffer.setSample(1, i, x * 0.93f);
    }
    p.processBlock(buffer, midi);
    for (int i = 0; i < 64; ++i) output[(size_t)(offset + i)] = buffer.getSample(0, i);
  }
  return output;
}

double magnitude(const std::vector<float>& audio, double hz, double rate) {
  std::complex<double> phase{1.0, 0.0}, sum{};
  const auto step = std::polar(1.0, -juce::MathConstants<double>::twoPi * hz / rate);
  const size_t start = (size_t)rate;
  const size_t size = audio.size() - start;
  for (size_t i = 0; i < size; ++i) {
    const double window = 0.5 - 0.5 * std::cos(juce::MathConstants<double>::twoPi * i / (size - 1));
    sum += (double)audio[start + i] * window * phase;
    phase *= step;
  }
  return 4.0 * std::abs(sum) / (double)size;
}

void octaveSpectrum(double rate, double fundamental) {
  LiveOctaver oct;
  oct.prepare(rate);
  std::vector<float> down((size_t)(rate * 3)), up(down.size());
  bool finite = true;
  for (size_t i = 0; i < down.size(); ++i) {
    const float sample = (float)(0.25 * std::sin(juce::MathConstants<double>::twoPi * fundamental * i / rate));
    oct.processSample(sample, down[i], up[i]);
    finite &= std::isfinite(down[i]) && std::isfinite(up[i]);
  }
  const double sub = magnitude(down, fundamental * 0.5, rate);
  const double upper = magnitude(up, fundamental * 2.0, rate);
  const double subLeak = magnitude(down, fundamental, rate);
  const double upperLeak = magnitude(up, fundamental, rate);
  std::cout << "Octave rate=" << rate << " f=" << fundamental << " sub=" << sub << " upper=" << upper << '\n';
  check(finite && sub > 0.02 && sub > 5.0 * subLeak, "Sub voice contains the half-frequency fundamental", sub);
  check(upper > 0.02 && upper > 5.0 * upperLeak, "Upper voice contains the double-frequency fundamental", upper);
  float tail = 0.0f;
  for (int i = 0; i < (int)rate * 2; ++i) {
    float d, u;
    oct.processSample(0.0f, d, u);
    if (i > (int)rate) tail = std::max(tail, std::max(std::abs(d), std::abs(u)));
  }
  check(tail < 1e-4f, "Live octave decays to silence", tail);
}

std::vector<float> renderLiveModule(int blockSize, double rate, int count) {
  OctEnvModule oct;
  oct.setLiveMode(true);
  oct.prepare({rate, 512, 1});
  oct.setOctaveOn(true);
  oct.setOctave1(1.0f);
  oct.setOctave2(1.0f);
  oct.setOctaveMix(0.7f);
  std::vector<float> output((size_t)count);
  juce::AudioBuffer<float> buffer(1, blockSize);
  for (int offset = 0; offset < count; offset += blockSize) {
    const int n = std::min(blockSize, count - offset);
    for (int i = 0; i < n; ++i)
      buffer.setSample(0, i, 0.2f * std::sin((float)(offset + i) * 55.0f * juce::MathConstants<float>::twoPi / (float)rate));
    auto block = juce::dsp::AudioBlock<float>(buffer).getSubBlock(0, (size_t)n);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    oct.process(ctx);
    for (int i = 0; i < n; ++i) output[(size_t)(offset + i)] = buffer.getSample(0, i);
  }
  return output;
}
void integratedVoices() {
  const auto single = renderLiveModule(1, 48000.0, 8192);
  for (int size : {127, 512}) {
    const auto blocks = renderLiveModule(size, 48000.0, 8192);
    float error = 0.0f;
    for (size_t i = 0; i < single.size(); ++i)
      error = std::max(error, std::abs(single[i] - blocks[i]));
    check(error < 1e-6f, "Oversampled Live voices are independent of tested host block sizes", error);
  }
  for (double rate : {44100.0, 48000.0, 96000.0, 192000.0}) {
    const auto audio = renderLiveModule(127, rate, (int)rate * 3);
    check(magnitude(audio, 27.5, rate) > 0.02 && magnitude(audio, 110.0, rate) > 0.02,
          "Actual oversampled module retains both octave voices", rate);
  }
  LiveOctaver guarded;
  guarded.prepare(48000.0);
  bool finite = true;
  for (float value : {std::numeric_limits<float>::quiet_NaN(),
                       std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(), 1000.0f}) {
    float sub, up;
    guarded.processSample(value, sub, up);
    finite &= std::isfinite(sub) && std::isfinite(up);
  }
  check(finite, "New voice generator handles nonfinite/out-of-range input");
}

void aliasRejection() {
  const double rate = 48000.0;
  LiveOctaver raw;
  raw.prepare(rate);
  OctEnvModule filtered;
  filtered.setLiveMode(true);
  filtered.prepare({rate, 64, 1});
  filtered.setOctaveOn(true);
  filtered.setOctave1(0.0f);
  filtered.setOctave2(1.0f);
  filtered.setOctaveMix(1.0f);
  std::vector<float> rawUp(96000), oversampledUp(rawUp.size());
  juce::AudioBuffer<float> buffer(1, 64);
  for (int offset = 0; offset < (int)rawUp.size(); offset += 64) {
    for (int i = 0; i < 64; ++i) {
      const float x = (float)(0.25 * std::sin(juce::MathConstants<double>::twoPi * 14000.0 * (offset + i) / rate));
      float sub;
      raw.processSample(x, sub, rawUp[(size_t)(offset + i)]);
      buffer.setSample(0, i, x);
    }
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> ctx(block);
    filtered.process(ctx);
    for (int i = 0; i < 64; ++i) oversampledUp[(size_t)(offset + i)] = buffer.getSample(0, i);
  }
  // 14kHz doubled would fold from 28kHz to 20kHz at 48kHz. This is a
  // deliberate stress signal, not a claim about all nonlinear alias products.
  const double before = magnitude(rawUp, 20000.0, rate);
  const double after = magnitude(oversampledUp, 20000.0, rate);
  std::cout << "Octave alias stress: raw=" << before << " oversampled=" << after << '\n';
  check(after < before * 0.01, "4x octave processing suppresses selected folded component by >40dB", after);
}

struct TestPlayHead : juce::AudioPlayHead {
  bool playing = false, recording = false;
  juce::Optional<PositionInfo> getPosition() const override {
    PositionInfo info;
    info.setIsPlaying(playing);
    info.setIsRecording(recording);
    return info;
  }
};

// VST3 latency notifications can synchronously ask the host to restart its
// graph. A host may wait for an audio callback, which also needs callbackLock.
// Probe from another thread: recursive acquisition on this thread would hide
// the lock inversion. tryEnter keeps a failing test bounded instead of hanging.
void latencyNotificationReentry() {
  FunkyMooseAudioProcessor p;
  setup(p, true, 0, 100.0f);
  struct Listener : juce::AudioProcessorListener {
    int notifications = 0;
    bool callbackLockAvailable = true, stateReady = true;
    void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged(juce::AudioProcessor* processor,
                               const ChangeDetails& details) override {
      if (!details.latencyChanged) return;
      ++notifications;
      auto& amp = *static_cast<FunkyMooseAudioProcessor*>(processor);
      stateReady &= amp.isLiveMode() == (amp.getLatencySamples() == 18);
      bool acquired = false;
      std::thread callback([&] {
        acquired = amp.getCallbackLock().tryEnter();
        if (acquired) amp.getCallbackLock().exit();
      });
      callback.join();
      callbackLockAvailable &= acquired;
    }
  } listener;
  p.addListener(&listener);
  for (bool live : {false, true}) {
    p.requestLiveMode(live);
    check(p.applyPendingProcessingMode(), "Stopped mode request applies with synchronous host listener");
  }
  p.removeListener(&listener);
  check(listener.notifications == 2, "Both mode changes notify latency exactly once", listener.notifications);
  check(listener.callbackLockAvailable, "Host latency notification releases callback lock for another thread");
  check(listener.stateReady, "Prepared mode is published before host latency notification");
}

// A direct-processor timing probe on an ordinary test thread. These statistics
// are not Cubase audio-device deadlines, xruns, or realtime scheduling evidence.
void smallBufferProbe() {
  constexpr int measuredBlocks = 10000;
  for (int size : {32, 64, 128}) {
    for (bool live : {true, false}) {
      FunkyMooseAudioProcessor p;
      setup(p, live, 2, 50.0f);
      parameter(p, "octOn", 1.0f);
      parameter(p, "octMix", 35.0f);
      p.setRateAndBufferSizeDetails(48000.0, size);
      p.prepareToPlay(48000.0, size);
      TestPlayHead transport;
      transport.recording = true;
      p.setPlayHead(&transport);
      juce::AudioBuffer<float> buffer(2, size);
      juce::MidiBuffer midi;
      std::vector<double> elapsed(measuredBlocks);
      bool finite = true;
      for (int block = -500; block < measuredBlocks; ++block) {
        for (int i = 0; i < size; ++i) {
          const double phase = (block + 500.0) * size + i;
          const float input = (float)(0.12 * std::sin(phase * 55.0 * juce::MathConstants<double>::twoPi / 48000.0)
                           + 0.06 * std::sin(phase * 110.0 * juce::MathConstants<double>::twoPi / 48000.0));
          buffer.setSample(0, i, input);
          buffer.setSample(1, i, input * 0.93f);
        }
        const auto start = juce::Time::getHighResolutionTicks();
        p.processBlock(buffer, midi);
        const auto end = juce::Time::getHighResolutionTicks();
        if (block >= 0)
          elapsed[(size_t)block] = juce::Time::highResolutionTicksToSeconds(end - start) * 1.0e6;
        for (int ch = 0; ch < 2; ++ch)
          for (int i = 0; i < size; ++i) finite &= std::isfinite(buffer.getSample(ch, i));
      }
      const double budget = size / 48000.0 * 1.0e6;
      const auto over = std::count_if(elapsed.begin(), elapsed.end(), [budget](double t) { return t > budget; });
      std::sort(elapsed.begin(), elapsed.end());
      std::cout << (live ? "Live" : "Studio") << " rate=48000 block=" << size
                << " blocks=" << measuredBlocks << " median-us=" << elapsed[5000]
                << " p99-us=" << elapsed[9899] << " p99.9-us=" << elapsed[9989]
                << " max-us=" << elapsed.back() << " nominal-budget-us=" << budget
                << " over-budget=" << over << '\n';
      check(finite && p.getLatencySamples() == (live ? 18 : 1036),
            "Small-buffer recording-flag probe stays finite with stable latency");
      p.requestLiveMode(!live);
      check(!p.applyPendingProcessingMode(), "Small-buffer recording flag defers reconfiguration");
      p.setPlayHead(nullptr);
    }
  }
}

void modesAndState() {
  FunkyMooseAudioProcessor p;
  check(p.getRequestedLiveMode(), "New instance defaults to Live");
  p.setRateAndBufferSizeDetails(48000.0, 64);
  p.prepareToPlay(48000.0, 64);
  check(p.isLiveMode() && p.getLatencySamples() == 18, "Live latency is 18 samples", p.getLatencySamples());
  p.loadPreset("Doom Moose");
  check(p.getRequestedLiveMode(), "Sound preset retains the session processing mode");

  TestPlayHead playhead;
  p.setPlayHead(&playhead);
  juce::AudioBuffer<float> empty(2, 0);
  juce::MidiBuffer midi;
  playhead.playing = true;
  p.processBlock(empty, midi);
  p.requestLiveMode(false);
  check(!p.applyPendingProcessingMode() && p.getLatencySamples() == 18,
        "Mode change is deferred during playback");
  playhead.playing = false;
  playhead.recording = true;
  p.processBlock(empty, midi);
  check(!p.applyPendingProcessingMode() && p.getLatencySamples() == 18,
        "Recording-only transport state also defers mode changes");
  playhead.recording = false;
  p.processBlock(empty, midi);
  check(p.applyPendingProcessingMode() && !p.isLiveMode() && p.getLatencySamples() == 1036,
        "Stopped transport applies Studio and updates latency");
  p.requestLiveMode(true);
  check(p.applyPendingProcessingMode() && !p.isSuspended() && p.getLatencySamples() == 18,
        "Switch back restores Live and resumes processing");

  juce::MemoryBlock state;
  p.getStateInformation(state);
  FunkyMooseAudioProcessor restored;
  restored.setStateInformation(state.getData(), (int)state.getSize());
  restored.prepareToPlay(48000.0, 64);
  check(restored.isLiveMode() && restored.getLatencySamples() == 18, "Live session state roundtrip");
  auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), (int)state.getSize());
  xml->removeAttribute("liveMode");
  juce::AudioProcessor::copyXmlToBinary(*xml, state);
  restored.setStateInformation(state.getData(), (int)state.getSize());
  restored.prepareToPlay(48000.0, 64);
  check(!restored.isLiveMode() && restored.getLatencySamples() == 1036,
        "Session without mode property migrates to Studio");
  p.setPlayHead(nullptr);
}
}

int main(int argc, char** argv) {
  juce::ScopedJuceInitialiser_GUI juce;
  if (argc == 2 && juce::String(argv[1]) == "--mode-host-lock") {
    latencyNotificationReentry();
    return failures == 0 ? 0 : 1;
  }
  if (argc == 2 && juce::String(argv[1]) == "--benchmark") {
    std::vector<double> live, studio;
    for (int i = 0; i < 3; ++i) { studio.push_back(benchmark(false)); live.push_back(benchmark(true)); }
    std::sort(live.begin(), live.end());
    std::sort(studio.begin(), studio.end());
    std::cout << "Stereo 48kHz / 64 samples, active amp/drive/comp/Punch/cab/octave, 1000 blocks per run, median of 3\n"
              << "Mean block time incl. identical input fill: Live=" << live[1] << " us; Studio=" << studio[1]
              << " us; ratio=" << live[1] / studio[1] << '\n';
    return 0;
  }
  if (argc == 2 && juce::String(argv[1]) == "--small-buffers") {
    smallBufferProbe();
    return failures == 0 ? 0 : 1;
  }
  latencyNotificationReentry();
  modesAndState();
  {
    const auto live = renderCore(true, 2, 50.f, true);
    const auto studio = renderCore(false, 2, 50.f, true);
    float error = 0;
    for (size_t i = 48000; i < live.size() - 1036; ++i)
      error = std::max(error, std::abs(live[i + 18] - studio[i + 1036]));
    check(error < 3.e-5f, "Auto-Gain reference follows Live/Studio latency with DI blend", error);
  }
  aliasRejection();
  integratedVoices();
  for (int voice : {0, 1, 2}) {
    for (float mix : {0.0f, 50.0f, 100.0f}) {
      const auto live = renderCore(true, voice, mix);
      const auto studio = renderCore(false, voice, mix);
      float error = 0.0f, livePeak = 0.0f, studioPeak = 0.0f;
      for (size_t i = 48000; i < live.size() - 1036; ++i) {
        error = std::max(error, std::abs(live[i + 18] - studio[i + 1036]));
        livePeak = std::max(livePeak, std::abs(live[i + 18]));
        studioPeak = std::max(studioPeak, std::abs(studio[i + 1036]));
      }
      std::cout << "Core voice=" << voice << " mix=" << mix << " peak difference=" << std::abs(livePeak - studioPeak) << '\n';
      check(error < 3e-5f, "Time-aligned amp/drive/compressor/Punch/Cab matches Studio", error);
    }
  }
  for (double rate : {44100.0, 48000.0, 96000.0, 192000.0})
    for (double hz : {30.867706, 41.203445, 55.0, 98.0, 164.813778})
      octaveSpectrum(rate, hz);

  if (argc == 3 && juce::String(argv[1]) == "--screenshot") {
    FunkyMooseAudioProcessor p;
    p.prepareToPlay(48000.0, 64);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    const auto snapshot = editor->createComponentSnapshot(editor->getLocalBounds(), true, 2.0f);
    juce::FileOutputStream stream{juce::File(juce::String(argv[2]))};
    juce::PNGImageFormat png;
    check(stream.openedOk() && png.writeImageToStream(snapshot, stream), "Editor screenshot saved");
  }
  std::cout << "Live failures=" << failures << '\n';
  return failures == 0 ? 0 : 1;
}
