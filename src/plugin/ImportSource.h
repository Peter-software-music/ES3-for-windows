// Os arquivos de uma pasta ou de um ZIP, vistos da mesma forma: caminho relativo e conteudo. O ZIP nunca e extraido
// direto para o disco: quem importa le cada item, confere o conteudo e so entao grava com um nome seguro.
#pragma once

#include <memory>
#include <vector>

#include <juce_core/juce_core.h>

class ImportSource
{
public:
    explicit ImportSource (const juce::File& folderOrZip);
    static bool accepts (const juce::File& f)       { return f.isDirectory() || f.hasFileExtension ("zip"); }

    struct Item
    {
        juce::String folder, name;                  // pasta relativa ("ES2/Solos", ou vazia) e nome com extensao
        juce::File file;                            // quando vem de uma pasta
        int zipIndex = -1;                          // quando vem de um ZIP
        bool is (const char* extensions) const      { return juce::File::createFileWithoutCheckingPath ("/" + name).hasFileExtension (extensions); }
        juce::String stem() const                   { return name.contains (".") ? name.upToLastOccurrenceOf (".", false, false) : name; }
    };

    const juce::String& title() const               { return name; }       // nome da pasta; no ZIP, o da pasta que ele contem
    const std::vector<Item>& items() const          { return list; }       // em ordem natural, sem arquivos ocultos
    bool read (const Item&, juce::MemoryBlock&, juce::int64 limit) const;

private:
    juce::String name;
    std::vector<Item> list;
    std::unique_ptr<juce::ZipFile> zip;
};

// Grava "data" em "wanted". Se ja existe um arquivo igual, nada muda; se existe um diferente, o novo recebe "(2)", "(3)"...
struct SafeWrite { enum class Outcome { Written, AlreadyThere, Failed } outcome; juce::File file; };
SafeWrite writeWithoutReplacing (const juce::File& wanted, const void* data, size_t size);
