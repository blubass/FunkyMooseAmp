#pragma once

#include "../JuceIncludes.h"
#include "AmpBlock.h" // New Wrapper (Oversampled Amp only)
#include "AmpToneModule.h"
#include "CabSim.h"
#include "CompressorModule.h"
#include "FxModule.h" // Mojo
#include "ModFxModule.h"
#include "OctEnvModule.h"
#include "OutputModule.h"
#include "SmartGate.h"

//==============================================================================
/**
 * Central DSP Engine for Funky Moose.
 * Encapsulates the entire processing chain.
 */
class MooseDSPChain {
public:
  // Define the module types for the chain
  using SmartGateBlock = SmartGate;
  using Compressor = CompressorModule; // Includes Punch
  using OctEnv = OctEnvModule;
  using LowCut =
      juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                     juce::dsp::IIR::Coefficients<float>>;
  using InputGain = juce::dsp::Gain<float>;
  using Amp = AmpBlock;
  using Mojo = FxModule; // Includes Mojo/Oversampling
  using ModFX = ModFxModule;
  using Cab = CabSim;
  using OutputGain =
      OutputModule; // OutputModule handles gain + safety clip + metering

  // The Processor Chain
  // Structure: InputGain (0) -> SmartGate (1) -> Compressor (2) -> OctEnv (3)
  // -> LowCut (4)
  // -> Amp (Oversampled) (5) -> Mojo (6) -> ModFX (7) -> Cab (Base) (8) ->
  // Output (9)
  using Chain =
      juce::dsp::ProcessorChain<InputGain, SmartGateBlock, Compressor, OctEnv,
                                LowCut, Amp, Mojo, ModFX, Cab, OutputGain>;

  MooseDSPChain() = default;

  void prepare(const juce::dsp::ProcessSpec &spec) {
    chain.prepare(spec);
    // These modules implement their own smooth bypass while preserving delay.
    chain.setBypassed<2>(false);
    chain.setBypassed<3>(false);
    chain.setBypassed<6>(false);
    chain.setBypassed<7>(false);

    // Ramping for InputGain (juce::dsp::Gain) - Index 0
    chain.get<0>().setRampDurationSeconds(0.05);
  }

  void reset() { chain.reset(); }

  void process(const juce::dsp::ProcessContextReplacing<float> &ctx) {
    chain.process(ctx);
  }

  float getLatency() const {
    // Sum latencies: OctEnv (3), AmpBlock (5), Mojo (6), CabSim (8)
    float lat = 0.0f;
    lat += (float)chain.get<3>().getLatencyInSamples();
    lat += chain.get<5>().getLatency();
    lat += (float)chain.get<6>().getLatencyInSamples();
    // CabSim uses JUCE's zero-latency convolution mode (including custom IRs).
    // Acoustic IR onset/phase is tone, not an additional buffering delay.
    return lat;
  }

  // Accessors to modules for parameter updates
  // Accessors to modules for parameter updates
  InputGain &getInputGain() { return chain.get<0>(); }
  const InputGain &getInputGain() const { return chain.get<0>(); }

  SmartGate &getSmartGate() { return chain.get<1>(); }
  const SmartGate &getSmartGate() const { return chain.get<1>(); }

  Compressor &getCompressor() { return chain.get<2>(); }
  const Compressor &getCompressor() const { return chain.get<2>(); }

  OctEnv &getOctEnv() { return chain.get<3>(); }
  const OctEnv &getOctEnv() const { return chain.get<3>(); }

  LowCut &getLowCut() { return chain.get<4>(); }
  void setLowCutBypassed(bool b) { chain.setBypassed<4>(b); }

  AmpBlock &getAmpBlock() { return chain.get<5>(); }
  AmpToneModule &getAmpTone() { return chain.get<5>().getAmp(); }
  const AmpToneModule &getAmpTone() const { return chain.get<5>().getAmp(); }

  Mojo &getMojo() { return chain.get<6>(); }
  const Mojo &getMojo() const { return chain.get<6>(); }

  ModFX &getModFX() { return chain.get<7>(); }
  const ModFX &getModFX() const { return chain.get<7>(); }

  CabSim &getCabSim() { return chain.get<8>(); }
  const CabSim &getCabSim() const { return chain.get<8>(); }

  OutputGain &getOutputGain() { return chain.get<9>(); }
  const OutputGain &getOutputGain() const { return chain.get<9>(); }

  template <int index> void setBypassed(bool bypassed) {
    chain.setBypassed<index>(bypassed);
  }

  template <int index> void setBypassedAndReset(bool bypassed) {
    if (chain.isBypassed<index>() != bypassed) {
      chain.setBypassed<index>(bypassed);
      chain.get<index>().reset();
    }
  }

private:
  Chain chain;
};
