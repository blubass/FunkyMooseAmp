#pragma once
#include "../dsp/DspIncludes.h"
#include <array>
#include <atomic>
#include <memory>

// Non-audio callers submit paths. Only this worker decodes, prepares and destroys
// convolution engines. A bounded ownership handoff never locks or frees in audio.
class IRLoader final : private juce::Thread {
public:
  enum class Status { empty, loading, ready, error };
  struct Prepared {
    std::unique_ptr<juce::dsp::Convolution> convolution;
    uint64_t revision = 0, specVersion = 0;
    float tail = 0;
  };
  IRLoader() : Thread("Funky Moose IR loader") { startThread(); }
  ~IRLoader() override {
    signalThreadShouldExit(); notify(); stopThread(-1);
    delete ready.exchange(nullptr);
    collect();
  }
  void configure(const juce::dsp::ProcessSpec& value) {
    uint64_t serial; bool needsIR;
    { const juce::ScopedLock lock(commandLock); spec=value; configured=true;
      if(status.load()==Status::error)requestedPath=validPath;
      serial=specVersion.fetch_add(1)+1;needsIR=requestedPath.isNotEmpty();
      revision.fetch_add(1);status.store(needsIR?Status::loading:Status::empty); }
    notify();
    // Host preparation is non-realtime. A restored/offline render must not
    // start with dry audio merely because its IR was still being decoded.
    if(needsIR) {
      const auto deadline=juce::Time::getMillisecondCounter()+5000u;
      while(finishedSpec.load()<serial && !threadShouldExit()) {
        if((int32_t)(deadline-juce::Time::getMillisecondCounter())<=0)break;
        completed.wait(20);
      }
    }
  }
  uint64_t getSpecVersion() const noexcept { return specVersion.load(); }
  uint64_t request(const juce::String& path) {
    uint64_t next;
    { const juce::ScopedLock lock(commandLock); requestedPath = path;
      next = revision.fetch_add(1) + 1; status.store(path.isEmpty()?Status::empty:Status::loading);
      if(path.isEmpty())validPath.clear(); }
    notify(); return next;
  }
  Status getStatus() const noexcept { return status.load(); }
  uint64_t getRevision() const noexcept { return revision.load(); }
  float getTail() const noexcept { return tail.load(); }
  juce::String getPath() const { const juce::ScopedLock lock(commandLock); return status.load()==Status::loading ? requestedPath : validPath; }
  juce::String getError() const { const juce::ScopedLock lock(commandLock); return error; }

  // Audio producer / worker consumer. If full, retain the current engine and
  // defer the next transition; audio must never wait for the worker.
  bool canRetire() const noexcept {
    return (retireWrite.load(std::memory_order_relaxed) + 1) % capacity
        != retireRead.load(std::memory_order_acquire);
  }
  void retire(Prepared* value) noexcept {
    if (!value) return;
    const auto write = retireWrite.load(std::memory_order_relaxed);
    jassert(canRetire());
    retired[write] = value;
    retireWrite.store((write + 1) % capacity, std::memory_order_release);
  }
  Prepared* take() noexcept {
    return canRetire() ? ready.exchange(nullptr, std::memory_order_acq_rel) : nullptr;
  }
private:
  void collect() {
    auto read = retireRead.load(std::memory_order_relaxed);
    while (read != retireWrite.load(std::memory_order_acquire)) {
      delete retired[read]; read = (read + 1) % capacity;
      retireRead.store(read, std::memory_order_release);
    }
  }
  void run() override {
    juce::AudioFormatManager formats;
    formats.registerFormat(new juce::WavAudioFormat(), true);
    formats.registerFormat(new juce::AiffAudioFormat(), false);
    uint64_t handled = 0;
    while (!threadShouldExit()) {
      collect();
      juce::String path; juce::dsp::ProcessSpec target{}; uint64_t version, specSerial=0;
      Prepared* displaced=nullptr;
      { const juce::ScopedLock lock(commandLock);
        version = revision.load();
        if (!configured || version == handled) { version = 0; }
        else { path = requestedPath; target = spec; handled = version; specSerial=specVersion.load(); }
      }
      if (version == 0) { wait(100); continue; }
      auto result = std::make_unique<Prepared>(); result->revision = version; result->specVersion=specSerial;
      juce::String failure;
      if (path.isNotEmpty()) {
        juce::File file(path);
        std::unique_ptr<juce::AudioFormatReader> reader;
        if (file.existsAsFile() && file.getSize() <= 64 * 1024 * 1024)
          reader.reset(formats.createReaderFor(file));
        if (!reader || !std::isfinite(reader->sampleRate) || reader->sampleRate < 8000 || reader->sampleRate > 384000
            || reader->numChannels < 1 || reader->numChannels > 2
            || reader->lengthInSamples < 1 || reader->lengthInSamples > reader->sampleRate * 2.0) {
          failure = "IR must be a valid mono/stereo WAV/AIFF, at most 2 seconds.";
        } else {
          juce::AudioBuffer<float> data((int)reader->numChannels, (int)reader->lengthInSamples);
          bool valid = reader->read(&data, 0, data.getNumSamples(), 0, true, true);
          double energy = 0;
          for (int ch = 0; ch < data.getNumChannels(); ++ch)
            for (int i = 0; i < data.getNumSamples(); ++i) {
              const float value = data.getSample(ch, i);
              valid = valid && std::isfinite(value); energy += (double)value * value;
            }
          if (!valid || !std::isfinite(energy) || energy < 1.0e-20)
            failure = "IR contains no usable finite audio.";
          else {
            result->tail = (float)(data.getNumSamples() / reader->sampleRate);
            if(!sharedQueue)sharedQueue=std::make_unique<juce::dsp::ConvolutionMessageQueue>();
            result->convolution = std::make_unique<juce::dsp::Convolution>(*sharedQueue);
            result->convolution->loadImpulseResponse(std::move(data), reader->sampleRate,
                juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::yes,
                juce::dsp::Convolution::Normalise::yes);
            // prepare synchronously installs the queued IR, entirely off audio.
            result->convolution->prepare(target);
          }
        }
      }
      { const juce::ScopedLock lock(commandLock);
        if (version != revision.load()) continue; // a newer request owns status
        if (failure.isNotEmpty()) { error = failure; status.store(Status::error); finishedSpec.store(specSerial); completed.signal(); continue; }
        validPath = path; error.clear(); tail.store(result->tail);
        displaced=ready.exchange(result.release(), std::memory_order_acq_rel);
        status.store(path.isEmpty() ? Status::empty : Status::ready);
        finishedSpec.store(specSerial);completed.signal();
      }
      delete displaced; // expensive destruction must not hold the UI request lock
    }
    collect();
  }
  static constexpr size_t capacity = 8;
  std::unique_ptr<juce::dsp::ConvolutionMessageQueue> sharedQueue;
  mutable juce::CriticalSection commandLock;
  juce::String requestedPath, validPath, error;
  juce::dsp::ProcessSpec spec{44100,512,2}; bool configured = false;
  juce::WaitableEvent completed;
  std::atomic<uint64_t> revision{0},specVersion{0},finishedSpec{0};
  std::atomic<Status> status{Status::empty}; std::atomic<float> tail{0};
  std::atomic<Prepared*> ready{nullptr};
  std::array<Prepared*, capacity> retired{};
  std::atomic<size_t> retireRead{0}, retireWrite{0};
};
