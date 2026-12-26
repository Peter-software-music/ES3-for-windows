// Ponte entre o host (FL Studio, standalone...) e o motor do ES3.
#pragma once

#include "BankHandover.h"
#include "DigiwaveLibrary.h"
#include "PluginParameter.h"
#include "PresetManager.h"
#include "Settings.h"
#include "dsp/Engine.h"

class ES3Processor final : public juce::AudioProcessor,
                           private juce::VST3ClientExtensions,
                           private juce::ChangeListener
{
public:
    ES3Processor();
    ~ES3Processor() override;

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
    void setPatch (const es3::Patch&);                                        // mantem os bancos de Digiwaves escolhidos
    using Waves = std::array<es3::DigiwaveRef, (size_t) es3::kNumOscs>;
    void setSound (const es3::Patch&, const Waves&);

    struct PresetInfo
    {
        juce::String name, category;
        bool factory = false;
        std::vector<std::pair<std::string, std::string>> unknown;    // dados de versoes futuras, preservados
        juce::String author, comment;
        juce::String location;                                       // PresetManager::Entry::location
        juce::String origin, ui;                                     // es3::Preset::origin e ui
        es3::Synth synth() const                                     { return es3::synthFromKey (origin.toStdString()); }
        es3::Synth face() const;                                     // a UI do preset: um dos cinco, ou Es3
    };
    PresetInfo presetInfo() const;
    void setPresetInfo (PresetInfo);
    PresetManager& presets() { return *presetManager; }

    // ---- Digiwaves. Cada oscilador guarda o banco e o nome da onda; o parametro e a posicao dela dentro do banco. Se a
    // onda nao estiver importada neste computador, toca uma nativa no lugar, e o nome original continua guardado.
    DigiwaveLibrary& digiwaveLibrary()                         { return *library; }
    es3::DigiwaveRef digiwave (int osc) const;                 // a onda em uso
    void setDigiwave (int osc, const es3::DigiwaveRef&);
    bool digiwaveMissing (int osc) const;
    int digiwaveCount (int osc) const;                         // ondas no banco em uso
    juce::String digiwaveName (int osc, int number) const;     // number comeca em 1
    void updateDigiwaves();                                    // a pasta mudou: procura de novo as ondas em uso
    // Com as Digiwaves do ES2 importadas, elas sao as ondas padrao: todo oscilador que ainda nao usa uma Digiwave parte delas.
    Waves withDefaultBank (const es3::Patch&, Waves);

    // ---- side chain: o host liga a entrada; aqui se escolhe se ela e usada. Fica salvo no projeto.
    bool sideChainWanted() const                               { return listenToSideChain.load (std::memory_order_relaxed); }
    void setSideChainWanted (bool);

    // ---- qualidade do motor: vale para este plugin e fica salva no projeto, mas nao faz parte do som nem dos presets
    es3::Quality quality() const                               { return chosenQuality.load (std::memory_order_relaxed); }
    void setQuality (es3::Quality);

    // ---- Compare: alterna entre o som editado e o preset como foi aberto ou salvo. O que nao se ouve fica guardado,
    // inclusive no projeto, e nada se perde se os dois forem mexidos.
    bool isEdited() const;
    bool isComparing() const                                   { const juce::ScopedLock l (waveLock); return comparing; }
    void compare();
    void markAsLoaded();

    // ---- desfazer e refazer: um passo por gesto na interface, com o som e o nome do preset. O que o host automatiza nao
    // cria passos. Um gesto que nao muda nada (um clique parado) tambem nao.
    void aboutToChange (const juce::String& what, int joinWith = -1);         // antes de mudar; joinWith: giros seguidos da roda no mesmo parametro contam uma vez
    struct ChangeGroup                                                        // varias mudancas, um passo so
    {
        ChangeGroup (ES3Processor& p, const juce::String& what) : owner (p) { owner.aboutToChange (what); ++owner.groupDepth; }
        ~ChangeGroup() { --owner.groupDepth; }
        ES3Processor& owner;
        JUCE_DECLARE_NON_COPYABLE (ChangeGroup)
    };
    bool canUndo() const                                       { return nextUndo() >= 0; }
    bool canRedo() const;
    juce::String undoName() const;                             // o que sera desfeito
    juce::String redoName() const                              { return canRedo() ? redoSteps.back().what : juce::String(); }
    void undo();
    void redo();
    void forgetHistory()                                       { undoSteps.clear(); redoSteps.clear(); }

    // ---- estado da interface, salvo junto com o projeto
    // Um preset RX1, RXM... traz a propria UI (Own). Ate o proximo preset, a do ES3 pode ficar no lugar dela, para editar ou de vez.
    // Chosen: o usuario escolheu a UI, a de "face", seja qual for o preset.
    enum class PanelChoice { Own, Editing, Es3, Chosen };
    struct UiState
    {
        float scale = 0.0f;                                          // 0 = automatico
        bool routerPage = false;
        int rndGroup = 0;
        float rndAmount = 0.15f;
        bool midiStrip = false, macroOnly = false;
        PanelChoice panel = PanelChoice::Own;
        es3::Synth face = es3::Synth::Es3;                           // so com Chosen
    };
    UiState uiState() const;
    void setUiState (UiState);
    es3::Synth faceInUse() const;                                    // a UI a mostra: um dos cinco, ou Es3
    void chooseFace (es3::Synth);                                    // escolhida a mao
    void setPanelChoice (PanelChoice, es3::Synth face = es3::Synth::Es3);

    // ---- interface -> audio, sem travas
    void queueMidi (juce::uint8 status, juce::uint8 data1, juce::uint8 data2);      // teclado na tela
    juce::AudioParameterBool& bypassParameter() const { return *bypass; }
    int lastController() const   { return engine.lastController(); }
    void clearLastController()   { engine.clearLastController(); }
    int activeVoices() const     { return engine.activeVoices(); }
    float cpuLoad() const        { return load.load (std::memory_order_relaxed); }      // parte de um nucleo que este ES3 usa, 0 a 1
    void silence()               { queueMidi (0xb0, 120, 0); queueMidi (0xb0, 123, 0); queueMidi (0xb0, 64, 0); }      // "panico"

private:
    void handleMidi (const juce::uint8* data, int size);
    int assignDigiwave (int osc, const es3::DigiwaveRef&, int number);        // devolve o numero dentro do banco
    es3::DigiwaveRef digiwaveNow (int osc) const;
    void prepareEngine (const BankHandover::Block&);
    void changeListenerCallback (juce::ChangeBroadcaster*) override { updateDigiwaves(); }

    juce::SharedResourcePointer<Settings> settings;
    juce::SharedResourcePointer<DigiwaveLibrary> library;

    std::vector<PluginParameter*> parameters;   // pertencem ao AudioProcessor
    es3::Engine engine;
    std::atomic<bool> loadingPatch { false };   // evita que o audio leia um preset pela metade
    std::atomic<es3::Quality> chosenQuality { es3::Quality::Default };
    std::atomic<bool> listenToSideChain { true };

    struct DigiwaveSlot { es3::DigiwaveRef ref; int number = 1; bool missing = false; };
    juce::CriticalSection waveLock;             // protege os dados abaixo; nunca usada pelo audio
    std::array<DigiwaveSlot, (size_t) es3::kNumOscs> slots;
    BankHandover banks;

    juce::AudioParameterBool* bypass = nullptr;
    float outputGain = 1.0f, fadeStep = 0.01f;  // rampa curta ao ligar ou desligar o Bypass
    std::atomic<float> load { 0.0f };
    juce::AudioBuffer<float> sideChain;         // copia da entrada auxiliar, que divide a memoria com a saida

    juce::AbstractFifo uiMidiFifo { 512 };
    std::array<std::array<juce::uint8, 3>, 512> uiMidi {};

    struct Sound { es3::Patch patch; Waves waves; };
    Sound soundNow() const;
    static bool differ (const Sound&, const Sound&);
    static void write (juce::XmlElement&, const Sound&);
    static Sound read (const juce::XmlElement&, int version);
    Sound loaded;                               // o preset como foi aberto; estes tres tambem sob waveLock
    std::unique_ptr<Sound> other;               // o som que nao esta sendo ouvido
    bool comparing = false;                     // ouvindo o original

    struct Step                                 // tudo o que Desfazer devolve
    {
        Sound sound, loaded;
        std::shared_ptr<const Sound> other;
        bool comparing = false;
        PresetInfo info;
        PanelChoice panel = PanelChoice::Own;   // so volta quando o preset tambem volta
        es3::Synth face = es3::Synth::Es3;
        juce::String what;
    };
    Step stepNow (const juce::String& what) const;
    void restore (const Step&);
    int nextUndo() const;                       // o ultimo passo diferente do som atual, ou -1
    std::vector<Step> undoSteps, redoSteps;     // so no thread da interface
    bool redoInDoubt = false;                   // um gesto comecou depois de desfazer: refazer vale enquanto ele nao mudar nada
    int groupDepth = 0, joined = -1;
    juce::uint32 joinedAt = 0;

    juce::CriticalSection infoLock;             // protege apenas os dados abaixo; nunca usada pelo audio
    PresetInfo currentPreset;
    UiState ui;
    std::unique_ptr<PresetManager> presetManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ES3Processor)
};
