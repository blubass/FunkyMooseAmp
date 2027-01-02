#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "engine/FactoryPresets.h"
#include <cmath>

namespace {
juce::File getFunkyMooseAppDataFolder() {
  auto appData = juce::File::getSpecialLocation(
      juce::File::userApplicationDataDirectory);

#if JUCE_MAC
  appData = appData.getChildFile("Application Support");
#endif

  return appData.getChildFile("FunkyMooseAmp");
}

bool stateHasParameter(const juce::ValueTree &state,
                       const juce::String &parameterID) {
  for (const auto &child : state)
    if (child.getProperty("id").toString() == parameterID)
      return true;

  return false;
}
} // namespace

//==============================================================================
FunkyMooseAudioProcessor::FunkyMooseAudioProcessor()
    : juce::AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParams()) {

  // Realtime-safe MIDI map init
  for (auto &v : ccToParamIndex)
    v.store(-1);
  for (auto &v : queuedMidiValues)
    v.store(0.0f, std::memory_order_relaxed);
  for (auto &v : queuedMidiDirty)
    v.store(false, std::memory_order_relaxed);

  parameters.clear();
  parameterIDs.clear();
  parameters.reserve(this->getParameters().size());
  parameterIDs.reserve(this->getParameters().size());

  for (auto *p : this->getParameters()) {
    if (auto *rp = dynamic_cast<juce::RangedAudioParameter *>(p)) {
      parameters.push_back(rp);

      if (auto *withID = dynamic_cast<juce::AudioProcessorParameterWithID *>(p))
        parameterIDs.push_back(withID->paramID);
      else
        parameterIDs.push_back(p->getName(64));
    }
  }
  jassert(parameters.size() <= realtimeValues.size());
  for (size_t i=0;i<parameterIDs.size();++i) {
    realtimeValues[i].host.store(apvts.getRawParameterValue(parameterIDs[i])->load());
    parameters[i]->addListener(this);
  }
  dspChain.getCabSim().setIRSource(irLoader);
  loadPreset("Default");
  loadMidiMap();
  startTimerHz(20);
}

bool FunkyMooseAudioProcessor::applyPendingProcessingMode() {
  jassert(juce::MessageManager::getInstanceWithoutCreating() != nullptr
      && juce::MessageManager::getInstanceWithoutCreating()->isThisTheMessageThread());
  if (!modePrepared.load() || !isModeChangePending()) return false;
  // The host may stop calling processBlock when transport stops. A stale
  // playing flag must not leave the UI pending forever after rendering stops.
  const auto callbackRecent = [this] {
    return juce::Time::getMillisecondCounter() - lastAudioCallbackMs.load() < 500;
  };
  if (transportPlaying.load() && callbackRecent()) return false;

  // JUCE's VST3/AU/Standalone wrappers take this lock around processBlock.
  // This is a deliberate stopped-transport reconfiguration on the message
  // thread. No callback allocates, posts a mode message or changes latency.
  int latency = 0;
  {
    const juce::ScopedLock lock(getCallbackLock());
    if (!modePrepared.load() || (transportPlaying.load() && callbackRecent())) return false;
    const bool wasSuspended = isSuspended();
    suspendProcessing(true);
    const bool live = requestedLive.load();
    dspChain.getOctEnv().setLiveMode(live);
    dspChain.getOctEnv().reset();
    latency = (int)std::lround(dspChain.getLatency());
    diMix.prepare(mState.spec, latency);
    diPhaseAlignment.prepare(mState.spec);
    bypassMix.prepare(mState.spec, latency);
    activeLive.store(live);
    processingLatencyMs.store((float)(1000.0 * latency / mState.spec.sampleRate));
    suspendProcessing(wasSuspended);
  }
  // This synchronously calls host listeners. Cubase may wait for its audio
  // callback when rebuilding PDC; that callback must be able to acquire the
  // JUCE wrapper's callback lock. Publish the ready state and release the lock
  // before notifying, otherwise the message and audio threads can deadlock.
  setLatencySamples(latency);
  return true;
}

FunkyMooseAudioProcessor::~FunkyMooseAudioProcessor() {
  stopTimer();
  for(auto* parameter:parameters)parameter->removeListener(this);
}
RealtimeParameter* FunkyMooseAudioProcessor::getRealtimeValue(const char* id) {
  const int index=findParameterIndexByID(id);jassert(index>=0);
  return index>=0?&realtimeValues[(size_t)index]:nullptr;
}
void FunkyMooseAudioProcessor::requestCustomIR(const juce::String& path,bool select) {
  const auto revision=irLoader.request(path); selectIRRevision.store(select?revision:0);
}
void FunkyMooseAudioProcessor::syncRealtimeValues() {
  for(size_t i=0;i<parameterIDs.size();++i) {
    const float value=parameters[i]->convertFrom0to1(parameters[i]->getValue());
    if(apvts.getRawParameterValue(parameterIDs[i])->load()!=value)
      parameters[i]->setValueNotifyingHost(parameters[i]->getValue());
    realtimeValues[i].host.store(value);
    realtimeValues[i].overridden.store(false);queuedMidiDirty[i].store(false);
  }
}
juce::ValueTree FunkyMooseAudioProcessor::snapshotState() {
  auto state=apvts.copyState();
  for(auto child:state) {
    const int index=findParameterIndexByID(child.getProperty("id").toString());
    if(index>=0)child.setProperty("value",realtimeValues[(size_t)index].load(),nullptr);
  }
  return state;
}

juce::AudioProcessorEditor *FunkyMooseAudioProcessor::createEditor() {
  return new FunkyMooseAudioProcessorEditor(*this);
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
FunkyMooseAudioProcessor::createParams() {
  using APF = juce::AudioParameterFloat;
  using APB = juce::AudioParameterBool;
  using APC = juce::AudioParameterChoice;

  std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

  // GLOBAL
  p.push_back(std::make_unique<APB>("bypass", "Hard Bypass", false));
  p.push_back(std::make_unique<APB>("autoGate", "Auto Gate", true));
  p.push_back(std::make_unique<APB>("tunerOn", "Tuner", false));
  p.push_back(std::make_unique<APB>(
      "forceMonoInput", "Force Mono Input (Standalone Mode)", true));

  // AMP
  p.push_back(std::make_unique<APB>("ampOn", "Amp On", true));
  p.push_back(std::make_unique<APF>(
      "ampGain", "Gain", juce::NormalisableRange<float>(-24.0f, 24.0f), -6.0f));
  p.push_back(std::make_unique<APF>(
      "ampBass", "Bass", juce::NormalisableRange<float>(-18.0f, 18.0f), 0.0f));
  p.push_back(std::make_unique<APF>(
      "ampMid", "Mid", juce::NormalisableRange<float>(-18.0f, 18.0f), 0.0f));
  p.push_back(std::make_unique<APF>(
      "ampTreble", "Treble", juce::NormalisableRange<float>(-18.0f, 18.0f),
      0.0f));
  p.push_back(std::make_unique<APF>(
      "ampVolume", "Volume", juce::NormalisableRange<float>(-24.0f, 6.0f),
      3.0f));
  p.push_back(std::make_unique<APB>("slap", "Slap 8k", false));
  p.push_back(std::make_unique<APB>("tubeOn", "Tube Saturation", false));
  p.push_back(std::make_unique<APB>("lowCutOn", "Low Cut 40Hz", false));
  p.push_back(std::make_unique<APB>("ampAutoGain", "Amp Auto Gain", false));

  // COMPRESSOR
  p.push_back(std::make_unique<APB>("compOn", "Comp On", false));
  p.push_back(std::make_unique<APF>(
      "compInput", "Comp Input", juce::NormalisableRange<float>(-24.0f, 24.0f),
      0.0f));
  p.push_back(std::make_unique<APF>(
      "compThresh", "Comp Thresh", juce::NormalisableRange<float>(-60.0f, 0.0f),
      -18.0f));
  p.push_back(std::make_unique<APF>("compMakeup", "Comp Makeup",
                                    juce::NormalisableRange<float>(0.0f, 24.0f),
                                    2.0f));
  p.push_back(std::make_unique<APC>(
      "compRatio", "Ratio", juce::StringArray{"4:1", "8:1", "12:1", "20:1"},
      0));
  p.push_back(std::make_unique<APF>("compAttack", "Comp Attack",
                                    juce::NormalisableRange<float>(1.0f, 50.0f),
                                    10.0f));
  p.push_back(std::make_unique<APF>(
      "compRelease", "Comp Release",
      juce::NormalisableRange<float>(50.0f, 500.0f), 120.0f));
  p.push_back(std::make_unique<APB>("punch", "Punch", false));
  p.push_back(
      std::make_unique<APB>("compAutoMakeup", "Comp Auto Makeup", false));
  p.push_back(std::make_unique<APF>(
      "compMix", "Comp Mix", juce::NormalisableRange<float>(0.0f, 100.0f),
      100.0f));

  // FX (1x4 bottom)
  p.push_back(std::make_unique<APB>("octOn", "Octaver On", false));
  p.push_back(std::make_unique<APF>(
      "oct1", "Octave 1", juce::NormalisableRange<float>(0.0f, 100.0f), 40.0f));
  p.push_back(std::make_unique<APF>(
      "oct2", "Octave 2", juce::NormalisableRange<float>(0.0f, 100.0f), 40.0f));
  p.push_back(std::make_unique<APF>(
      "octMix", "Oct Mix", juce::NormalisableRange<float>(0.0f, 100.0f), 0.0f));

  p.push_back(std::make_unique<APB>("envOn", "Envelope On", false));
  p.push_back(std::make_unique<APF>("envAttack", "Attack",
                                    juce::NormalisableRange<float>(0.0f, 1.0f),
                                    0.25f));
  p.push_back(std::make_unique<APF>(
      "envDecay", "Decay", juce::NormalisableRange<float>(0.0f, 1.0f), 0.35f));
  p.push_back(std::make_unique<APF>(
      "envRange", "Range", juce::NormalisableRange<float>(0.0f, 100.0f), 0.0f));

  p.push_back(std::make_unique<APB>("phaserOn", "Phaser On", false));
  p.push_back(std::make_unique<APF>(
      "phRate", "Rate", juce::NormalisableRange<float>(0.0f, 1.0f), 0.45f));
  p.push_back(std::make_unique<APF>(
      "phColour", "Colour", juce::NormalisableRange<float>(0.0f, 1.0f), 0.55f));
  p.push_back(std::make_unique<APF>(
      "phMix", "Ph Mix", juce::NormalisableRange<float>(0.0f, 100.0f), 0.0f));

  p.push_back(std::make_unique<APB>("chorusOn", "Chorus On", false));
  p.push_back(std::make_unique<APF>(
      "chRate", "Rate", juce::NormalisableRange<float>(0.0f, 1.0f), 0.35f));
  p.push_back(std::make_unique<APF>(
      "chDepth", "Depth", juce::NormalisableRange<float>(0.0f, 1.0f), 0.55f));
  p.push_back(std::make_unique<APF>(
      "chMix", "Ch Mix", juce::NormalisableRange<float>(0.0f, 100.0f), 0.0f));
  p.push_back(std::make_unique<APF>(
      "chCrossover", "Ch Xover",
      juce::NormalisableRange<float>(80.0f, 800.0f, 1.0f, 0.45f), 180.0f));
  p.push_back(std::make_unique<APB>("fxParallel", "Parallel FX", false));

  // MASTER
  p.push_back(std::make_unique<APB>("masterOn", "Master On", true));
  p.push_back(std::make_unique<APF>(
      "masterOut", "Output", juce::NormalisableRange<float>(-60.0f, 6.0f),
      0.0f));
  p.push_back(std::make_unique<APC>(
      "cabType", "Cabinet",
      juce::StringArray{"OFF", "4x10", "1x15", "CUSTOM IR"}, 1));
  p.push_back(std::make_unique<APF>(
      "irMix", "IR Mix", juce::NormalisableRange<float>(0.0f, 100.0f), 100.0f));
  p.push_back(std::make_unique<APF>(
      "masterMix", "Mix", juce::NormalisableRange<float>(0.0f, 100.0f),
      100.0f));
  p.push_back(std::make_unique<APC>(
      "skin", "Skin",
      juce::StringArray{"Classic", "Midnight", "Vintage", "Electric", "Used Up",
                        "Bloody", "Orange", "Ampeg", "Toxic", "CyberMoose",
                        "IceMoose", "DesertMoose"},
      0));

  p.push_back(std::make_unique<APB>("autoGain", "Auto Gain", false));
  p.push_back(std::make_unique<APF>(
      "monoMaker", "Mono Maker", juce::NormalisableRange<float>(20.0f, 400.0f),
      20.0f));
  p.push_back(std::make_unique<APB>("monoMakerOn", "Mono Maker On/Off", true));
  
  // MOJO (Advanced)
  p.push_back(std::make_unique<APF>("mojoCrossover", "Mojo Crossover", 
                                    juce::NormalisableRange<float>(80.0f, 400.0f, 1.0f, 0.5f), 180.0f));
  p.push_back(std::make_unique<APF>("mojoClank", "Mojo Clank", 
                                    juce::NormalisableRange<float>(800.0f, 4000.0f, 1.0f, 0.5f), 2400.0f));
  p.push_back(std::make_unique<APF>("ampSag", "Sag", 
                                    juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f, 1.0f), 40.0f));
  p.push_back(std::make_unique<APF>("outThickness", "Thickness", 
                                    juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f, 1.0f), 20.0f));

  // Append only: existing host parameter indices and factory mappings stay put.
  p.push_back(std::make_unique<APB>("diPhaseAlign", "DI Phase Alignment", true));

  return {p.begin(), p.end()};
}

//==============================================================================
void FunkyMooseAudioProcessor::prepareToPlay(double sampleRate,
                                             int samplesPerBlock) {
  const juce::ScopedLock lock(getCallbackLock());
  modePrepared.store(false);
  mState.prepared = false;
  sampleRate = std::isfinite(sampleRate)&&sampleRate>=8000.0&&sampleRate<=384000.0 ? sampleRate : 44100.0;
  samplesPerBlock = juce::jmax(1, samplesPerBlock);
  mState.spec.sampleRate = sampleRate;
  mState.spec.maximumBlockSize = (juce::uint32)juce::jmax(1, samplesPerBlock);
  mState.spec.numChannels = (juce::uint32)juce::jmax(
      1, juce::jmax(getTotalNumInputChannels(), getTotalNumOutputChannels()));

  // Pre-allocate tuner scratch buffer (no allocations in audio thread)
  tunerScratchMono.setSize(1, samplesPerBlock, false, false, true);
  // Cache Parameters for high-performance retrieval
  bypassParam = getRealtimeValue("bypass");
  autoGateParam = getRealtimeValue("autoGate");
  octOnParam = getRealtimeValue("octOn");
  oct1Param = getRealtimeValue("oct1");
  oct2Param = getRealtimeValue("oct2");
  octMixParam = getRealtimeValue("octMix");
  envOnParam = getRealtimeValue("envOn");
  envAttackParam = getRealtimeValue("envAttack");
  envDecayParam = getRealtimeValue("envDecay");
  envRangeParam = getRealtimeValue("envRange");
  ampOnParam = getRealtimeValue("ampOn");
  tubeOnParam = getRealtimeValue("tubeOn");
  slapParam = getRealtimeValue("slap");
  ampBassParam = getRealtimeValue("ampBass");
  ampMidParam = getRealtimeValue("ampMid");
  ampTrebleParam = getRealtimeValue("ampTreble");
  ampVolumeParam = getRealtimeValue("ampVolume");
  ampGainParam = getRealtimeValue("ampGain");
  ampAutoGainParam = getRealtimeValue("ampAutoGain");
  lowCutOnParam = getRealtimeValue("lowCutOn");
  masterOnParam = getRealtimeValue("masterOn");
  compOnParam = getRealtimeValue("compOn");
  compInputParam = getRealtimeValue("compInput");
  compThreshParam = getRealtimeValue("compThresh");
  compMakeupParam = getRealtimeValue("compMakeup");
  compRatioParam = getRealtimeValue("compRatio");
  compAttackParam = getRealtimeValue("compAttack");
  compReleaseParam = getRealtimeValue("compRelease");
  compMixParam = getRealtimeValue("compMix");
  compAutoMakeupParam = getRealtimeValue("compAutoMakeup");
  punchParam = getRealtimeValue("punch");
  phaserOnParam = getRealtimeValue("phaserOn");
  phRateParam = getRealtimeValue("phRate");
  phMixParam = getRealtimeValue("phMix");
  phColourParam = getRealtimeValue("phColour");
  chorusOnParam = getRealtimeValue("chorusOn");
  chRateParam = getRealtimeValue("chRate");
  chDepthParam = getRealtimeValue("chDepth");
  chMixParam = getRealtimeValue("chMix");
  chCrossoverParam = getRealtimeValue("chCrossover");
  fxParallelParam = getRealtimeValue("fxParallel");
  cabTypeParam = getRealtimeValue("cabType");
  irMixParam = getRealtimeValue("irMix");
  masterOutParam = getRealtimeValue("masterOut");
  masterMixParam = getRealtimeValue("masterMix");
  monoMakerParam = getRealtimeValue("monoMaker");
  monoMakerOnParam = getRealtimeValue("monoMakerOn");
  autoGainParam = getRealtimeValue("autoGain");
  forceMonoInputParam = getRealtimeValue("forceMonoInput");
  tunerOnParam = getRealtimeValue("tunerOn");
  mojoCrossoverParam = getRealtimeValue("mojoCrossover");
  mojoClankParam = getRealtimeValue("mojoClank");
  ampSagParam = getRealtimeValue("ampSag");
  outThicknessParam = getRealtimeValue("outThickness");
  diPhaseAlignParam = getRealtimeValue("diPhaseAlign");

  dspChain.getOutputGain().setModernProcessing(refinedSound.load());
  dspChain.getOutputGain().setGainDecibels(masterOutParam->load());
  // Initial presets must define the starting states, not trigger bypass fades
  // from a module's C++ defaults on the first audio callback.
  dspChain.getCompressor().setCompOn(compOnParam->load() > 0.5f);
  dspChain.getAmpTone().setModernProcessing(refinedSound.load());
  dspChain.getAmpTone().setAmpOn(ampOnParam->load() > 0.5f);
  dspChain.getAmpTone().setTubeOn(tubeOnParam->load() > 0.5f);
  dspChain.getOctEnv().setOctaveOn(octOnParam->load() > 0.5f);
  dspChain.getOctEnv().setEnvelopeOn(envOnParam->load() > 0.5f);
  dspChain.getModFX().setPhaserOn(phaserOnParam->load() > 0.5f);
  dspChain.getModFX().setChorusOn(chorusOnParam->load() > 0.5f);
  const bool live = requestedLive.load();
  dspChain.getOctEnv().setLiveMode(live);
  irLoader.configure(mState.spec);
  dspChain.prepare(mState.spec);

  const int latency = (int)std::lround(dspChain.getLatency());
  diMix.prepare(mState.spec, latency);
  diPhaseAlignment.prepare(mState.spec);
  bypassMix.prepare(mState.spec, latency);

  // Report Latency (Oversampling)
  setLatencySamples((int)std::round(dspChain.getLatency()));

  // The low-cut wrapper owns its fixed coefficients and smooth bypass.

  mState.prepared = true;

  tunerAnalyzer.stop();
  tunerFifo.prepare(1, 16384);
  tunerAnalyzer.prepare(sampleRate);
  tunerMuteSmoothed.reset(sampleRate, 0.05); // 50ms fade
  tunerMuteSmoothed.setCurrentAndTargetValue(1.0f);
  activeLive.store(live);
  processingLatencyMs.store((float)(1000.0 * latency / sampleRate));
  modePrepared.store(true);
}

bool FunkyMooseAudioProcessor::isBusesLayoutSupported(
    const BusesLayout &layouts) const {
  const auto in = layouts.getMainInputChannelSet();
  const auto out = layouts.getMainOutputChannelSet();

  // Standalone: Allow disabled input or output (very flexible)
  if (wrapperType == juce::AudioProcessor::wrapperType_Standalone) {
    // Only reject if OUTPUT is disabled (we need somewhere to send audio!)
    if (out.isDisabled())
      return false;
    // Input can be disabled (e.g., output-only mode or input not configured)
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && (in.isDisabled() || in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
  }

  // Plugin mode: Both buses must be enabled
  if (in.isDisabled() || out.isDisabled())
    return false;

  // Plugin formats are intentionally limited to bass-amp use cases.
  const bool inputIsMonoOrStereo =
      in == juce::AudioChannelSet::mono() ||
      in == juce::AudioChannelSet::stereo();
  const bool outputIsMonoOrStereo =
      out == juce::AudioChannelSet::mono() ||
      out == juce::AudioChannelSet::stereo();

  return inputIsMonoOrStereo && outputIsMonoOrStereo;
}

void FunkyMooseAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midiMessages) {
  processBlockInternal(buffer, midiMessages, false);
}

void FunkyMooseAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer,
                                                    juce::MidiBuffer& midiMessages) {
  processBlockInternal(buffer, midiMessages, true);
}

void FunkyMooseAudioProcessor::processAudioRange(juce::AudioBuffer<float>& buffer,
    int start, int count, bool bypassed) {
  while (count > 0) {
    const int size=std::min(count,(int)mState.spec.maximumBlockSize);
    juce::AudioBuffer<float> part(buffer.getArrayOfWritePointers(),buffer.getNumChannels(),start,size);
    processAudio(part,bypassed); start+=size; count-=size;
  }
}

void FunkyMooseAudioProcessor::processBlockInternal(juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages, bool hostBypassed) {
  juce::ScopedNoDenormals noDenormals;
  const auto started=juce::Time::getHighResolutionTicks();
  bool playing=false;
  if(auto* head=getPlayHead()) if(auto pos=head->getPosition()) playing=pos->getIsPlaying()||pos->getIsRecording();
  transportPlaying.store(playing);
  lastAudioCallbackMs.store(juce::Time::getMillisecondCounter());
  if (!mState.prepared || buffer.getNumChannels()>(int)mState.spec.numChannels) { buffer.clear();return; }
  if(buffer.getNumChannels()==0)return;
  int offset=0;
  for(const auto event:midiMessages) {
    if(event.numBytes<1)continue;
    const auto kind=event.data[0]&0xf0;
    if(!((kind==0xb0||kind==0x90||kind==0x80)&&event.numBytes==3)
       && !(kind==0xc0&&event.numBytes==2))continue;
    const int position=juce::jlimit(offset,buffer.getNumSamples(),event.samplePosition);
    processAudioRange(buffer,offset,position-offset,hostBypassed);offset=position;
    processMidi(event);
  }
  processAudioRange(buffer,offset,buffer.getNumSamples()-offset,hostBypassed);
  if(buffer.getNumSamples()>0) {
    const double elapsed=juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks()-started);
    const float usage=(float)(elapsed*mState.spec.sampleRate/buffer.getNumSamples());
    cpuUsage.store(cpuUsage.load(std::memory_order_relaxed)*.98f+usage*.02f,std::memory_order_relaxed);
  }
}

void FunkyMooseAudioProcessor::processMidi(const juce::MidiMessageMetadata& event) noexcept {
  const int kind=event.data[0]&0xf0, number=event.data[1];
  if(number>127 || (event.numBytes==3 && event.data[2]>127))return;
  midiActivity.store(1,std::memory_order_relaxed);
  if(kind==0xb0) {
    lastMidiType.store(2);lastMidiNumber.store(number);
    const float value=event.data[2]/127.f;
    if(const int learned=learningParamIndex.exchange(-1);learned>=0) {
      ccToParamIndex[(size_t)number].store(learned);learnedCC.store(number);midiMapDirty.store(true);
    }
    const int mapped=ccToParamIndex[(size_t)number].load();
    if(mapped>=0 && mapped<(int)parameters.size())queueMidiParameterChange(mapped,value);
    else handleAkaiMpkMiniMapping(number,value);
  } else if(kind==0x90||kind==0x80) {
    lastMidiType.store(1);lastMidiNumber.store(number);
    if(kind==0x90 && event.data[2]!=0) {
      // Fixed three-byte copy uses MidiMessage's inline storage, never malloc.
      handleAkaiMpkMiniToggles(juce::MidiMessage(event.data,event.numBytes),number);
    }
  }
}

void FunkyMooseAudioProcessor::processAudio(juce::AudioBuffer<float>& buffer, bool hostBypassed) {
  const int totalIns=getTotalNumInputChannels(),totalOuts=getTotalNumOutputChannels();
  const int bufferChannels=buffer.getNumChannels(),numSamples=buffer.getNumSamples();
  if (totalIns == 0) buffer.clear();
  // Reject invalid host samples before they can poison persistent filter state.
  for (int ch = 0; ch < bufferChannels; ++ch)
    for (int i = 0; i < numSamples; ++i)
      if (!std::isfinite(buffer.getSample(ch, i))) buffer.setSample(ch, i, 0.f);

  // 1. Mono-to-Stereo and Standalone Summing
  // We want to ensure that no matter what, we have a signal in both L and R if
  // possible.
  if (wrapperType == juce::AudioProcessor::wrapperType_Standalone) {
    const bool forceMono = (forceMonoInputParam != nullptr) &&
                           (forceMonoInputParam->load() > 0.5f);

    if (forceMono && totalIns >= 1 && bufferChannels >= 1) {
      // Standalone Summing: scan all reported hardware inputs.
      // If signal appears on channels 3/4, sum it into the main pair.
      for (int ch = 0; ch < totalIns; ++ch) {
        if (ch >= 2 && ch < bufferChannels &&
            buffer.getMagnitude(ch, 0, numSamples) > 0.0001f) {
          buffer.addFrom(0, 0, buffer, ch, 0, numSamples, 0.5f);
          buffer.addFrom(1, 0, buffer, ch, 0, numSamples, 0.5f);
        }
      }

      float lMag = buffer.getMagnitude(0, 0, numSamples);
      float rMag = (bufferChannels > 1) ? buffer.getMagnitude(1, 0, numSamples) : 0.0f;

      if (lMag < 0.001f && rMag > 0.001f && bufferChannels >= 2) {
        buffer.copyFrom(0, 0, buffer, 1, 0, numSamples);
      }

      if (bufferChannels >= 2) {
        if (buffer.getMagnitude(0, 0, numSamples) > 0.0001f)
          buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);
        else
          buffer.clear(1, 0, numSamples);
      }
    }
  } else {
    // Normal Plugin Behavior (VST3/AU)
    if (totalIns == 1 && bufferChannels >= 2) {
      buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);
    }
  }

  // 2. Clear channels that are not part of the audible output pair.
  const int channelsToKeep =
      juce::jmin(bufferChannels, juce::jmax(totalOuts, 2));
  for (int ch = channelsToKeep; ch < bufferChannels; ++ch) {
    buffer.clear(ch, 0, numSamples);
  }

  const bool tunerOn =
      (tunerOnParam != nullptr) ? (tunerOnParam->load() > 0.5f) : false;
  tunerIsOn.store(tunerOn, std::memory_order_relaxed);

  // Tuner Tap (Pre-Gate/Amp)
  if (tunerOn) {
    const int n = buffer.getNumSamples();
    if (n > 0 && n <= tunerScratchMono.getNumSamples()) {
      auto *m = tunerScratchMono.getWritePointer(0);
      auto *L = buffer.getReadPointer(0);
      auto *R =
          (buffer.getNumChannels() > 1) ? buffer.getReadPointer(1) : nullptr;

      if (R) {
        for (int i = 0; i < n; ++i)
          m[i] = L[i] * 0.5f + R[i] * 0.5f;
      } else {
        std::copy(L, L + n, m);
      }

      tunerFifo.push(m, n);
    }
  }

  const bool active = !hostBypassed && !(bypassParam && bypassParam->load() > 0.5f)
      && !(masterOnParam && masterOnParam->load() < 0.5f);

  // ===== UPDATE PARAMETERS =====

  // 1. Octaver / Env
  {
    auto &octEnv = dspChain.getOctEnv();
    octEnv.setVoiceSleepEnabled(refinedSound.load());
    const bool octOn = octOnParam->load() > 0.5f;
    const bool envOn = envOnParam->load() > 0.5f;

    octEnv.setOctaveOn(octOn);
    octEnv.setEnvelopeOn(envOn);

    octEnv.setOctave1(oct1Param->load() / 100.0f);
    octEnv.setOctave2(oct2Param->load() / 100.0f);
    octEnv.setOctaveMix(octMixParam->load() / 100.0f);
    octEnv.setEnvAttack(envAttackParam->load());
    octEnv.setEnvDecay(envDecayParam->load());
    octEnv.setEnvRange(envRangeParam->load() / 100.0f);
  }

  // 1.5 Smart Gate
  {
    const bool gateOn = autoGateParam->load() > 0.5f;
    dspChain.setBypassed<1>(!gateOn);
    dspChain.getSmartGate().setEnabled(gateOn);
  }

  // 2. Input Gain (Drive) + Comp Input
  {
    float compInDb = compInputParam->load();
    dspChain.getInputGain().setGainDecibels(compInDb);
  }

  // 3. Amp / Tone
  {
    auto &amp = dspChain.getAmpTone();
    amp.setModernProcessing(refinedSound.load());
    amp.setAmpOn(ampOnParam->load() > 0.5f);
    amp.setTubeOn(tubeOnParam->load() > 0.5f);
    amp.setSlapOn(slapParam->load() > 0.5f);
    
    if (ampSagParam)
        amp.setSagAmount(ampSagParam->load() / 100.0f * 0.4f); // 0.0 to 0.4 range

    amp.setHarshDipEnabled(false);
    amp.setBassDb(ampBassParam->load());
    amp.setMidDb(ampMidParam->load());
    amp.setTrebleDb(ampTrebleParam->load());

    // LowCut
    const bool lcOn = lowCutOnParam->load() > 0.5f;
    dspChain.getLowCut().setEnabled(lcOn);

    // Auto-Gain
    amp.setAutoGain(ampAutoGainParam->load() > 0.5f);

    // Amp Gain and Volume
    amp.setInputGainDb(ampGainParam->load());
    amp.setVolumeDb(ampVolumeParam->load());
  }

  // 4. Compressor
  {
    auto &comp = dspChain.getCompressor();
    const bool compOn = compOnParam->load() > 0.5f;


    comp.setCompOn(compOn);
    comp.setThresholdDb(compThreshParam->load());
    comp.setRatioIndex((int)compRatioParam->load());
    comp.setAttackMs(compAttackParam->load());
    comp.setReleaseMs(compReleaseParam->load());
    comp.setMakeupGainDb(compMakeupParam->load());
    comp.setMix(compMixParam->load() / 100.0f);
    comp.setAutoMakeup(compAutoMakeupParam->load() > 0.5f);

    const bool punch = punchParam->load() > 0.5f;
    comp.setPunch(punch);
    punchEnabledForUI.store(punch);
  }

  // 5. ModFX
  {
    auto &mod = dspChain.getModFX();
    mod.setModernProcessing(refinedSound.load());
    const bool phOn = phaserOnParam->load() > 0.5f;
    const bool chOn = chorusOnParam->load() > 0.5f;

    mod.setPhaserOn(phOn);
    mod.setPhaserRate(phRateParam->load());
    mod.setPhaserMix(phMixParam->load() / 100.0f);
    mod.setPhaserColour(phColourParam->load());

    mod.setChorusOn(chOn);
    mod.setChorusRate(chRateParam->load());
    mod.setChorusDepth(chDepthParam->load());
    mod.setChorusMix(chMixParam->load() / 100.0f);
    mod.setChorusCrossover(chCrossoverParam->load());

    mod.setParallel(fxParallelParam->load() > 0.5f);
  }

  // 6. Mojo
  {
    auto &mojo = dspChain.getMojo();
    mojo.setModernProcessing(refinedSound.load());
    const bool mojoTargetActive =
        (ampOnParam->load() > 0.5f) && (tubeOnParam->load() > 0.5f);

    mojo.setEnabled(mojoTargetActive);
    
    if (mojoTargetActive) {
      float g01 = (ampGainParam->load() + compInputParam->load()) / 24.0f;
      mojo.setMojoDrive01(juce::jlimit(0.0f, 1.0f, 0.20f + 0.80f * g01));
      
      if (mojoCrossoverParam) mojo.setCrossoverFreq(mojoCrossoverParam->load());
      if (mojoClankParam) mojo.setClankFreq(mojoClankParam->load());
    }
  }

  // 7. CabSim
  {
    auto &cab = dspChain.getCabSim();
    cab.setCabType((int)cabTypeParam->load());
    cab.setMix(irMixParam->load() / 100.0f);
  }

  // 8. Output Gain + Master Mix
  {
    auto &out = dspChain.getOutputGain();
    out.setModernProcessing(refinedSound.load());
    bool autoG = autoGainParam->load() > 0.5f;
    if (autoG != lastAutoGainState) {
      out.resetAutoGainComp(); // Reset to 1.0 on toggle
      lastAutoGainState = autoG;
    }
    out.setAutoGain(autoG);
    out.setGainDecibels(masterOutParam->load());
    out.setSafetyClipThreshold(0.99f);

    out.setMonoMakerFreq(monoMakerParam->load());
    out.setMonoMakerEnabled(monoMakerOnParam->load() > 0.5f);
    if (outThicknessParam)
        out.setThickness(1.0f + (outThicknessParam->load() / 100.0f) * 0.4f); // 1.0 to 1.4 range
  }

  // ===== PROCESS =====
  juce::dsp::AudioBlock<float> block(buffer);
  juce::dsp::ProcessContextReplacing<float> ctx(block);

  diMix.setMix(masterMixParam->load() / 100.0f);
  bypassMix.setMix(active ? 1.0f : 0.0f);
  diMix.capture(block);
  bypassMix.capture(block);

  dspChain.getOutputGain().captureReference(diMix.delayedReference(block.getNumSamples(),block.getNumChannels()));
  // Keep the DI/bypass original; bound only the nonlinear wet chain against
  // finite but unphysical host input that would otherwise overflow its filters.
  for (size_t ch = 0; ch < block.getNumChannels(); ++ch)
    for (size_t i = 0; i < block.getNumSamples(); ++i)
      block.setSample(ch, (int)i, juce::jlimit(-16.f, 16.f, block.getSample(ch, (int)i)));
  dspChain.process(ctx);

  // DI and processed audio have the same fixed algorithmic latency. The
  // master and final peak guard control their sum, including at 0% wet.
  diPhaseAlignment.configure(refinedSound.load() && diPhaseAlignParam->load() > 0.5f,
      ampOnParam->load() > 0.5f, tubeOnParam->load() > 0.5f,
      lowCutOnParam->load() > 0.5f, (int)cabTypeParam->load(), irMixParam->load() / 100.0f);
  diMix.blendTransformed(block,
      [this](float amount) { diPhaseAlignment.beginSample(amount); },
      [this](size_t channel, float dry) { return diPhaseAlignment.process(channel, dry); });
  dspChain.getOutputGain().processMaster(ctx);
  // Bypass is the delayed original input, with a 20ms transition. Keep the
  // processing history warm so re-enabling does not replay stale tails.
  bypassMix.blend(block);

  // Tuner is visual only (no mute)
}

//==============================================================================
void FunkyMooseAudioProcessor::getStateInformation(
    juce::MemoryBlock &destData) {
  auto state = snapshotState();
  state.setProperty("version", projectVersion, nullptr);
  state.setProperty("liveMode", requestedLive.load(), nullptr);
  state.setProperty("processingRevision", refinedSound.load()?2:1, nullptr);
  state.setProperty("editorGenreSkin", getGenreSkin(), nullptr);
  state.setProperty("customIrPath", getCustomIRPath(), nullptr);
  state.setProperty("editorWidth",
                    lastEditorWidth.load(std::memory_order_relaxed), nullptr);
  state.setProperty("editorHeight",
                    lastEditorHeight.load(std::memory_order_relaxed), nullptr);
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  copyXmlToBinary(*xml, destData);
}

void FunkyMooseAudioProcessor::setStateInformation(const void *data,
                                                   int sizeInBytes) {
  std::unique_ptr<juce::XmlElement> xmlState(
      getXmlFromBinary(data, sizeInBytes));
  if (xmlState.get() != nullptr) {
    if (xmlState->hasTagName(apvts.state.getType())) {
      auto vt = juce::ValueTree::fromXml(*xmlState);
      // Old sessions keep their Studio sound and timing. New instances start
      // in Live; factory sound presets deliberately do not change this setting.
      requestedLive.store((bool)vt.getProperty("liveMode", false));
      refinedSound.store((int)vt.getProperty("processingRevision",1)>=2);
      juce::ignoreUnused(vt.getProperty("version", 0));
      const bool needsChorusCrossoverMigration =
          !stateHasParameter(vt, "chCrossover");
      const bool needsDIPhaseMigration = !stateHasParameter(vt, "diPhaseAlign");

      setLastEditorSize((int)vt.getProperty("editorWidth", defaultEditorWidth),
                        (int)vt.getProperty("editorHeight",
                                            defaultEditorHeight));

      juce::String irPath = vt.getProperty("customIrPath", "");
      if (irPath.isNotEmpty()) {
        requestCustomIR(irPath);
      } else {
        clearCustomIR();
      }

      apvts.replaceState(vt);
      syncRealtimeValues();
      // Earlier saved mixes retain their exact prior DI semantics until the
      // user explicitly enables PHASE. Newly created instances default to on.
      if (needsDIPhaseMigration)
        if (auto* p = apvts.getParameter("diPhaseAlign")) p->setValueNotifyingHost(0.0f);
      setGenreSkin((int)vt.getProperty("editorGenreSkin", -1));

      if (needsChorusCrossoverMigration) {
        if (auto *p = apvts.getParameter("chCrossover"))
          p->setValueNotifyingHost(p->convertTo0to1(180.0f));
      }

      // Validation: Ensure all parameters are within their legal range
      for (auto* param : getParameters()) {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(param)) {
          float currentVal = rp->getValue();
          if (!std::isfinite(currentVal))
            rp->setValueNotifyingHost(rp->getDefaultValue());
        }
      }
    }
  }
}

juce::File FunkyMooseAudioProcessor::getPresetsFolder() {
  juce::File folder = getFunkyMooseAppDataFolder().getChildFile("Presets");
  if (!folder.exists())
    folder.createDirectory();
  return folder;
}

void FunkyMooseAudioProcessor::loadPreset(const juce::String &presetName) {
  currentPresetName = presetName;
  for(size_t i=0;i<parameters.size();++i) {
    realtimeValues[i].host.store(parameters[i]->convertFrom0to1(parameters[i]->getDefaultValue()));
    realtimeValues[i].overridden.store(false);queuedMidiDirty[i].store(false);
  }
  clearCustomIR();

  for (auto &p : getParameters())
    if (auto *rp = dynamic_cast<juce::RangedAudioParameter *>(p))
      rp->setValueNotifyingHost(rp->getDefaultValue());

  auto setVal = [&](const juce::String &id, float val) {
    if (auto *p = apvts.getParameter(id))
      p->setValueNotifyingHost(p->convertTo0to1(val));
  };
  for(const auto& preset:FactoryPresets::all) {
    if(presetName==preset.name) {
      for(size_t i=0;i<preset.count;++i)setVal(preset.values[i].id,(float)preset.values[i].value);
      return;
    }
  }

  auto file = getPresetsFolder().getChildFile(presetName + ".xml");
  if (file.existsAsFile()) {
    std::unique_ptr<juce::XmlElement> xml = juce::XmlDocument::parse(file);
    if (xml != nullptr) {
      auto state = juce::ValueTree::fromXml(*xml);
      const bool needsChorusCrossoverMigration =
          !stateHasParameter(state, "chCrossover");
      const bool needsDIPhaseMigration = !stateHasParameter(state, "diPhaseAlign");
      const juce::String irPath = state.getProperty("customIrPath", "");
      if (irPath.isNotEmpty())
        requestCustomIR(irPath);
      else
        clearCustomIR();

      apvts.replaceState(state);
      syncRealtimeValues();
      if (needsDIPhaseMigration)
        if (auto* p = apvts.getParameter("diPhaseAlign")) p->setValueNotifyingHost(0.0f);

      if (needsChorusCrossoverMigration) {
        if (auto *p = apvts.getParameter("chCrossover"))
          p->setValueNotifyingHost(p->convertTo0to1(180.0f));
      }
    }
  }
}

juce::StringArray FunkyMooseAudioProcessor::getPresetList() {
  juce::StringArray list;
  for(const auto& preset:FactoryPresets::all)list.add("F:"+juce::String(preset.name));

  auto folder = getPresetsFolder();
  juce::Array<juce::File> files;
  folder.findChildFiles(files, juce::File::findFiles, false, "*.xml");
  for (auto &f : files)
    list.add("U:" + f.getFileNameWithoutExtension());
  return list;
}

void FunkyMooseAudioProcessor::savePreset(const juce::String &presetName) {
  currentPresetName = presetName;
  auto file = getPresetsFolder().getChildFile(presetName + ".xml");
  auto state = snapshotState();
  state.setProperty("version", projectVersion, nullptr);
  state.setProperty("customIrPath", getCustomIRPath(), nullptr);
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  xml->writeTo(file);
}

void FunkyMooseAudioProcessor::loadFactoryPresets() {}

//==============================================================================
// MIDI LEARN Custom Implementation
//==============================================================================

int FunkyMooseAudioProcessor::findParameterIndexByID(
    const juce::String &parameterID) const {
  // Linear search is fine (small parameter count) and allocation-free.
  for (size_t i = 0; i < parameterIDs.size(); ++i)
    if (parameterIDs[i] == parameterID)
      return (int)i;

  return -1;
}

int FunkyMooseAudioProcessor::findParameterIndexByID(
    const char *parameterID) const {
  for (size_t i = 0; i < parameterIDs.size(); ++i)
    if (parameterIDs[i] == parameterID)
      return (int)i;

  return -1;
}

void FunkyMooseAudioProcessor::queueMidiParameterChange(
    int parameterIndex, float normalisedValue) {
  if (parameterIndex < 0 || parameterIndex >= (int)parameters.size() ||
      parameterIndex >= (int)maxQueuedMidiParameters)
    return;

  const auto index = (size_t)parameterIndex;
  normalisedValue=juce::jlimit(0.f,1.f,normalisedValue);
  // Our parameter types are the built-in float/bool/choice atomics. Plain
  // setValue updates the host-visible value without listener/OS notification;
  // APVTS/UI notifications are drained later, never on this audio path.
  parameters[index]->setValue(normalisedValue);
  queuedMidiValues[index].store(normalisedValue,
                                std::memory_order_relaxed);
  realtimeValues[index].midi.store(parameters[index]->convertFrom0to1(normalisedValue),std::memory_order_relaxed);
  realtimeValues[index].overridden.store(true,std::memory_order_release);
  queuedMidiDirty[index].store(true,std::memory_order_release);
  queuedMidiChangesPending.store(true,std::memory_order_release);
}

void FunkyMooseAudioProcessor::flushQueuedMidiParameterChanges() {
  if (!queuedMidiChangesPending.exchange(false, std::memory_order_acq_rel))
    return;

  const auto count = std::min(parameterIDs.size(), maxQueuedMidiParameters);
  for (size_t i = 0; i < count; ++i) {
    if (!queuedMidiDirty[i].exchange(false, std::memory_order_acq_rel))
      continue;

    if (auto *p = parameters[i]) {
      const float value = queuedMidiValues[i].load(std::memory_order_relaxed);
      if(realtimeValues[i].overridden.load()) {
        const auto previous=midiEchoThread.load();const int oldIndex=midiEchoIndex.load();const float oldNative=midiEchoNative.load();
        midiEchoIndex.store((int)i);midiEchoNative.store(p->convertFrom0to1(value));
        midiEchoThread.store(juce::Thread::getCurrentThreadId());
        p->setValueNotifyingHost(value);
        midiEchoThread.store(previous);midiEchoIndex.store(oldIndex);midiEchoNative.store(oldNative);
      }
    }
  }
}

void FunkyMooseAudioProcessor::serviceControlUpdates() {
  flushQueuedMidiParameterChanges();
  const auto requested=selectIRRevision.load();
  if(requested && irLoader.getRevision()==requested && irLoader.getStatus()==IRLoader::Status::ready) {
    if(auto* p=apvts.getParameter("cabType"))p->setValueNotifyingHost(1.f);
    selectIRRevision.store(0);
    updateHostDisplay(juce::AudioProcessorListener::ChangeDetails{}.withNonParameterStateChanged(true));
  }

  if (midiMapDirty.exchange(false))
    saveMidiMap();

}

void FunkyMooseAudioProcessor::parameterValueChanged(int index,float normalised) {
  if(index>=0 && index<(int)parameters.size())
    parameterChanged(parameterIDs[(size_t)index],parameters[(size_t)index]->convertFrom0to1(normalised));
}

void FunkyMooseAudioProcessor::parameterChanged(const juce::String &parameterID,
                                                float newValue) {
  const int changed=findParameterIndexByID(parameterID);
  const auto echoThread=midiEchoThread.load();
  const bool echo=echoThread!=nullptr && echoThread==juce::Thread::getCurrentThreadId()
      && midiEchoIndex.load()==changed && std::abs(newValue-midiEchoNative.load())<1.e-6f;
  if(changed>=0 && !echo) {
    realtimeValues[(size_t)changed].host.store(newValue,std::memory_order_release);
    realtimeValues[(size_t)changed].overridden.store(false,std::memory_order_release);
    queuedMidiDirty[(size_t)changed].store(false);
  }

  // MIDI Learn: user arms learn in UI, then moves a parameter.
  // This callback must be allocation-free and lock-free.
  if (!echo && isMidiLearnActive.exchange(false)) {
    const int idx = findParameterIndexByID(parameterID);
    learningParamIndex.store(idx);
  }

  // Latency is fixed at preparation, including all disabled paths. No host
  // latency update or message posting is needed for effect enable automation.

}

void FunkyMooseAudioProcessor::clearMidiMapping(const juce::String &paramID) {
  const int idx = findParameterIndexByID(paramID);
  if (idx < 0)
    return;

  for (auto &v : ccToParamIndex)
    if (v.load() == idx)
      v.store(-1);

  midiMapDirty.store(true);
  // The existing control timer drains this flag; no OS message is posted.
}

void FunkyMooseAudioProcessor::saveMidiMap() {
  auto folder = getPresetsFolder().getParentDirectory();
  auto mapFile = folder.getChildFile("midi_map.xml");

  juce::XmlElement xml("MidiMap");

  for (int cc = 0; cc < 128; ++cc) {
    const int idx = ccToParamIndex[(size_t)cc].load();
    if (idx >= 0 && idx < (int)parameterIDs.size()) {
      auto *mapChild = xml.createNewChildElement("Map");
      mapChild->setAttribute("cc", cc);
      mapChild->setAttribute("param", parameterIDs[(size_t)idx]);
    }
  }

  xml.writeTo(mapFile);
}

void FunkyMooseAudioProcessor::loadMidiMap() {
  auto folder = getPresetsFolder().getParentDirectory();
  auto mapFile = folder.getChildFile("midi_map.xml");
  if (!mapFile.existsAsFile())
    return;

  for (auto &v : ccToParamIndex)
    v.store(-1);

  if (auto xml = juce::parseXML(mapFile)) {
    if (xml->hasTagName("MidiMap")) {
      for (auto *child : xml->getChildIterator()) {
        if (child->hasTagName("Map")) {
          const int cc = child->getIntAttribute("cc", -1);
          const juce::String param = child->getStringAttribute("param");
          const int idx = findParameterIndexByID(param);

          if (cc >= 0 && cc < 128 && idx >= 0)
            ccToParamIndex[(size_t)cc].store(idx);
        }
      }
    }
  }
}

void FunkyMooseAudioProcessor::handleAkaiMpkMiniMapping(int ccNum,
                                                        float ccVal) {
  // AKAI MPK MINI MAPPING (User Config)
  // K1-K8: CC 2-9
  const char *parameterID = nullptr;

  if (ccNum == 2)      parameterID = "ampGain";   // K1: Gain
  else if (ccNum == 3) parameterID = "ampBass";   // K2: Bass
  else if (ccNum == 4) parameterID = "ampMid";    // K3: Mid
  else if (ccNum == 5) parameterID = "ampTreble"; // K4: Treble
  else if (ccNum == 6) parameterID = "ampVolume"; // K5: Amp Volume
  else if (ccNum == 7) parameterID = "octMix";    // K6: Octave Mix
  else if (ccNum == 8) parameterID = "envRange";  // K7: Envelope Range
  else if (ccNum == 9) parameterID = "phMix";     // K8: Phaser Mix
  else if (ccNum == 1) parameterID = "envRange";  // Modwheel
  else if (ccNum == 74) parameterID = "phMix";    // Standard Filter Cutoff

  if (parameterID != nullptr)
    queueMidiParameterChange(findParameterIndexByID(parameterID), ccVal);
}

void FunkyMooseAudioProcessor::handleAkaiMpkMiniToggles(
    const juce::MidiMessage &msg, int noteNum) {
  juce::ignoreUnused(msg);

  // AKAI MPK MINI PAD MAPPING (Toggles)
  // Top Row (44-47), Bottom Row (48-51)
  auto toggleParam = [&](const char *paramID) {
    const int index = findParameterIndexByID(paramID);
    if (index >= 0 && index < (int)parameters.size()) {
      auto *p = parameters[(size_t)index];
      float currentVal = realtimeValues[(size_t)index].load();
      queueMidiParameterChange(index, currentVal > 0.5f ? 0.0f : 1.0f);
    }
  };

  if (noteNum == 44)
    toggleParam("ampOn");
  else if (noteNum == 45)
    toggleParam("octOn");
  else if (noteNum == 46)
    toggleParam("envOn");
  else if (noteNum == 47)
    toggleParam("phaserOn");
  else if (noteNum == 48)
    toggleParam("chorusOn");
  else if (noteNum == 49)
    toggleParam("compOn");
  else if (noteNum == 50) {
    const int index = findParameterIndexByID("cabType");
    if (index >= 0 && index < (int)parameters.size()) {
      auto *p = parameters[(size_t)index];
      float v = p->convertTo0to1(realtimeValues[(size_t)index].load());
      v += 0.334f;
      if (v > 1.0f)
        v = 0.0f;
      queueMidiParameterChange(index, v);
    }
  } else if (noteNum == 51)
    toggleParam("bypass");
}
