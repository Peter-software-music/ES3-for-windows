// Ponte entre o host (FL Studio, standalone...) e o motor do ES3.
#pragma once

#include "PluginParameter.h"
#include "PresetManager.h"
#include "dsp/Engine.h"

class ES3Processor final : public juce::AudioProcessor,
                           private juce::VST3ClientExtensions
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
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypass; }

    // A unica entrada de audio e o side chain, opcional: o plugin nao tem entrada principal.
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return this; }
    bool getPluginHasMainInput() const override { return false; }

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

    struct PresetInfo
    {
        juce::String name, category;
        bool factory = false;
        std::vector<std::pair<std::string, std::string>> unknown;    // dados de versoes futuras, preservados
        juce::String author, comment;
    };
    PresetInfo presetInfo() const;
    void setPresetInfo (PresetInfo);
    PresetManager& presets() { return *presetManager; }

    // ---- estado da interface, salvo junto com o projeto
    struct UiState { float scale = 0.0f; /* 0 = automatico */ bool routerPage = false; int rndGroup = 0; float rndAmount = 0.15f; };
    UiState uiState() const;
    void setUiState (UiState);

    // ---- interface -> audio, sem travas
    void queueMidi (juce::uint8 status, juce::uint8 data1, juce::uint8 data2);      // teclado na tela
    juce::AudioParameterBool& bypassParameter() const { return *bypass; }
    int lastController() const   { return engine.lastController(); }
    void clearLastController()   { engine.clearLastController(); }
    int activeVoices() const     { return engine.activeVoices(); }

private:
    void handleMidi (const juce::uint8* data, int size);

    std::vector<PluginParameter*> parameters;   // pertencem ao AudioProcessor
    es3::Engine engine;
    std::atomic<bool> loadingPatch { false };   // evita que o audio leia um preset pela metade

    juce::AudioParameterBool* bypass = nullptr;
    float outputGain = 1.0f, fadeStep = 0.01f;  // rampa curta ao ligar ou desligar o Bypass
    juce::AudioBuffer<float> sideChain;         // copia da entrada auxiliar, que divide a memoria com a saida

    juce::AbstractFifo uiMidiFifo { 512 };
    std::array<std::array<juce::uint8, 3>, 512> uiMidi {};

    juce::CriticalSection infoLock;             // protege apenas os dados abaixo; nunca usada pelo audio
    PresetInfo currentPreset;
    UiState ui;
    std::unique_ptr<PresetManager> presetManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ES3Processor)
};
