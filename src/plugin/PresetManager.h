// Presets do usuario e de fabrica. O menu espelha a pasta Documentos\ES3\Presets: cada pasta e uma aba, e o que muda no
// Explorador de Arquivos muda no menu, inclusive arquivos .es3bank e .pst deixados ali. Usado no thread da interface.
//
// Os presets de fabrica vem dentro do programa e sao gravados uma vez nessa pasta, como arquivos comuns: podem ser
// editados, renomeados, movidos e apagados, e nada volta sozinho. Se a pasta nao puder ser gravada, o menu usa os de dentro.
//
// Eles vem em colecoes, cada uma com a sua pasta: "Factory presets 1" mostra cada recurso, "Factory presets 2" traz sons para musica pop e dance.
// Uma versao nova do ES3 nunca muda a organizacao que o usuario deu a pasta: presets novos vem sempre em uma colecao nova, em outra pasta abaixo.
//
// Um "soundbank" e uma pasta de presets. Exportado, vira um unico arquivo .es3bank; importado, volta a ser uma pasta.
#pragma once

#include <map>
#include <set>

#include <juce_core/juce_core.h>

#include "ImportSource.h"
#include "presets/Family.h"
#include "presets/Preset.h"

class ES3Processor;

class PresetManager
{
public:
    struct Entry
    {
        juce::String name;                  // como aparece no menu (nos de fabrica, no idioma atual)
        juce::String location;              // identifica o preset entre sessoes: "ES2/Solos/Som.es3", "Banco.es3bank/12"
        bool factory = false;
        juce::File file;                    // vazio nos que vem de dentro do programa
        int inBank = -1;                    // posicao na lista de fabrica ou dentro de um .es3bank
        int original = -1;                  // preset de fabrica que continua com o nome e a pasta originais
    };
    struct Folder                           // uma aba do menu
    {
        juce::String title;
        std::vector<int> presets;           // posicoes em entries()
        std::vector<Folder> folders;
    };

    explicit PresetManager (ES3Processor&);

    void rescan();
    const std::vector<Entry>& entries() const { return list; }           // na ordem do menu: e a ordem das setas
    static constexpr int kFactorySets = 2;
    const Folder& factory (int set = 0) const { return factoryRoots[(size_t) set]; }     // vazia se o usuario apagou, moveu ou renomeou tudo
    const Folder& user() const                { return userRoot; }
    int currentIndex() const;                 // -1 se o som atual nao veio da lista
    juce::String currentName() const;         // no idioma atual
    juce::String currentComment() const;

    juce::Result load (int index);
    juce::Result loadFile (const juce::File&);
    juce::Result save (const juce::File&);
    juce::File currentFile() const;           // arquivo do usuario de onde veio o som atual, ou vazio
    void step (int direction);                // proximo / anterior, dando a volta no fim
    void reset();                             // som inicial: o do ES3 ou, com a UI de um dos cinco a mostra, o dele

    // Grava as colecoes de fabrica que esta pasta ainda nao recebeu. Nas que ja recebeu, nenhuma pasta e nenhum arquivo aparece de novo: so
    // muda o conteudo de um arquivo em que ninguem mexeu, quando esta versao corrigiu o som. Com restore = true, tudo volta a ser como veio.
    juce::Result installFactory (bool restore = false, int* written = nullptr);

    // ---- preset padrao: o som com que cada ES3 novo comeca. Fica na pasta do usuario, como os outros sons dele
    juce::File defaultFile() const;
    juce::Result saveAsDefault();

    juce::String copySound() const;           // o som inteiro como texto, para a area de transferencia
    juce::Result pasteSound (const juce::String&);
    static bool holdsSound (const juce::String& text) { return text.trimStart().startsWith ("ES3 preset"); }

    // ---- presets do ES2 (.pst)
    // Converte e carrega. Os avisos dizem o que e aproximado; um relatorio com todos os valores do arquivo fica na
    // pasta "Relatorios PST", para que nada se perca.
    juce::Result loadPst (const juce::File&, juce::StringArray& notes, bool withReport = true);
    juce::Result savePst (const juce::File&, juce::StringArray& notes);

    // ---- pastas, ZIPs e soundbanks: tudo vai para uma aba com o nome do que foi importado
    struct ImportSummary
    {
        int converted = 0, copied = 0, existing = 0, approximate = 0;      // .pst convertidos, .es3 copiados, ja presentes, com avisos
        juce::StringArray folders, failures;
        std::array<bool, es3::kNumSynths> synths {};                       // de quais sintetizadores vieram
        juce::File report, last;                                           // last: o ultimo preset gravado ou ja presente
        juce::String log;
        int total() const { return converted + copied + existing; }
    };
    void importFrom (const ImportSource&, ImportSummary&);
    void importFiles (const juce::Array<juce::File>&, ImportSummary&);
    void finish (ImportSummary&);                                          // relatorio e nova leitura da pasta

    // Quais UIs os presets que ja estavam na pasta liberam. So le o comeco de cada arquivo, uma vez, e alguns por chamada: chame de novo
    // enquanto devolver true.
    bool lookForSynths (std::array<bool, es3::kNumSynths>& found, int files);

    juce::StringArray soundbanks() const;                                  // pastas de primeiro nivel
    juce::Result createSoundbank (const juce::String& name, bool withCurrentSound);
    juce::Result exportSoundbank (const juce::String& folder, const juce::File& destination, int& count);

private:
    void apply (const es3::Preset&, const juce::String& name, const juce::String& category, bool factory, const juce::String& location);
    void start();                                                          // preset padrao ou som inicial
    const es3::Preset* originalOf (const juce::String& location) const;
    void scanFactory (const juce::File&, const juce::String& path, Folder&);
    int setOf (size_t factoryPreset) const;
    void startWith (es3::Preset, const juce::String& name, const juce::String& category, bool factory, const juce::String& location);
    void add (const ImportSource&, const ImportSource::Item&, const juce::String& folder, ImportSummary&);
    void addPresets (const juce::MemoryBlock&, const juce::String& what, const juce::String& folder, const juce::String& stem, bool isBank, ImportSummary&);
    void addPst (const juce::MemoryBlock&, const juce::String& what, const juce::String& folder, const juce::String& stem, ImportSummary&);
    void scan (const juce::File&, const juce::String& path, Folder&, int depth);
    void scanBank (const juce::File&, const juce::String& path, Folder&);
    const std::vector<es3::Preset>& bankFile (const juce::File&);
    es3::Preset currentPreset (const juce::String& name, const juce::String& category) const;
    std::map<juce::String, juce::String> delivered() const;                // o que esta pasta ja recebeu: nome -> resumo do conteudo
    int lastDelivered (const std::map<juce::String, juce::String>&) const; // a ultima colecao que esta pasta ja recebeu, ou -1

    ES3Processor& processor;
    std::vector<es3::Preset> factoryPresets;                               // as duas colecoes, uma depois da outra
    std::array<size_t, kFactorySets> firstOfSet {};
    std::array<std::map<juce::String, int>, kFactorySets> originals;       // "categoria/nome", nos dois idiomas -> posicao em factoryPresets
    std::vector<Entry> list;
    std::array<Folder, kFactorySets> factoryRoots;
    Folder userRoot;
    struct BankFile { juce::File file; juce::Time time; juce::int64 size = 0; std::vector<es3::Preset> presets; };
    std::vector<BankFile> bankFiles;                                       // .es3bank ja lidos
    std::set<juce::String> examined;                                       // para lookForSynths
    size_t examinedUpTo = 0;
};
