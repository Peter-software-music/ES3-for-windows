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

    // ---- presets
    void open();
    void save();                                    // no arquivo de onde o som veio
    void saveAs();
    void savePst();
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
    void sideChain();
    bool sideChainActive() const;

    static constexpr int kSizes[] { 75, 100, 125, 150, 175, 200, 250, 300 };
    int currentSize() const { return juce::roundToInt (processor.uiState().scale * 100.0f); }

    // Usados pelos testes automaticos no lugar das janelas do sistema: o primeiro recebe o titulo e devolve os arquivos
    // escolhidos; o segundo, a pasta que seria mostrada.
    std::function<Files (const String& title, const juce::File& suggested)> onChoose;
    std::function<void (const juce::File&)> onShowFolder;

private:
    void choose (const String& title, const juce::File& start, const String& pattern, int flags, std::function<void (const Files&)>);
    void failed (const juce::Result& r)   { if (r.failed()) services.message ("ES3", r.getErrorMessage()); }
    juce::PopupMenu sizes() const;
    void openPst (const juce::File&);
    void summary (const PresetManager::ImportSummary&, const DigiwaveLibrary::ImportResult&, bool es2WavesAreNew);

    Services& services;
    ES3Processor& processor;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::File lastFolder;
};

} // namespace ui
