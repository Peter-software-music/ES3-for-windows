// Digiwaves importadas pelo usuario. Tudo o que estiver em Documentos\ES3\Digiwaves aparece no menu com a mesma
// organizacao de pastas do Explorador de Arquivos. Uma unica copia atende todas as janelas do ES3.
//
// As ondas do ES2 sao reconhecidas pelos nomes, em qualquer pasta, e formam um banco proprio ("es2") na ordem
// original: e nele que os presets ".pst" procuram suas ondas, e ele passa a ser o banco padrao dos sons novos.
// Quem usa as ondas (cada ES3 aberto) e avisado quando a pasta muda, mesmo com a janela fechada.
//
// Arquivos com o nome de uma onda basica (sine, triangle, saw, square, pulse) nao sao Digiwaves: eles tomam o lugar das
// ondas do proprio ES3 e ficam fora do menu. Pastas ou arquivos com o nome de outro sintetizador da familia ("ES1", "ES M",
// "ESP saw.wav"...) formam um conjunto para cada um. Qual deles toca se escolhe em Avancado > Som.
//
// As ondas nativas tambem sao arquivos, gravados uma vez em "Digiwaves do ES3". Trocar o conteudo de um deles troca a onda;
// apagar, mover ou renomear muda o menu. Um preset nunca fica sem som: o que falta no disco vem de dentro do programa.
#pragma once

#include <map>
#include <memory>

#include <juce_events/juce_events.h>

#include "ImportSource.h"
#include "Settings.h"
#include "dsp/BasicWaves.h"
#include "dsp/DigiwaveImport.h"
#include "presets/Family.h"

class DigiwaveLibrary final : public juce::ChangeBroadcaster
{
public:
    struct Wave
    {
        juce::String name;                  // como aparece no menu
        es3::DigiwaveRef ref;               // como os presets se referem a ela
        juce::File file;
        bool own = false;                   // copia intacta de uma onda nativa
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

    Folder tree() const;                    // so as importadas
    Folder native() const;                  // as nativas que estao na pasta, com o que mais houver nela
    Tables nativeTables();                  // vazio: todas como vieram, e o motor usa as de dentro do programa
    juce::Result installNative (bool restore = false, int* written = nullptr);          // como PresetManager::installFactory
    bool hasEs2() const;
    Found find (const es3::DigiwaveRef&);   // le e analisa as ondas na primeira vez; nunca no thread de audio
    using Basic = std::shared_ptr<const es3::BasicWaves>;
    Basic basicWaves (es3::Synth origin = es3::Synth::Es3);     // para um preset desta origem; vazio: as do proprio ES3
    juce::StringArray basicNames (es3::Synth = es3::Synth::Es2) const;      // as formas encontradas, em uso ou nao, no idioma atual. Es2: as sem outro nome
    bool hasWavesOf (es3::Synth) const;     // qualquer onda dele, basica ou nao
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
    void takeNative();
    juce::File nativeRecord() const;
    void readNativeRecord();
    int nativeContent (const juce::File&);                       // de qual onda nativa este arquivo e uma copia intacta, ou -1
    void settle (ImportResult&);
    Found lookUp (const es3::DigiwaveRef&);
    Tables load (const juce::String& key, const std::vector<Wave>&, bool isEs2);

    juce::SharedResourcePointer<Settings> settings;
    juce::CriticalSection lock;
    Folder root;
    Folder nativeFolder;                                        // titulo vazio: ainda nao foram gravadas
    std::array<Wave, (size_t) es3::kNumDigiwaves> changed;      // arquivos com o nome de uma nativa e outro conteudo
    struct Delivered { juce::String print; juce::int64 time = 0; };
    std::map<juce::String, Delivered> delivered;                // nome -> como o arquivo foi gravado
    std::map<juce::String, std::pair<juce::int64, int>> contents;       // arquivos ja conferidos: caminho -> data e onda nativa
    Tables nativeBank;
    juce::uint64 nativePrint = 0;
    using Shapes = std::array<Wave, (size_t) es3::kNumBasicWaves>;
    std::array<Shapes, (size_t) es3::kNumSynths> basic;         // a escolhida para cada forma; sem nome = nenhuma
    std::array<bool, (size_t) es3::kNumSynths> present {};
    std::vector<Wave> hidden;                                   // ondas basicas fora do menu; um preset antigo pode usa-las como Digiwave
    juce::Array<juce::File> recognised;                         // todos os arquivos de ondas basicas, em uso ou nao
    std::array<std::pair<juce::uint64, Basic>, (size_t) es3::kNumSynths> basicTables;
    std::vector<Wave> es2;                              // as reconhecidas, em qualquer pasta
    std::map<std::string, std::vector<Wave>> banks;     // caminho da pasta -> as demais ondas dela
    std::map<juce::String, Cached> cache;
    std::map<juce::String, juce::int64> unreadable;     // arquivos que nao servem, com a data em que foram tentados
    juce::uint64 print = 0;
    std::atomic<int> counter { 0 };
};
