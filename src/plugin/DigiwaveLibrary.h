// Digiwaves importadas pelo usuario. Tudo o que estiver em Documentos\ES3\Digiwaves aparece no menu com a mesma
// organizacao de pastas do Explorador de Arquivos. Uma unica copia atende todas as janelas do ES3.
//
// As ondas do ES2 sao reconhecidas pelos nomes, em qualquer pasta, e formam um banco proprio ("es2") na ordem
// original: e nele que os presets ".pst" procuram suas ondas, e ele passa a ser o banco padrao dos sons novos.
// Quem usa as ondas (cada ES3 aberto) e avisado quando a pasta muda, mesmo com a janela fechada.
//
// Arquivos com o nome de uma onda basica (sine, triangle, saw, square, pulse) nao sao Digiwaves: eles tomam o lugar das
// ondas do proprio ES3 e ficam fora do menu. A opcao fica em Avancado > Presets e Digiwaves.
#pragma once

#include <map>
#include <memory>

#include <juce_events/juce_events.h>

#include "ImportSource.h"
#include "Settings.h"
#include "dsp/BasicWaves.h"
#include "dsp/DigiwaveImport.h"
#include "presets/Preset.h"

class DigiwaveLibrary final : public juce::ChangeBroadcaster
{
public:
    struct Wave
    {
        juce::String name;                  // como aparece no menu
        es3::DigiwaveRef ref;               // como os presets se referem a ela
        juce::File file;
    };
    struct Folder
    {
        juce::String title, path;           // caminho relativo, com "/"
        std::vector<Wave> waves;
        std::vector<Folder> folders;
    };
    using Tables = std::shared_ptr<const es3::DigiwaveBank>;
    struct Found { Tables tables; int index = 0; };         // tables vazio: a onda nao esta importada

    DigiwaveLibrary();                      // use juce::SharedResourcePointer<DigiwaveLibrary>

    Folder tree() const;
    bool hasEs2() const;
    Found find (const es3::DigiwaveRef&);   // le e analisa as ondas na primeira vez; nunca no thread de audio
    using Basic = std::shared_ptr<const es3::BasicWaves>;
    Basic basicWaves();                     // vazio: nenhuma foi importada ou a opcao esta desligada
    juce::StringArray basicNames() const;   // as formas encontradas na pasta, em uso ou nao, no idioma atual
    int revision() const noexcept           { return counter.load (std::memory_order_acquire); }
    void rescan();                          // so muda a revisao se algo mudou na pasta

    struct ImportResult
    {
        int waves = 0, existing = 0;        // Digiwaves gravadas agora e ja presentes
        int basic = 0;                      // ondas basicas reconhecidas
        juce::StringArray folders, failures;
        std::vector<std::pair<juce::File, bool>> doubtful;       // com nome de onda basica: o que sao depende da pasta em volta
    };
    void importFrom (const ImportSource&, ImportResult&);                // copia as ondas validas para a pasta do usuario
    void importFiles (const juce::Array<juce::File>&, ImportResult&);    // arquivos soltos: vao para uma pasta com o nome da de origem

    static constexpr const char* kExtensions = "wav;aif;aiff;aifc";

private:
    struct Cached { juce::uint64 print = 0; Tables tables; };
    void store (const juce::String& folder, const juce::String& name, const juce::MemoryBlock&, ImportResult&);
    void scan (const juce::File&, Folder&, int depth);
    void findBasicWaves (const std::vector<Folder*>&);
    void settle (ImportResult&);
    Found lookUp (const es3::DigiwaveRef&);
    Tables load (const juce::String& key, const std::vector<Wave>&, bool isEs2);

    juce::SharedResourcePointer<Settings> settings;
    juce::CriticalSection lock;
    Folder root;
    std::array<Wave, (size_t) es3::kNumBasicWaves> basic;       // a escolhida para cada forma; sem nome = nenhuma
    std::vector<Wave> hidden;                                   // ondas basicas fora do menu; um preset antigo pode usa-las como Digiwave
    juce::Array<juce::File> recognised;                         // todos os arquivos de ondas basicas, em uso ou nao
    Basic basicTables;
    juce::uint64 basicPrint = 0;
    std::vector<Wave> es2;                              // as reconhecidas, em qualquer pasta
    std::map<std::string, std::vector<Wave>> banks;     // caminho da pasta -> as demais ondas dela
    std::map<juce::String, Cached> cache;
    std::map<juce::String, juce::int64> unreadable;     // arquivos que nao servem, com a data em que foram tentados
    juce::uint64 print = 0;
    std::atomic<int> counter { 0 };
};
