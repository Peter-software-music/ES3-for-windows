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

    // Le um .pst do Logic e grava ao lado dos presets um relatorio com os valores encontrados.
    juce::Result inspectPst (const juce::File&, juce::String& summary, juce::File& report);

    static juce::File userFolder();

private:
    void apply (const es3::Preset&, const juce::String& name, const juce::String& category, bool factory);

    ES3Processor& processor;
    std::vector<Entry> list;
};
