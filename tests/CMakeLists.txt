cmake_minimum_required(VERSION 3.22)
project(FunkyMooseDSPTests LANGUAGES C CXX)

find_package(JUCE CONFIG REQUIRED)
enable_testing()

add_executable(FunkyMooseDSPTests DSPRealtimeTests.cpp)
target_compile_features(FunkyMooseDSPTests PRIVATE cxx_std_17)
target_compile_definitions(FunkyMooseDSPTests PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(FunkyMooseDSPTests PRIVATE
    juce::juce_audio_utils juce::juce_dsp)
add_test(NAME DSPRealtime COMMAND FunkyMooseDSPTests)
