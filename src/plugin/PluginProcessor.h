// Ponte entre o host (FL Studio, standalone...) e o motor do ES3.
#pragma once

#include "PluginParameter.h"
#include "dsp/Engine.h"

class ES3Processor final : public juce::AudioProcessor
{
public:
    ES3Processor();

    // ---- audio
    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    // ---- identificacao
    const juce::String getName() const override  { return JucePlugin_Name; }
    bool acceptsMidi() const override            { return true; }
    bool producesMidi() const override           { return false; }
    bool isMidiEffect() const override           { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return "ES3"; }
    void changeProgramName (int, const juce::String&) override  {}

    // ---- interface
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // ---- estado
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void* data, int size) override;

    // ---- parametros e presets (thread da interface)
    PluginParameter& param (int index) const { return *parameters[(size_t) index]; }
    es3::Patch getPatch() const;
    void setPatch (const es3::Patch&);

private:
    void handleMidi (const juce::uint8* data, int size);

    std::vector<PluginParameter*> parameters;   // pertencem ao AudioProcessor
    es3::Engine engine;
    std::atomic<bool> loadingPatch { false };   // evita que o audio leia um preset pela metade

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ES3Processor)
};
