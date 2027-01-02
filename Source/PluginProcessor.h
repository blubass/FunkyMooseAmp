#pragma once
#include "JuceIncludes.h"
#include "dsp/AudioFifo.h"
#include "dsp/MooseDSPChain.h"
#include "dsp/DIPhaseAlignment.h"
#include "engine/RealtimeParameter.h"
#include "engine/TunerAnalyzer.h"
#include <array>
#include <atomic>
#include <memory>
#include <vector>

//==============================================================================
class FunkyMooseAudioProcessor
    : public juce::AudioProcessor,
      public juce::AudioProcessorParameter::Listener,
      private juce::Timer {
private:
  IRLoader irLoader; // outlives the DSP chain and its transferred IR engines
public:
  static constexpr int projectVersion = 133;
  static constexpr int defaultEditorWidth = 1024;
  static constexpr int defaultEditorHeight = 576;

  FunkyMooseAudioProcessor();
  ~FunkyMooseAudioProcessor() override;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override {
    const juce::ScopedLock lock(getCallbackLock());
    modePrepared.store(false);
    mState.prepared = false;
  }

  // Session setting, not a sound preset/automatable parameter. Applying a mode
  // restarts the delay paths between performances, never inside processBlock.
  void requestLiveMode(bool live) noexcept { requestedLive.store(live); }
  bool getRequestedLiveMode() const noexcept { return requestedLive.load(); }
  bool isLiveMode() const noexcept { return activeLive.load(); }
  bool isRefinedSound() const noexcept { return refinedSound.load(); }
  void setRefinedSound(bool value) { if(refinedSound.exchange(value)!=value)updateHostDisplay(juce::AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true)); }
  bool isModeChangePending() const noexcept { return requestedLive.load() != activeLive.load(); }
  float getProcessingLatencyMs() const noexcept { return processingLatencyMs.load(); }
  bool applyPendingProcessingMode(); // message thread only

  bool isBusesLayoutSupported(const BusesLayout &layouts) const override;

  void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
  void processBlockBypassed(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

  juce::AudioProcessorEditor *createEditor() override;
  bool hasEditor() const override { return true; }

  const juce::String getName() const override {
    return "Funky Moose Amp";
  }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 0.5 + (double)irLoader.getTail(); }
  void requestCustomIR(const juce::String&, bool selectWhenReady = false);
  void clearCustomIR() { requestCustomIR({}); }
  juce::String getCustomIRPath() const { return irLoader.getPath(); }
  IRLoader::Status getIRStatus() const noexcept { return irLoader.getStatus(); }
  juce::String getIRError() const { return irLoader.getError(); }
  void serviceControlUpdates();

  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String &) override {}

  void getStateInformation(juce::MemoryBlock &) override;
  void setStateInformation(const void *, int) override;

  // Preset management
  juce::StringArray getPresetList();
  void loadPreset(const juce::String &presetName);
  void savePreset(const juce::String &presetName);
  juce::File getPresetsFolder();
  void loadFactoryPresets();
  juce::String currentPresetName;

  std::atomic<float> rmsLinear{0.0f};

  // MIDI Learn (realtime-safe)
  // UI flow stays the same: user enables learn, then moves a parameter -> next
  // CC maps to it.
  std::atomic<bool> isMidiLearnActive{false};

  // Index of the parameter we are currently learning (set in parameterChanged
  // when learn is armed)
  std::atomic<int> learningParamIndex{-1};

  // Set by audio thread when a CC is captured during learn; consumed on message
  // thread for persistence
  std::atomic<int> learnedCC{-1};

  // Marks that mapping changed; triggers AsyncUpdater to save on message thread
  std::atomic<bool> midiMapDirty{false};

  // O(1) CC->Param mapping: -1 means unmapped (Realtime-Safe)
  std::atomic<int> ccToParamIndex[128];

  // Parameter registry (stable for life of processor)
  std::vector<juce::RangedAudioParameter *> parameters;
  std::vector<juce::String> parameterIDs;

  void clearMidiMapping(const juce::String &paramID);
  void saveMidiMap();
  void loadMidiMap();


  void setLastEditorSize(int width, int height) noexcept {
    lastEditorWidth.store(juce::jlimit(1024, 3072, width),
                          std::memory_order_relaxed);
    lastEditorHeight.store(juce::jlimit(576, 1728, height),
                           std::memory_order_relaxed);
  }

  juce::Rectangle<int> getLastEditorBounds() const noexcept {
    return {0, 0, lastEditorWidth.load(std::memory_order_relaxed),
            lastEditorHeight.load(std::memory_order_relaxed)};
  }

  // UI session choice, deliberately outside the existing automatable skin enum.
  int getGenreSkin() const noexcept { return genreSkin.load(std::memory_order_relaxed); }
  void setGenreSkin(int index) noexcept {
    genreSkin.store(juce::jlimit(-1, 5, index), std::memory_order_relaxed);
  }

  void handleAkaiMpkMiniMapping(int ccNum, float ccVal);
  void handleAkaiMpkMiniToggles(const juce::MidiMessage &msg, int noteNum);

  void parameterChanged(const juce::String &parameterID,
                        float newValue);
  void parameterValueChanged(int index,float value) override;
  void parameterGestureChanged(int,bool) override {}

  juce::AudioProcessorValueTreeState apvts;

  static juce::AudioProcessorValueTreeState::ParameterLayout createParams();

  // ===== UI meter taps (thread-safe from DSP chain) =====
  float getInRms() const noexcept {
    return dspChain.getOutputGain().getInRms();
  }
  float getOutRms() const noexcept {
    return dspChain.getOutputGain().getOutRms();
  }
  float getCPUUsage() const noexcept { return cpuUsage.load(); }
  float getMidiActivity() const noexcept { return midiActivity.load(); }
  float getCompGainReductionDb() const noexcept {
    return dspChain.getCompressor().getGainReductionDb();
  }
  float getSaturationLevel() const noexcept {
    return dspChain.getAmpTone().getSaturationLevel();
  }
  float getGateActivity() const noexcept {
    return dspChain.getSmartGate().getGateActivity();
  }
  // Punch enabled state for UI handled via parameter listener or polling?
  // The UI queries this via parameter usually. "Punch" button state is enough?
  // Or isPunchEnabledForUI used for animation?
  bool isPunchEnabledForUI() const noexcept { return punchEnabledForUI.load(); }

  AudioFifo &getTunerFifo() { return tunerFifo; }
  std::atomic<bool> &getTunerFlag() { return tunerIsOn; }
  const TunerAnalyzer& getTunerAnalyzer() const noexcept { return tunerAnalyzer; }

  // internal DSP state structure
  struct DSPState {
    juce::dsp::ProcessSpec spec{44100.0, 512, 2};
    bool prepared = false;
  };

  DSPState mState;

  // Exposed to editor for Elch animation.
  std::atomic<bool> punchEnabledForUI{false};

  bool lastGateOn = true;
  bool lastAmpOn = true;
  bool lastCompOn = false;
  bool lastOctOn = false;
  bool lastEnvOn = false;
  bool lastPhaserOn = false;
  bool lastChorusOn = false;
  bool lastMojoOn = true;
  bool lastLowCutOn = false;
  bool lastMonoMakerOn = true;
  bool lastAutoGainState = false;
  bool firstProcessBlockCall = true;

  std::atomic<float> cpuUsage{0.0f};
  std::atomic<float> midiActivity{0.0f};
  std::atomic<int> lastMidiType{0}; // 1: Note, 2: CC
  std::atomic<int> lastMidiNumber{-1};

  AudioFifo tunerFifo;
  juce::AudioBuffer<float> tunerScratchMono;
  juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>
      tunerMuteSmoothed;
  std::atomic<bool> tunerIsOn{false};
  TunerAnalyzer tunerAnalyzer{tunerFifo,tunerIsOn};

private:
  MooseDSPChain dspChain;

public:

  // Cached parameters for high-performance retrieval
  // autoGateParam = SmartGate on/off, ampAutoGainParam = amp auto-gain,
  // autoGainParam = output auto-gain
  RealtimeParameter *bypassParam = nullptr;
  RealtimeParameter *autoGateParam = nullptr;
  RealtimeParameter *octOnParam = nullptr;
  RealtimeParameter *oct1Param = nullptr;
  RealtimeParameter *oct2Param = nullptr;
  RealtimeParameter *octMixParam = nullptr;
  RealtimeParameter *envOnParam = nullptr;
  RealtimeParameter *envAttackParam = nullptr;
  RealtimeParameter *envDecayParam = nullptr;
  RealtimeParameter *envRangeParam = nullptr;
  RealtimeParameter *ampOnParam = nullptr;
  RealtimeParameter *tubeOnParam = nullptr;
  RealtimeParameter *slapParam = nullptr;
  RealtimeParameter *ampBassParam = nullptr;
  RealtimeParameter *ampMidParam = nullptr;
  RealtimeParameter *ampTrebleParam = nullptr;
  RealtimeParameter *ampVolumeParam = nullptr;
  RealtimeParameter *ampGainParam = nullptr;
  RealtimeParameter *ampAutoGainParam = nullptr;
  RealtimeParameter *lowCutOnParam = nullptr;
  RealtimeParameter *compOnParam = nullptr;
  RealtimeParameter *compInputParam = nullptr;
  RealtimeParameter *compThreshParam = nullptr;
  RealtimeParameter *compMakeupParam = nullptr;
  RealtimeParameter *compRatioParam = nullptr;
  RealtimeParameter *compAttackParam = nullptr;
  RealtimeParameter *compReleaseParam = nullptr;
  RealtimeParameter *compMixParam = nullptr;
  RealtimeParameter *compAutoMakeupParam = nullptr;
  RealtimeParameter *punchParam = nullptr;
  RealtimeParameter *phaserOnParam = nullptr;
  RealtimeParameter *phRateParam = nullptr;
  RealtimeParameter *phMixParam = nullptr;
  RealtimeParameter *phColourParam = nullptr;
  RealtimeParameter *chorusOnParam = nullptr;
  RealtimeParameter *chRateParam = nullptr;
  RealtimeParameter *chDepthParam = nullptr;
  RealtimeParameter *chMixParam = nullptr;
  RealtimeParameter *chCrossoverParam = nullptr;
  RealtimeParameter *fxParallelParam = nullptr;
  RealtimeParameter *cabTypeParam = nullptr;
  RealtimeParameter *irMixParam = nullptr;
  RealtimeParameter *masterOutParam = nullptr;
  RealtimeParameter *masterMixParam = nullptr;
  RealtimeParameter *masterOnParam = nullptr;
  RealtimeParameter *monoMakerParam = nullptr;
  RealtimeParameter *monoMakerOnParam = nullptr;
  RealtimeParameter *autoGainParam = nullptr;
  RealtimeParameter *forceMonoInputParam = nullptr;
  RealtimeParameter *tunerOnParam = nullptr;
  RealtimeParameter *mojoCrossoverParam = nullptr;
  RealtimeParameter *mojoClankParam = nullptr;
  RealtimeParameter *ampSagParam = nullptr;
  RealtimeParameter *outThicknessParam = nullptr;

private:
  void timerCallback() override { serviceControlUpdates(); applyPendingProcessingMode(); }
  std::atomic<bool> refinedSound{true};
  std::atomic<bool> requestedLive{true}, activeLive{true}, modePrepared{false};
  std::atomic<bool> transportPlaying{false};
  std::atomic<juce::uint32> lastAudioCallbackMs{0};
  std::atomic<float> processingLatencyMs{0.0f};
  std::atomic<uint64_t> selectIRRevision{0};
  std::array<RealtimeParameter,128> realtimeValues;
  RealtimeParameter* getRealtimeValue(const char*);
  juce::ValueTree snapshotState();
  void syncRealtimeValues();

  int findParameterIndexByID(const juce::String &parameterID) const;
  int findParameterIndexByID(const char *parameterID) const;
  void queueMidiParameterChange(int parameterIndex, float normalisedValue);
  void flushQueuedMidiParameterChanges();

  static constexpr size_t maxQueuedMidiParameters = 128;
  std::array<std::atomic<float>, maxQueuedMidiParameters> queuedMidiValues{};
  std::array<std::atomic<bool>, maxQueuedMidiParameters> queuedMidiDirty{};
  std::atomic<bool> queuedMidiChangesPending{false};
  // Avoid first-use thread-local allocation in host automation callbacks.
  std::atomic<juce::Thread::ThreadID> midiEchoThread{nullptr};
  std::atomic<int> midiEchoIndex{-1};
  std::atomic<float> midiEchoNative{0};

  std::atomic<int> lastEditorWidth{defaultEditorWidth};
  std::atomic<int> lastEditorHeight{defaultEditorHeight};
  std::atomic<int> genreSkin{-1};

  void processBlockInternal(juce::AudioBuffer<float>&, juce::MidiBuffer&, bool hostBypassed);
  void processAudio(juce::AudioBuffer<float>&, bool hostBypassed);
  void processAudioRange(juce::AudioBuffer<float>&, int start, int count, bool hostBypassed);
  void processMidi(const juce::MidiMessageMetadata&) noexcept;
  LatencyMix diMix, bypassMix;
  DIPhaseAlignment diPhaseAlignment;
  RealtimeParameter* diPhaseAlignParam = nullptr;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FunkyMooseAudioProcessor)
};
