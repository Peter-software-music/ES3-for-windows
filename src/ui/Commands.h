// O que os menus, os botoes e os arquivos arrastados fazem: abrir, salvar, importar, exportar, copiar e colar.
#pragma once

#include "Controls.h"

namespace ui
{

class Commands
{
public:
    explicit Commands (Services& s) : services (s), processor (s.processor) {}
    using Options = juce::PopupMenu::Options;
    using Files = juce::Array<juce::File>;

    void presetMenu (const Options&);
    void digiwaveMenu (int oscillator, const Options&);
    void sizeMenu (const Options&);
    void sideChainMenu (const Options&);

    // ---- presets
    void open();
    void save();                                    // no arquivo de onde o som veio
    void saveAs();
    void savePst();
    void saveAsDefault();                           // com que cada ES3 novo comeca
    void removeDefault();
    void restoreDigiwaves();
    void restoreFactory();                          // devolve os arquivos de fabrica apagados ou mexidos
    void saveInto (const String& soundbank);
    void createSoundbank();
    void exportSoundbank (const String& name);
    void copySound();
    void pasteSound();
    static bool canPaste();
    void resetSound();

    // ---- importacao: presets, soundbanks e Digiwaves, em arquivos soltos, pastas ou ZIPs
    enum class What { Presets, Soundbank, Digiwaves };
    void bringIn (What, bool folder);
    static bool accepts (const juce::StringArray& paths);
    void receive (const Files&, bool openSinglePreset);          // openSinglePreset: um unico preset e aberto, sem ser copiado

    void showFolder (const juce::File&);                         // no Explorador de Arquivos
    void about();
    void newVersion (const String& version);        // o aviso, com o botao que abre a pagina para baixar
    void sendReport (const String& title, const String& report);          // abre o relato pronto no GitHub, para o usuario publicar
    void copyReport (const String& title, const String& report);
    static String reportAddress (const String& title, const String& report);
    void openPage (const String& address);          // no navegador
    void toggleSideChain();                         // Nenhum / Entrada
    bool sideChainActive() const                    { return sideChainAvailable() && processor.sideChainWanted(); }

    static constexpr int kSizes[] { 75, 100, 125, 150, 175, 200, 250, 300 };
    int currentSize() const { return juce::roundToInt (processor.uiState().scale * 100.0f); }

    // Usados pelos testes automaticos no lugar das janelas do sistema: o primeiro recebe o titulo e devolve os arquivos
    // escolhidos; os outros recebem a pasta e a pagina que seriam mostradas.
    std::function<Files (const String& title, const juce::File& suggested)> onChoose;
    std::function<void (const juce::File&)> onShowFolder;
    std::function<void (const String&)> onOpenPage;

private:
    void choose (const String& title, const juce::File& start, const String& pattern, int flags, std::function<void (const Files&)>);
    void failed (const juce::Result& r)   { if (r.failed()) services.message ("ES3", r.getErrorMessage()); }
    juce::PopupMenu sizes() const;
    juce::PopupMenu soundbankMenu (const juce::StringArray& banks) const;
    bool sideChainAvailable() const;                // o host ligou a entrada auxiliar
    void explainSideChain();
    void openPst (const juce::File&);
    void summary (const PresetManager::ImportSummary&, const DigiwaveLibrary::ImportResult&, bool es2WavesAreNew, const std::vector<es3::Synth>& unlocked);

    Services& services;
    ES3Processor& processor;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::TemporaryFile> bridge;    // a pagina local que leva o navegador a um endereco longo
    juce::File lastFolder;
};

} // namespace ui
