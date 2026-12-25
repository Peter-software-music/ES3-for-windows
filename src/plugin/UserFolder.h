// A pasta do usuario, Documentos\ES3, e o vigia que percebe quando ela muda pelo Explorador de Arquivos.
#pragma once

#include <atomic>

#include <juce_core/juce_core.h>

namespace userfolder
{
juce::File root();
void setRoot (const juce::File&);                                       // usado pelos testes automaticos
inline juce::File presets()   { return root().getChildFile ("Presets"); }
inline juce::File digiwaves() { return root().getChildFile ("Digiwaves"); }
inline juce::File reports()   { return root().getChildFile ("Relatorios PST"); }

// Resumo do conteudo de uma pasta: nomes, tamanhos e datas. Muda quando qualquer arquivo ou pasta muda.
juce::uint64 fingerprint (const juce::File& folder);

bool isHiddenName (const juce::String& name);                           // ".DS_Store", "._som.aif", "__MACOSX"...
bool sameContent (const juce::File&, const void* data, size_t size);
juce::String legalName (const juce::String&);                           // nome aceito pelo Windows; vazio se nada sobrar
juce::String relativePath (const juce::File&, const juce::File& from);  // sempre com "/"

struct Listing { juce::Array<juce::File> folders, files; };             // sem arquivos ocultos, em ordem natural ("2" antes de "10")
Listing list (const juce::File& folder);

// O que o ES3 ja gravou em uma das pastas acima, uma linha para cada arquivo: e por aqui que ele sabe o que o usuario apagou, moveu ou mudou.
// A lista fica em Documentos\ES3, junto do que ela descreve: continua valendo depois de desinstalar e instalar de novo. Ate a 1.5.4 ela ficava
// ao lado das preferencias, com o caminho da pasta na primeira linha, e ainda e lida de la.
juce::StringArray deliveries (const juce::File& folder, const juce::String& list);
bool setDeliveries (const juce::String& list, juce::StringArray lines);
inline bool hasDeliveries (const juce::String& list) { return root().getChildFile (list).existsAsFile(); }
}

// Confere as duas pastas a cada dois segundos, em segundo plano, enquanto houver uma janela do ES3 aberta.
class FolderWatcher final : private juce::Thread
{
public:
    FolderWatcher();
    ~FolderWatcher() override;
    int presetsRevision() const noexcept   { return presets.load (std::memory_order_acquire); }
    int digiwavesRevision() const noexcept { return digiwaves.load (std::memory_order_acquire); }

private:
    void run() override;
    juce::uint64 lastPresets, lastWaves;
    std::atomic<int> presets { 0 }, digiwaves { 0 };
};
