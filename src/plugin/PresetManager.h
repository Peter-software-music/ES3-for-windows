// Presets de fabrica (incorporados) e do usuario (Documentos/ES3/Presets). Usado no thread da interface.
#pragma once

#include <juce_core/juce_core.h>

#include "presets/Preset.h"

class ES3Processor;

class PresetManager
{
public:
    struct Entry
    {
        juce::String name, category;
        bool factory = false;
        juce::File file;            // presets do usuario
        es3::Preset preset;         // presets de fabrica
    };

    explicit PresetManager (ES3Processor&);

    void rescan();
    const std::vector<Entry>& entries() const { return list; }
    int currentIndex() const;                 // -1 se o som atual nao veio da lista

    juce::Result load (int index);
    juce::Result loadFile (const juce::File&);
    juce::Result save (const juce::File&, const juce::String& category);
    void step (int direction);                // proximo / anterior, dando a volta no fim
    void reset();                             // som inicial

    // Converte e carrega um preset do ES2 (.pst). Os avisos dizem o que e aproximado; um relatorio com todos os
    // valores do arquivo fica em reportFolder(), para que nada se perca.
    juce::Result loadPst (const juce::File&, juce::StringArray& notes);

    // Converte varios .pst, ou pastas inteiras, em presets .es3 dentro de "Meus presets".
    struct ImportSummary
    {
        int converted = 0, existing = 0, approximate = 0;
        juce::StringArray failures;
        juce::File report;
    };
    ImportSummary importPst (const juce::Array<juce::File>& filesOrFolders);

    static juce::File userFolder();
    static void setUserFolder (const juce::File& f) { customFolder() = f; }      // usado pelos testes automaticos
    static juce::File reportFolder()            { return userFolder().getSiblingFile ("Relatorios PST"); }

private:
    static juce::File& customFolder()           { static juce::File f; return f; }
    void apply (const es3::Preset&, const juce::String& name, const juce::String& category, bool factory);

    ES3Processor& processor;
    std::vector<Entry> list;
};
