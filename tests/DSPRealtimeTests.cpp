#include "../Source/dsp/AmpToneModule.h"
#include "../Source/dsp/CabSim.h"
#include "../Source/dsp/CompressorModule.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <new>
#include <string>
#include <vector>

// Count C++ heap requests on this thread only. C malloc/realloc, locks and
// system calls require separate instrumentation; this is not a full RT audit.
namespace {
thread_local bool countAllocations = false;
thread_local size_t allocations = 0;
}

void* operator new(std::size_t size) {
  if (countAllocations)
    ++allocations;
  if (auto* p = std::malloc(size == 0 ? 1 : size))
    return p;
  throw std::bad_alloc();
}
void* operator new[](std::size_t size) { return ::operator new(size); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

int main(int argc, char** argv) {
  const bool record = argc == 3 && std::string(argv[1]) == "--record";
  const bool compare = argc == 3 && std::string(argv[1]) == "--compare";
  if (argc != 1 && !record && !compare)
    return 2;

  std::vector<float> rendered;
  size_t ampAllocations = 0, cabAllocations = 0, punchAllocations = 0;
  int failures = 0;
  for (double rate : {44100.0, 48000.0, 96000.0}) {
    for (int channels : {1, 2}) {
      for (int blockSize : {1, 64, 512}) {
        juce::dsp::ProcessSpec spec{rate, (juce::uint32)blockSize,
                                    (juce::uint32)channels};
        AmpToneModule amp;
        CabSim cab;
        CompressorModule comp;
        amp.prepare(spec);
        cab.prepare(spec);
        comp.prepare(spec);
        amp.setAmpOn(true);
        amp.setTubeOn(true);
        juce::AudioBuffer<float> buffer(channels, blockSize);
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> ctx(block);

        for (int iteration = 0; iteration < 32; ++iteration) {
          for (int module = 0; module < 3; ++module) {
            for (int ch = 0; ch < channels; ++ch) {
              for (int i = 0; i < blockSize; ++i) {
                const double time = (iteration * blockSize + i) / rate;
                const float sample = (float)(0.15 * std::sin(2.0 * 3.141592653589793 *
                                                         (55.0 + ch * 27.0) * time));
                buffer.setSample(ch, i, sample + (i == 0 ? 0.1f : 0.0f));
              }
            }

            allocations = 0;
            countAllocations = true;
            if (module == 0) {
              amp.setBassDb((iteration % 3 - 1) * 8.0f);
              amp.setMidDb((iteration % 5 - 2) * 3.0f);
              amp.setTrebleDb((iteration % 7 - 3) * 2.0f);
              amp.setSlapOn(iteration % 2 == 0);
              amp.process(ctx);
            } else if (module == 1) {
              cab.setCabType(iteration % 2 == 0 ? CabSim::Cab4x10 : CabSim::Cab1x15);
              cab.process(ctx);
            } else {
              comp.setPunch(iteration % 2 == 0);
              comp.process(ctx);
            }
            countAllocations = false;
            if (module == 0) ampAllocations += allocations;
            if (module == 1) cabAllocations += allocations;
            if (module == 2) punchAllocations += allocations;

            for (int ch = 0; ch < channels; ++ch) {
              for (int i = 0; i < blockSize; ++i) {
                const float sample = buffer.getSample(ch, i);
                if (!std::isfinite(sample))
                  ++failures;
                rendered.push_back(sample);
              }
            }
          }
        }
      }
    }
  }

  std::cout << "C++ allocations: amp=" << ampAllocations
            << " cab=" << cabAllocations << " punch=" << punchAllocations
            << "; rendered samples=" << rendered.size() << '\n';
  if (record) {
    std::ofstream file(argv[2], std::ios::binary);
    file.write(reinterpret_cast<const char*>(rendered.data()),
               (std::streamsize)(rendered.size() * sizeof(float)));
    if (!file)
      return 2;
  } else {
    if (ampAllocations + cabAllocations + punchAllocations != 0)
      ++failures;
    if (compare) {
      std::ifstream file(argv[2], std::ios::binary | std::ios::ate);
      const auto bytes = (std::streamsize)(rendered.size() * sizeof(float));
      if (!file || file.tellg() != bytes)
        return 2;
      file.seekg(0);
      std::vector<float> reference(rendered.size());
      file.read(reinterpret_cast<char*>(reference.data()), bytes);
      if (!file)
        return 2;
      float maxError = 0.0f;
      for (size_t i = 0; i < reference.size(); ++i)
        maxError = std::max(maxError, std::abs(reference[i] - rendered[i]));
      std::cout << "Maximum sample difference from baseline: " << maxError << '\n';
      if (maxError > 1.0e-6f)
        ++failures;
    }
  }
  std::cout << "Failures: " << failures << '\n';
  return failures == 0 ? 0 : 1;
}
