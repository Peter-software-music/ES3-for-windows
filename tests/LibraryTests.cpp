// Presets, soundbanks e Digiwaves do usuario: importar, organizar em pastas, exportar e acompanhar o que muda no disco.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <complex>
#include <thread>

#include "PluginTestTools.h"

namespace P = es3::P;
using Catch::Approx;
using namespace es3::test;
using juce::File;

namespace
{
const PresetManager::Entry* entryNamed (PresetManager& m, const juce::String& name)
{
    for (const auto& e : m.entries()) if (! e.factory && e.name == name) return &e;
    return nullptr;
}
bool open (PresetManager& m, const juce::String& name)
{
    const auto& list = m.entries();
    for (size_t i = 0; i < list.size(); ++i) if (! list[i].factory && list[i].name == name) return m.load ((int) i).wasOk();
    return false;
}
juce::StringArray titles (const std::vector<PresetManager::Folder>& folders)
{
    juce::StringArray t;
    for (const auto& f : folders) t.add (f.title);
    return t;
}
const PresetManager::Folder& tab (const PresetManager::Folder& in, const juce::String& title)
{
    for (const auto& f : in.folders) if (f.title == title) return f;
    FAIL ("aba ausente: " << title);
    return in;
}
File makeZip (const File& target, const std::vector<std::pair<juce::String, std::vector<std::uint8_t>>>& entries)
{
    juce::ZipFile::Builder b;
    for (const auto& [name, data] : entries) b.addEntry (std::make_unique<juce::MemoryInputStream> (data.data(), data.size(), true), 6, name, juce::Time::getCurrentTime());
    target.getParentDirectory().createDirectory();
    juce::FileOutputStream out (target);
    b.writeToStream (out, nullptr);
    return target;
}

// Tudo o que ha em uma pasta: caminhos e o resumo de cada conteudo
std::map<juce::String, juce::int64> everythingIn (const File& folder)
{
    std::map<juce::String, juce::int64> all;
    for (const auto& f : folder.findChildFiles (File::findFilesAndDirectories, true)) all[userfolder::relativePath (f, folder)] = f.isDirectory() ? 0 : f.loadFileAsString().hashCode64();
    return all;
}
juce::StringArray pathsIn (const File& folder) { juce::StringArray p; for (const auto& [path, content] : everythingIn (folder)) p.add (path); return p; }

const juce::String kListName ("Presets de fabrica.txt");
const juce::String kFormerName (utf8 ("Presets de fábrica do ES3"));                          // o nome da primeira colecao ate a 1.5.4

// Deixa a pasta como a 1.5.4 a deixava (ou a 1.5.3, com uma colecao so): outro nome na primeira pasta, o Aliasing em 50% e a lista ao lado das preferencias
void asBefore (int sets)
{
    const auto presets = userfolder::presets();
    presets.getChildFile ("Factory presets 1").moveFileTo (presets.getChildFile (kFormerName));
    if (sets < 2) presets.getChildFile ("Factory presets 2").deleteRecursively();
    juce::StringArray list (presets.getFullPathName());
    for (const auto& f : presets.findChildFiles (File::findFiles, true, "*.es3"))
    {
        juce::StringArray text;
        juce::String name;
        for (const auto& line : juce::StringArray::fromLines (f.loadFileAsString()))
        {
            if (line.startsWith ("name = ")) name = line.fromFirstOccurrenceOf (" = ", false, false);
            text.add (line.startsWith ("format = ") ? juce::String ("format = 4") : line.startsWith ("aliasing = ") ? juce::String ("aliasing = 0.5") : line);
        }
        const auto whole = text.joinIntoString ("\n");
        f.replaceWithData (whole.toRawUTF8(), whole.getNumBytesAsUTF8());
        list.add (juce::String::toHexString (whole.hashCode64()) + " " + name);
    }
    REQUIRE (Settings::file().getSiblingFile (kListName).replaceWithText (list.joinIntoString ("\n") + "\n"));
    REQUIRE (userfolder::root().getChildFile (kListName).deleteFile());
}

// Qual harmonico domina o som do oscilador 1 sozinho: diz qual das ondas de "singleCycle" esta tocando.
int harmonicHeard (ES3Processor& p, float wave = 0.0f)          // 0 = Digiwave
{
    const auto before = p.getPatch();
    auto q = before;
    q[P::Osc1On] = 1; q[P::Osc2On] = 0; q[P::Osc3On] = 0; q[P::FltOn] = 0; q[P::Osc1Coarse] = 0; q[P::Osc1Fine] = 0; q[P::Tune] = 0;
    q[P::Osc1Wave] = wave; q[P::Aliasing] = 0; q[P::Analog] = 0; q[P::SineLevel] = 0; q[P::DistAmount] = 0; q[P::ModFxIntensity] = 0; q[P::VecMode] = 0;
    for (int i = 0; i < es3::kNumRouters; ++i) q[P::router (i, P::RTarget)] = 0;
    p.setPatch (q);
    p.setPlayConfigDetails (0, 2, 48000.0, 4800);
    p.prepareToPlay (48000.0, 4800);
    juce::AudioBuffer<float> b (2, 4800);
    juce::MidiBuffer m;
    m.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
    for (int i = 0; i < 4; ++i) { p.processBlock (b, m); m.clear(); }
    int best = 0;
    double top = 1.0e-4;
    for (int h = 1; h <= 41; ++h)
    {
        std::complex<double> sum;
        for (int i = 0; i < 4800; ++i) sum += (double) b.getSample (0, i) * std::polar (1.0, -2.0 * juce::MathConstants<double>::pi * es3::noteToHz (36) * h * i / 48000.0);
        if (std::abs (sum) / 2400.0 > top) { top = std::abs (sum) / 2400.0; best = h; }
    }
    p.setPatch (before);
    return best;
}
}

// ==================================================================== presets do usuario
TEST_CASE ("Presets do usuario: salvar, listar, reabrir e recusar arquivo danificado", "[plugin][presets]")
{
    OwnFolder own;
    ES3Processor a, b;
    a.param (P::Flt1Res).setFromUi (0.77f);
    a.setPresetInfo ({ "x", {}, false, { { "novo_parametro", "7" } }, "Autora", "Descricao", {} });
    const auto file = userfolder::presets().getChildFile (utf8 ("Meus sons/Som de Avião.es3"));
    REQUIRE (a.presets().save (file).wasOk());
    CHECK (a.presets().currentFile() == file);
    CHECK (a.presetInfo().category == "Meus sons");
    CHECK_FALSE (a.isEdited());

    b.presets().rescan();
    REQUIRE (open (b.presets(), utf8 ("Som de Avião")));
    CHECK (b.param (P::Flt1Res).get() == Approx (0.77f));
    CHECK (b.presetInfo().name == utf8 ("Som de Avião"));
    CHECK (b.presetInfo().unknown.size() == 1);
    CHECK (b.presetInfo().author == "Autora");
    CHECK (b.presetInfo().comment == "Descricao");

    file.replaceWithText ("isto nao e um preset");
    CHECK (b.presets().loadFile (file).failed());
    CHECK (b.param (P::Flt1Res).get() == Approx (0.77f));
    CHECK (b.presets().loadFile (own.outside.getChildFile ("ausente.es3")).failed());
}

TEST_CASE ("Presets de fabrica como arquivos: o que o usuario muda na pasta vale, e so volta se ele pedir", "[plugin][presets][fabrica]")
{
    OwnFolder own;
    constexpr int kSecond = 42, kAll = 83 + kSecond;                               // Factory presets 2 e uma pasta ao lado, tratada do mesmo jeito
    const auto secondFolder = userfolder::presets().getChildFile ("Factory presets 2");
    const auto folder = userfolder::presets().getChildFile ("Factory presets 1");
    auto files = [] (const File& f) { return f.getNumberOfChildFiles (File::findFiles, "*.es3") + [&] { int n = 0; for (const auto& s : f.findChildFiles (File::findDirectories, false)) n += s.getNumberOfChildFiles (File::findFiles, "*.es3"); return n; }(); };
    auto count = [] (const PresetManager& m) { int n = 0; for (const auto& e : m.entries()) n += e.original >= 0 ? 1 : 0; return n; };
    ES3Processor p;
    auto& m = p.presets();
    const auto before = titles (m.factory().folders);
    juce::StringArray names;
    for (const auto& e : m.entries()) names.add (e.name);
    CHECK (count (m) == kAll);
    CHECK_FALSE (folder.exists());                                                 // so uma janela aberta grava arquivos

    int written = 0;
    REQUIRE (m.installFactory (false, &written).wasOk());
    CHECK (written == kAll);
    CHECK (files (folder) == 83);
    CHECK (files (secondFolder) == kSecond);
    CHECK (m.factory (1).title == "Factory presets 2");
    CHECK (titles (m.factory (1).folders).contains (utf8 ("Impactos e subidas")));
    CHECK (titles (m.factory().folders) == before);                                // o menu continua igual: mesma ordem, mesmos nomes
    juce::StringArray now;
    for (const auto& e : m.entries()) { now.add (e.name); CHECK_FALSE (e.factory); CHECK (e.file.existsAsFile()); }
    CHECK (now == names);
    CHECK (titles (m.user().folders).isEmpty());

    // cada arquivo e um preset comum e soa como o de dentro do programa
    for (int i = 0; i < (int) m.entries().size(); ++i)
    {
        REQUIRE (m.load (i).wasOk());
        CHECK (m.currentIndex() == i);
        CHECK (m.currentFile() == m.entries()[(size_t) i].file);
        CHECK (p.presetInfo().unknown.empty());
    }
    {
        const WithSettings english ([] (Settings::Values& v) { v.language = Settings::LanguageChoice::English; });
        m.rescan();
        CHECK (m.factory().title == "Factory presets 1");                          // as categorias mudam no menu; os arquivos ficam onde estao
        CHECK (titles (m.factory().folders).contains ("Modulation"));
        CHECK (files (folder) == 83);
        written = 0;
        CHECK (m.installFactory (false, &written).wasOk());
        CHECK (written == 0);
    }
    m.rescan();

    // apagar, editar, renomear e mover: uma nova janela nao desfaz nada
    const auto category = folder.findChildFiles (File::findDirectories, false).getFirst();
    auto inside = category.findChildFiles (File::findFiles, false, "*.es3");
    inside.sort();
    REQUIRE (inside.size() >= 4);
    const auto deleted = inside[0], edited = inside[1], renamed = inside[2], moved = inside[3];
    deleted.deleteFile();
    edited.replaceWithText ("ES3 preset\nname = x\nvolume = -17\n");
    renamed.moveFileTo (category.getChildFile ("Meu nome.es3"));
    const auto other = userfolder::presets().getChildFile ("Favoritos").getChildFile (moved.getFileName());
    other.getParentDirectory().createDirectory();
    moved.moveFileTo (other);
    written = 0;
    REQUIRE (m.installFactory (false, &written).wasOk());
    m.rescan();
    CHECK (written == 0);
    CHECK_FALSE (deleted.exists());
    CHECK_FALSE (renamed.exists());
    CHECK_FALSE (moved.exists());
    CHECK (edited.loadFileAsString().contains ("-17"));
    CHECK (count (m) == kAll - 3);
    CHECK (titles (m.user().folders) == juce::StringArray ("Favoritos"));
    REQUIRE (open (m, "Meu nome"));
    CHECK (m.currentFile() == category.getChildFile ("Meu nome.es3"));
    REQUIRE (m.loadFile (edited).wasOk());
    CHECK (p.param (P::Volume).get() == Approx (-17));

    // uma versao nova do ES3 atualiza so o que ninguem mexeu
    const auto record = userfolder::root().getChildFile (kListName);
    auto lines = juce::StringArray::fromLines (record.loadFileAsString());
    auto summary = [] (const juce::String& text) { return juce::String::toHexString (text.hashCode64()); };
    const juce::String old = "ES3 preset\nname = de uma versao anterior\n";
    const auto untouched = inside[1].getSiblingFile (inside[inside.size() - 1].getFileName());
    int changed = 0;
    for (auto& line : lines)
        if (const auto name = line.fromFirstOccurrenceOf (" ", false, false); name.isNotEmpty())
            if (userfolder::legalName (name) + ".es3" == untouched.getFileName() || userfolder::legalName (name) + ".es3" == edited.getFileName()) { line = summary (old) + " " + name; ++changed; }
    REQUIRE (changed == 2);
    record.replaceWithText (lines.joinIntoString ("\n"));
    put (untouched, old.toStdString());
    written = 0;
    REQUIRE (m.installFactory (false, &written).wasOk());
    CHECK (written == 1);
    CHECK_FALSE (untouched.loadFileAsString().contains ("anterior"));
    CHECK (edited.loadFileAsString().contains ("-17"));

    // pedir de volta: os que faltam e os editados voltam; os que ele moveu ou renomeou continuam onde estao
    written = 0;
    REQUIRE (m.installFactory (true, &written).wasOk());
    CHECK (written == 4);
    CHECK (count (m) == kAll);
    CHECK (other.existsAsFile());
    CHECK (category.getChildFile ("Meu nome.es3").existsAsFile());
    CHECK_FALSE (edited.loadFileAsString().contains ("-17"));

    // apagar a pasta inteira dos presets de fabrica tambem vale: ela some do menu
    folder.deleteRecursively();
    REQUIRE (m.installFactory().wasOk());
    m.rescan();
    CHECK_FALSE (folder.exists());
    CHECK (m.factory().folders.empty());
    CHECK (count (m) == kSecond);
    secondFolder.deleteRecursively();
    REQUIRE (m.installFactory().wasOk());
    m.rescan();
    CHECK_FALSE (secondFolder.exists());
    CHECK (count (m) == 0);
    written = 0;
    REQUIRE (m.installFactory (true, &written).wasOk());                           // Restaurar devolve as duas
    CHECK (files (folder) + files (secondFolder) >= kAll - 2);
}

TEST_CASE ("Atualizar o ES3 nao mexe na organizacao das pastas de presets: so uma colecao nova traz uma pasta nova", "[plugin][presets][fabrica]")
{
    const auto oldList = [] { return Settings::file().getSiblingFile (kListName); };
    const auto newList = [] { return userfolder::root().getChildFile (kListName); };
    OwnFolder own;
    oldList().deleteFile();
    ES3Processor p;
    auto& m = p.presets();
    const auto presets = userfolder::presets();
    REQUIRE (m.installFactory().wasOk());
    CHECK (presets.getChildFile ("Factory presets 1").isDirectory());
    CHECK (newList().existsAsFile());                                              // a lista fica junto das pastas que ela descreve
    CHECK_FALSE (oldList().exists());
    const auto fresh = everythingIn (presets);

    SECTION ("quem nao mudou nada continua com as mesmas pastas, e os sons corrigidos")
    {
        asBefore (2);
        const auto before = pathsIn (presets);
        int written = 0;
        REQUIRE (m.installFactory (false, &written).wasOk());
        CHECK (pathsIn (presets) == before);
        CHECK (presets.getChildFile (kFormerName).isDirectory());
        CHECK_FALSE (presets.getChildFile ("Factory presets 1").exists());
        for (const auto& [path, content] : everythingIn (presets)) { INFO (path); CHECK (content == fresh.at (path.replace (kFormerName, "Factory presets 1"))); }
        CHECK (newList().existsAsFile());
        CHECK (m.factory().title == kFormerName);                                  // a aba tem o nome que a pasta ja tinha
        CHECK (titles (m.user().folders).isEmpty());

        // um projeto feito onde a pasta tem outro nome, ou outro idioma, encontra o preset
        for (const char* place : { "Presets de fábrica do ES3/Filtros/", "ES3 Factory Presets/Filters/", "Factory presets 1/Filtros/" })
        {
            const auto& filters = tab (m.factory(), "Filtros");
            auto info = p.presetInfo();
            info.factory = false;
            info.location = utf8 (place) + m.entries()[(size_t) filters.presets[1]].file.getFileName();
            p.setPresetInfo (info);
            INFO (place);
            CHECK (m.currentIndex() == filters.presets[1]);
        }
        written = 0;
        REQUIRE (m.installFactory (false, &written).wasOk());
        CHECK (written == 0);
        REQUIRE (m.installFactory (true, &written).wasOk());                       // restaurar usa a pasta que ja existe
        CHECK (pathsIn (presets) == before);
    }
    SECTION ("quem organizou do seu jeito encontra tudo como deixou")
    {
        asBefore (2);
        const auto first = presets.getChildFile (kFormerName), second = presets.getChildFile ("Factory presets 2");
        REQUIRE (first.getChildFile ("Filtros").moveFileTo (presets.getChildFile ("Meus filtros")));
        REQUIRE (first.getChildFile ("Sync").deleteRecursively());
        REQUIRE (first.moveFileTo (presets.getChildFile ("Exemplos")));
        REQUIRE (second.getChildFile ("Pads").getChildFile ("Preferidos").createDirectory().wasOk());
        for (const auto& f : second.getChildFile ("Leads").findChildFiles (File::findFiles, false)) REQUIRE (f.moveFileTo (second.getChildFile ("Pads/Preferidos").getChildFile (f.getFileName())));
        const auto edited = second.getChildFile ("Baixos").findChildFiles (File::findFiles, false).getFirst();
        REQUIRE (edited.replaceWithText ("ES3 preset\nformat = 4\nname = x\nvolume = -17\n"));

        // com a lista, sem ela (desinstalar a 1.5.4 a apagava) e com a pasta das colecoes dentro de outra
        const int kind = GENERATE (0, 1, 2);
        CAPTURE (kind);
        if (kind > 0) REQUIRE (oldList().deleteFile());
        if (kind > 1) { REQUIRE (presets.getChildFile ("Antigos").createDirectory().wasOk()); REQUIRE (second.moveFileTo (presets.getChildFile ("Antigos/Factory presets 2"))); }
        const auto before = pathsIn (presets);
        for (int i = 0; i < 2; ++i)
        {
            REQUIRE (m.installFactory().wasOk());
            CHECK (pathsIn (presets) == before);
        }
        if (kind < 2) CHECK (edited.loadFileAsString().contains ("-17"));
        CHECK (newList().existsAsFile());
        CHECK (titles (m.user().folders).contains ("Exemplos"));
        CHECK (titles (m.user().folders).contains ("Meus filtros"));
        CHECK (m.factory().folders.empty());

        REQUIRE (presets.deleteRecursively());                                     // a pasta inteira apagada: comeca de novo
        REQUIRE (m.installFactory().wasOk());
        CHECK (everythingIn (presets) == fresh);
    }
    SECTION ("uma colecao que a pasta ainda nao tem vem inteira, ao lado, e o resto fica igual")
    {
        asBefore (1);
        put (presets.getChildFile ("Meus sons/Um.es3"), "ES3 preset\nname = Um\n");
        REQUIRE (presets.getChildFile (kFormerName).getChildFile ("Efeitos").deleteRecursively());
        if (GENERATE (true, false)) REQUIRE (oldList().deleteFile());
        const auto before = pathsIn (presets);
        REQUIRE (m.installFactory().wasOk());
        auto expected = before;
        for (const auto& [path, content] : fresh) if (path.startsWith ("Factory presets 2")) expected.add (path);
        expected.sort (false);
        auto now = pathsIn (presets);
        now.sort (false);
        CHECK (now == expected);
        CHECK (now.size() > before.size() + 40);
        CHECK (m.factory (1).folders.size() >= 5);
    }
}

TEST_CASE ("Menu de presets: os de fabrica com as categorias, e cada pasta do usuario em sua propria aba", "[plugin][presets]")
{
    OwnFolder own;
    const std::string sound = "ES3 preset\nname = x\nvolume = -3\n";
    for (const char* path : { "Banco A/Bass/Um.es3", "Banco A/Bass/Dois.es3", "Banco A/Pads/Tres.es3", "Banco A/Solto.es3", "Banco B/10.es3", "Banco B/9.es3", "Sem pasta.es3", "Banco B/.oculto/x.es3", "Banco B/leia-me.txt" })
        put (userfolder::presets().getChildFile (path), sound);
    userfolder::presets().getChildFile ("Vazia").createDirectory();

    ES3Processor p;
    auto& m = p.presets();
    CHECK (m.factory().title == "Factory presets 1");
    CHECK (titles (m.factory().folders).contains ("Sync"));
    CHECK (titles (m.factory().folders).contains (utf8 ("Modulação")));
    size_t factory = 0;
    for (const auto& f : m.factory().folders) { CHECK (f.folders.empty()); CHECK_FALSE (f.presets.empty()); factory += f.presets.size(); }
    CHECK (factory == 83);

    CHECK (titles (m.user().folders) == juce::StringArray ("Banco A", "Banco B", "Vazia"));       // nenhuma aba "Bass" ou "Pads" no primeiro nivel
    CHECK (titles (tab (m.user(), "Banco A").folders) == juce::StringArray ("Bass", "Pads"));
    CHECK (tab (m.user(), "Banco A").presets.size() == 1);
    const auto& second = tab (m.user(), "Banco B");
    REQUIRE (second.presets.size() == 2);
    CHECK (m.entries()[(size_t) second.presets[0]].name == "9");                                  // ordem natural: 9 antes de 10
    CHECK (second.folders.empty());
    REQUIRE (m.user().presets.size() == 1);
    CHECK (m.entries()[(size_t) m.user().presets[0]].name == "Sem pasta");

    {
        const WithSettings english ([] (Settings::Values& v) { v.language = Settings::LanguageChoice::English; });
        m.rescan();
        CHECK (titles (m.factory().folders).contains ("Modulation"));
        CHECK_FALSE (titles (m.factory().folders).contains (utf8 ("Modulação")));
        CHECK (titles (m.user().folders).contains ("Banco A"));                                   // o que e do usuario nao muda de nome
    }
    m.rescan();

    // apagar, renomear e mover no Explorador muda o menu; as setas percorrem a lista na mesma ordem
    userfolder::presets().getChildFile ("Banco A").moveFileTo (userfolder::presets().getChildFile ("Renomeado"));
    userfolder::presets().getChildFile ("Banco B").deleteRecursively();
    m.rescan();
    CHECK (titles (m.user().folders) == juce::StringArray ("Renomeado", "Vazia"));
    m.reset();
    m.step (-1);
    CHECK (p.presetInfo().name == "Sem pasta");
    m.step (1);
    CHECK (p.presetInfo().factory);
}

TEST_CASE ("Presets do ES2: abrir um .pst e converter uma pasta inteira", "[plugin][presets][pst]")
{
    OwnFolder own;
    PstBuilder one, two, foreign;
    one[36] = -11; two[36] = -12; two[10] = 0; two[11] = 40; foreign.pluginId = 99;
    using Format = PstBuilder::Format;
    const auto single = put (own.outside.getChildFile (utf8 ("ES2 do João/01 Solos/Primeiro ç.pst")), one.build (Format::Little));
    put (own.outside.getChildFile (utf8 ("ES2 do João/02 Bases/Segundo.pst")), two.build (Format::Big));
    put (own.outside.getChildFile (utf8 ("ES2 do João/Terceiro.pst")), one.build (Format::Oldest));
    const auto wrong = put (own.outside.getChildFile (utf8 ("ES2 do João/02 Bases/Outro plugin.pst")), foreign.build (Format::Little));

    ES3Processor p;
    auto& m = p.presets();
    juce::StringArray notes;
    REQUIRE (m.loadPst (single, notes).wasOk());
    CHECK (notes.isEmpty());
    CHECK (p.param (P::Volume).get() == Approx (-11));
    CHECK (p.presetInfo().name == utf8 ("Primeiro ç"));
    CHECK (userfolder::reports().getNumberOfChildFiles (File::findFiles) == 1);
    CHECK (m.loadPst (wrong, notes).failed());
    CHECK (p.param (P::Volume).get() == Approx (-11));

    auto import = [&] (const File& what) { PresetManager::ImportSummary s; m.importFrom (ImportSource (what), s); m.finish (s); return s; };
    const auto folder = own.outside.getChildFile (utf8 ("ES2 do João"));
    auto sum = import (folder);
    CHECK (sum.converted == 3); CHECK (sum.existing == 0); CHECK (sum.approximate == 1); CHECK (sum.failures.size() == 1);
    CHECK (sum.folders == juce::StringArray (utf8 ("ES2 do João")));
    CHECK (sum.report.existsAsFile());
    CHECK (titles (m.user().folders) == juce::StringArray (utf8 ("ES2 do João")));                    // tudo em uma aba com o nome da pasta
    CHECK (titles (m.user().folders[0].folders) == juce::StringArray ("01 Solos", "02 Bases"));
    const auto converted = userfolder::presets().getChildFile (utf8 ("ES2 do João/02 Bases/Segundo.es3"));
    REQUIRE (converted.existsAsFile());
    REQUIRE (open (m, "Segundo"));
    CHECK (p.param (P::Volume).get() == Approx (-12));
    CHECK (p.presetInfo().comment.contains ("Digiwaves"));

    // repetir nao duplica; um preset que o usuario mudou depois nao e sobrescrito
    sum = import (folder);
    CHECK (sum.converted == 0); CHECK (sum.existing == 3);
    put (converted, std::string ("ES3 preset\nname = Segundo\nvolume = -1\n"));
    sum = import (folder);
    CHECK (sum.converted == 1); CHECK (sum.existing == 2);
    CHECK (converted.loadFileAsString().contains ("volume = -1"));
    CHECK (converted.getSiblingFile ("Segundo (2).es3").existsAsFile());
}

TEST_CASE ("Um .pst deixado na pasta pelo Explorador aparece no menu e e convertido ao abrir", "[plugin][presets][pst]")
{
    OwnFolder own;
    const auto folder = userfolder::presets().getChildFile ("Do Mac");
    for (int i = 1; i <= 3; ++i) put (folder.getChildFile ("Som " + juce::String (i) + ".pst"), pstWithWave (i, -10.0f - (float) i));
    put (folder.getChildFile ("SOM 2.es3"), std::string ("ES3 preset\nname = x\nvolume = -1\n"));
    const auto broken = put (folder.getChildFile ("Quebrado.pst"), std::string ("isto nao e um preset"));

    ES3Processor p;
    auto& m = p.presets();
    auto names = [&] { juce::StringArray n; for (int i : tab (m.user(), "Do Mac").presets) n.add (m.entries()[(size_t) i].name); return n; };
    CHECK (names() == juce::StringArray ("Quebrado", "Som 1", "SOM 2", "Som 3"));                 // o "Som 2" ja convertido aparece uma vez so

    REQUIRE (open (m, "Som 1"));
    CHECK (p.param (P::Volume).get() == Approx (-11));
    CHECK (p.presetInfo().location == "Do Mac/Som 1.pst");
    CHECK (p.presetInfo().comment.contains ("Digiwaves"));
    CHECK (m.currentFile() == File());                                                            // "Salvar" nunca grava por cima do .pst
    CHECK_FALSE (userfolder::reports().exists());                                                 // percorrer a lista nao cria arquivos
    m.step (1);
    CHECK (p.param (P::Volume).get() == Approx (-1));
    m.step (1);
    CHECK (p.param (P::Volume).get() == Approx (-13));
    CHECK_FALSE (open (m, "Quebrado"));
    CHECK (p.param (P::Volume).get() == Approx (-13));

    // exportado, o soundbank leva tambem os .pst, ja convertidos
    const auto exported = own.outside.getChildFile ("Do Mac.es3bank");
    int count = 0;
    CHECK (m.exportSoundbank ("Do Mac", exported, count).failed());                               // avisa do arquivo que nao deu para ler
    CHECK (count == 3);
    broken.deleteFile();
    REQUIRE (m.exportSoundbank ("Do Mac", exported, count).wasOk());
    CHECK (count == 3);
    std::string error;
    const auto text = exported.loadFileAsString().toStdString();
    const auto inside = es3::readPresets (text, error);
    REQUIRE (inside.size() == 3);
    CHECK (inside[0].name == "Som 1");
    CHECK (inside[0].patch[P::Volume] == Approx (-11));
    CHECK (inside[1].patch[P::Volume] == Approx (-1));
}

TEST_CASE ("ZIP: a pasta de dentro da o nome, arquivos do macOS e caminhos perigosos ficam de fora", "[plugin][presets][importar]")
{
    OwnFolder own;
    PstBuilder b;
    const auto pst = b.build (PstBuilder::Format::Little);
    const std::vector<std::uint8_t> junk { 1, 2, 3 };
    const auto zip = makeZip (own.outside.getChildFile ("baixado (1).zip"), {
        { "Colecao/Leads/Som.pst", pst }, { "Colecao/Leads/._Som.pst", junk }, { "Colecao/.DS_Store", junk }, { "__MACOSX/Colecao/Leads/._Som.pst", junk },
        { "Colecao/Leads/Som 2.pst", pst }, { "../../fora.pst", pst }, { "Colecao/texto.txt", junk } });
    ES3Processor p;
    PresetManager::ImportSummary s;
    p.presets().importFrom (ImportSource (zip), s);
    p.presets().finish (s);
    CHECK (s.converted == 2);
    CHECK (s.failures.isEmpty());
    CHECK (userfolder::presets().getChildFile ("Colecao/Leads/Som.es3").existsAsFile());
    CHECK (own.base.findChildFiles (File::findFiles, true, "fora.*").isEmpty());

    const auto flat = makeZip (own.outside.getChildFile ("Meu ZIP.zip"), { { "a.pst", pst }, { "Sub/b.pst", pst } });
    PresetManager::ImportSummary t;
    p.presets().importFrom (ImportSource (flat), t);
    p.presets().finish (t);
    CHECK (userfolder::presets().getChildFile ("Meu ZIP/a.es3").existsAsFile());
    CHECK (userfolder::presets().getChildFile ("Meu ZIP/Sub/b.es3").existsAsFile());

    put (own.outside.getChildFile ("falso.zip"), std::string ("isto nao e um zip"));
    CHECK (ImportSource (own.outside.getChildFile ("falso.zip")).items().empty());
}

TEST_CASE ("Soundbanks: criar, guardar sons, exportar em um arquivo e importar em outro computador", "[plugin][presets][soundbank]")
{
    OwnFolder own;
    const auto exported = own.outside.getChildFile ("Viagem.es3bank");
    {
        ES3Processor p;
        auto& m = p.presets();
        REQUIRE (m.createSoundbank ("Viagem", false).wasOk());
        CHECK (m.createSoundbank ("viagem", false).failed());                                     // no Windows, maiusculas nao diferenciam pastas
        CHECK (m.createSoundbank ("   ", false).failed());
        CHECK (m.soundbanks() == juce::StringArray ("Viagem"));
        int count = 0;
        CHECK (m.exportSoundbank ("Viagem", exported, count).failed());                           // ainda vazio
        CHECK_FALSE (exported.exists());

        for (int i = 0; i < 3; ++i)
        {
            p.param (P::Volume).setFromUi (-10.0f - (float) i);
            REQUIRE (m.save (userfolder::presets().getChildFile ("Viagem").getChildFile (i == 2 ? "Graves/Som 3.es3" : "Som " + juce::String (i + 1) + ".es3")).wasOk());
        }
        REQUIRE (m.exportSoundbank ("Viagem", exported, count).wasOk());
        CHECK (count == 3);
        CHECK (m.exportSoundbank ("Nao existe", exported, count).failed());
    }
    {
        OwnFolder other;
        ES3Processor p;
        auto& m = p.presets();
        PresetManager::ImportSummary s;
        m.importFiles ({ exported }, s);
        m.finish (s);
        CHECK (s.copied == 3);
        CHECK (titles (m.user().folders) == juce::StringArray ("Viagem"));
        CHECK (titles (m.user().folders[0].folders) == juce::StringArray ("Graves"));
        REQUIRE (open (m, "Som 3"));
        CHECK (p.param (P::Volume).get() == Approx (-12));

        // o proprio arquivo largado na pasta tambem funciona, como uma aba
        userfolder::presets().getChildFile ("Viagem").deleteRecursively();
        exported.copyFileTo (userfolder::presets().getChildFile ("Emprestado.es3bank"));
        m.rescan();
        CHECK (titles (m.user().folders) == juce::StringArray ("Emprestado"));
        CHECK (m.soundbanks().isEmpty());                                                         // nao e uma pasta: nao da para guardar sons dentro
        REQUIRE (open (m, "Som 2"));
        CHECK (p.param (P::Volume).get() == Approx (-11));
        CHECK (m.currentIndex() >= 0);
    }
}

TEST_CASE ("Salvar em .pst e abrir de novo devolve o mesmo som", "[plugin][presets][pst]")
{
    OwnFolder own;
    PstBuilder b;
    b[36] = -9; b[10] = 0; b[11] = 73; b.router (0, 3, 5, 2, 0.1f, 0.6f);
    const auto original = put (own.outside.getChildFile ("Original.pst"), b.build (PstBuilder::Format::Little));
    ES3Processor p, q;
    juce::StringArray notes;
    REQUIRE (p.presets().loadPst (original, notes).wasOk());
    const auto copy = own.outside.getChildFile ("Copia.pst");
    REQUIRE (p.presets().savePst (copy, notes).wasOk());
    REQUIRE (q.presets().loadPst (copy, notes).wasOk());
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        INFO (es3::spec (i).id);
        CHECK (p.param (i).get() == Approx (q.param (i).get()).margin (1e-3).epsilon (1e-3));
    }
    CHECK (q.digiwave (0) == es3::DigiwaveRef { es3::kEs2Bank, es3::es2DigiwaveNames()[73] });      // a onda continua a mesma, importada ou nao
}

TEST_CASE ("Copiar e colar o som leva tudo, inclusive a Digiwave", "[plugin][presets]")
{
    OwnFolder own;
    ES3Processor a, b;
    a.param (P::Flt2Cut).setFromUi (0.123f);
    a.param (P::Osc2Wave).setFromUi (0.0f);
    a.setDigiwave (1, { es3::kEs2Bank, "glas1" });
    const auto text = a.presets().copySound();
    CHECK (PresetManager::holdsSound (text));
    CHECK_FALSE (PresetManager::holdsSound ("um texto qualquer"));
    REQUIRE (b.presets().pasteSound (text).wasOk());
    CHECK (b.param (P::Flt2Cut).get() == Approx (0.123f));
    CHECK (b.digiwave (1) == es3::DigiwaveRef { es3::kEs2Bank, "glas1" });
    CHECK (b.presets().pasteSound ("um texto qualquer").failed());
    CHECK (b.param (P::Flt2Cut).get() == Approx (0.123f));
}

// ==================================================================== Digiwaves
TEST_CASE ("Digiwaves do ES2 importadas viram o padrao, e os .pst ja convertidos passam a achar a onda certa", "[plugin][digiwaves][importar][pst]")
{
    OwnFolder own;
    const int wave = 37;
    const auto pst = put (own.outside.getChildFile ("Som.pst"), pstWithWave (wave));
    ES3Processor before, idle, native;
    CHECK_FALSE (before.digiwaveLibrary().hasEs2());

    // ---- antes de importar: toca uma nativa no lugar, e o preset guarda o nome da onda certa
    juce::StringArray notes;
    REQUIRE (before.presets().loadPst (pst, notes).wasOk());
    CHECK_FALSE (notes.isEmpty());
    const es3::DigiwaveRef right { es3::kEs2Bank, es3::es2DigiwaveNames()[(size_t) wave] };
    CHECK (before.digiwave (0) == right);
    CHECK (before.digiwaveMissing (0));
    const auto converted = userfolder::presets().getChildFile ("ES2/Som.es3");
    REQUIRE (before.presets().save (converted).wasOk());
    CHECK_FALSE (before.isEdited());
    CHECK (idle.digiwave (0).bank.empty());
    native.param (P::Osc1Wave).setFromUi (0.0f);
    native.setDigiwave (0, { {}, es3::digiwaveNames()[4] });                       // o usuario escolheu uma onda nativa: ela continua

    // ---- a pasta e copiada para a do usuario, e todos os ES3 abertos passam a usar as ondas, mesmo sem janela
    const auto source = own.outside.getChildFile ("Digiwaves/ES2");
    putEs2Set (source.getChildFile ("Analog"), 0, 20);
    putEs2Set (source.getChildFile ("DigiWaves"), 20);
    put (source.getChildFile (".DS_Store"), std::string ("x"));
    DigiwaveLibrary::ImportResult result;
    before.digiwaveLibrary().importFrom (ImportSource (own.outside.getChildFile ("Digiwaves")), result);
    CHECK (result.waves == es3::kNumDigiwaves);
    CHECK (result.failures.isEmpty());
    CHECK (result.folders == juce::StringArray ("Digiwaves"));
    CHECK (userfolder::digiwaves().getChildFile ("Digiwaves/ES2/Analog").getNumberOfChildFiles (File::findFiles) == 20);
    REQUIRE (before.digiwaveLibrary().hasEs2());
    deliverMessages();

    CHECK_FALSE (before.digiwaveMissing (0));
    CHECK (before.digiwave (0) == right);
    CHECK (juce::roundToInt (before.param (P::Osc1Digi).get()) == wave + 1);
    CHECK (before.digiwaveName (0, wave + 1) == utf8 (right.wave));
    CHECK_FALSE (before.isEdited());                                               // importar ondas nao conta como edicao
    CHECK (harmonicHeard (before) == harmonicOfWave (wave));

    CHECK (idle.digiwave (0) == es3::DigiwaveRef { es3::kEs2Bank, "sine" });        // o som inicial ja oferece as ondas do ES2
    CHECK_FALSE (idle.isEdited());
    CHECK (native.digiwave (0) == es3::DigiwaveRef { {}, es3::digiwaveNames()[4] });
    CHECK (native.digiwaveCount (0) == es3::kNumDigiwaves);

    // ---- o preset convertido antes da importacao, e um .pst aberto agora
    ES3Processor after;
    REQUIRE (after.presets().loadFile (converted).wasOk());
    CHECK (harmonicHeard (after) == harmonicOfWave (wave));
    put (pst, pstWithWave (91));
    REQUIRE (after.presets().loadPst (pst, notes).wasOk());
    CHECK (after.digiwave (0).wave == es3::es2DigiwaveNames()[91]);
    CHECK (harmonicHeard (after) == harmonicOfWave (91));

    // ---- repetir a importacao nao duplica nada
    DigiwaveLibrary::ImportResult again;
    after.digiwaveLibrary().importFrom (ImportSource (own.outside.getChildFile ("Digiwaves")), again);
    CHECK (again.waves == 0); CHECK (again.existing == es3::kNumDigiwaves);

    // ---- apagar a pasta no Explorador volta para a substituta, sem perder o nome
    userfolder::digiwaves().deleteRecursively();
    after.digiwaveLibrary().rescan();
    deliverMessages();
    CHECK_FALSE (after.digiwaveLibrary().hasEs2());
    CHECK (after.digiwaveMissing (0));
    CHECK (after.digiwave (0).wave == es3::es2DigiwaveNames()[91]);
    CHECK (harmonicHeard (after) > 0);
}

TEST_CASE ("Digiwaves em ZIP e em arquivos soltos; o que nao e onda e recusado com explicacao", "[plugin][digiwaves][importar]")
{
    OwnFolder own;
    ES3Processor p;
    auto& library = p.digiwaveLibrary();
    library.rescan();
    std::vector<std::pair<juce::String, std::vector<std::uint8_t>>> entries;
    for (int n = 0; n < es3::kNumDigiwaves; ++n) entries.push_back ({ "Digiwaves/ES2/" + utf8 (es3::es2DigiwaveNames()[(size_t) n]) + ".aif", singleCycle (harmonicOfWave (n), true) });
    entries.push_back ({ "__MACOSX/Digiwaves/ES2/._sine.aif", { 0, 5, 22, 7 } });
    DigiwaveLibrary::ImportResult r;
    library.importFrom (ImportSource (makeZip (own.outside.getChildFile ("8c2b6fac-Digiwaves.zip"), entries)), r);
    CHECK (r.waves == es3::kNumDigiwaves);
    CHECK (r.failures.isEmpty());
    CHECK (r.folders == juce::StringArray ("Digiwaves"));
    CHECK (library.hasEs2());

    const auto mine = own.outside.getChildFile ("Minhas ondas");
    const auto one = put (mine.getChildFile ("sino.wav"), singleCycle (5)), two = put (mine.getChildFile (utf8 ("órgão.aif")), singleCycle (3, true));
    const auto song = put (mine.getChildFile ("musica.wav"), wavFile (std::vector<float> (60000, 0.1f), 44100, 16, 1)), broken = put (mine.getChildFile ("quebrada.wav"), std::string ("RIFF"));
    DigiwaveLibrary::ImportResult loose;
    library.importFiles ({ one, two, song, broken }, loose);
    CHECK (loose.waves == 2);
    CHECK (loose.failures.size() == 2);
    CHECK (loose.folders == juce::StringArray ("Minhas ondas"));

    // a arvore repete as pastas do disco
    const auto tree = library.tree();
    REQUIRE (tree.folders.size() == 2);
    CHECK (tree.folders[0].title == "Digiwaves");
    CHECK (tree.folders[1].title == "Minhas ondas");
    REQUIRE (tree.folders[1].waves.size() == 2);
    p.param (P::Osc1Wave).setFromUi (0.0f);
    for (const auto& w : tree.folders[1].waves)
    {
        p.setDigiwave (0, w.ref);
        CHECK (p.digiwaveCount (0) == 2);
        CHECK (harmonicHeard (p) == (w.name == "sino" ? 5 : 3));
    }

    // o projeto guarda o nome da onda, nao a posicao: uma onda nova na pasta nao troca o som
    p.setDigiwave (0, tree.folders[1].waves[1].ref);
    juce::MemoryBlock state;
    p.getStateInformation (state);
    put (userfolder::digiwaves().getChildFile ("Minhas ondas/aaa.wav"), singleCycle (9));
    library.rescan();
    ES3Processor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    CHECK (q.digiwave (0) == tree.folders[1].waves[1].ref);
    CHECK (q.digiwaveCount (0) == 3);
    CHECK (harmonicHeard (q) == harmonicHeard (p));
}

TEST_CASE ("Ondas basicas importadas trocam as do ES3, ficam fora do menu e podem ser desligadas", "[plugin][digiwaves][importar][ondas]")
{
    OwnFolder own;
    ES3Processor p;
    auto& library = p.digiwaveLibrary();
    library.rescan();
    const auto source = own.outside.getChildFile ("Basic");
    // "serra" com so o quarto harmonico e "senoide" com so o segundo: faceis de reconhecer no som
    const auto saw = put (source.getChildFile ("Sawtooth.wav"), singleCycle (4)), sine = put (source.getChildFile ("sine.wav"), singleCycle (2)), bell = put (source.getChildFile ("sino.wav"), singleCycle (5));
    DigiwaveLibrary::ImportResult r;
    library.importFrom (ImportSource (source), r);
    CHECK (r.waves == 1);
    CHECK (r.basic == 2);
    CHECK (library.basicNames().size() == 2);
    REQUIRE (library.basicWaves() != nullptr);
    REQUIRE (library.tree().folders.size() == 1);
    REQUIRE (library.tree().folders[0].waves.size() == 1);                          // so o sino e uma Digiwave
    CHECK (library.tree().folders[0].waves[0].name == "sino");
    deliverMessages();

    CHECK (harmonicHeard (p, 2.0f) == 4);
    CHECK (harmonicHeard (p, 5.0f) == 2);
    CHECK (harmonicHeard (p, 3.0f) == 1);                                           // a quadrada nao foi importada

    // um preset que usava o arquivo como Digiwave antes desta versao continua achando a onda
    p.setDigiwave (0, { "Basic", "Sawtooth" });
    CHECK_FALSE (p.digiwaveMissing (0));
    CHECK (harmonicHeard (p) == 4);
    p.setDigiwave (0, { {}, es3::digiwaveNames()[0] });

    // desligada, a opcao devolve as ondas do ES3, e os arquivos voltam a ser Digiwaves comuns
    juce::SharedResourcePointer<Settings> settings;
    settings->change ([] (Settings::Values& v) { v.waves = Settings::Waves::Es3; });
    library.rescan();
    deliverMessages();
    CHECK (library.basicWaves() == nullptr);
    CHECK (library.basicNames().size() == 2);
    CHECK (library.tree().folders[0].waves.size() == 3);
    CHECK (harmonicHeard (p, 2.0f) == 1);
    settings->change ([] (Settings::Values& v) { v.waves = Settings::Waves::Es2; });
    library.rescan();
    deliverMessages();
    CHECK (harmonicHeard (p, 2.0f) == 4);

    // apagar a pasta tambem devolve
    userfolder::digiwaves().deleteRecursively();
    library.rescan();
    deliverMessages();
    CHECK (harmonicHeard (p, 2.0f) == 1);
    CHECK (library.basicNames().isEmpty());

    // a senoide que acompanha as Digiwaves do ES2 continua sendo uma Digiwave
    putEs2Set (userfolder::digiwaves().getChildFile ("ES2"), 0);
    library.rescan();
    CHECK (library.hasEs2());
    CHECK (library.basicNames().isEmpty());
    CHECK (library.basicWaves() == nullptr);
}

TEST_CASE ("Digiwaves nativas como arquivos: o que o usuario muda na pasta vale, e so voltam se ele pedir", "[plugin][digiwaves][nativas]")
{
    OwnFolder own;
    const WithSettings keep;
    ES3Processor p;
    auto& library = p.digiwaveLibrary();
    int written = 0;
    REQUIRE (library.installNative (false, &written).wasOk());
    CHECK (written == es3::kNumDigiwaves);
    const auto folder = userfolder::digiwaves().findChildFiles (File::findDirectories, false)[0];
    CHECK (folder.getNumberOfChildFiles (File::findFiles) == es3::kNumDigiwaves);
    CHECK ((int) library.native().waves.size() == es3::kNumDigiwaves);
    CHECK (library.tree().folders.empty());
    CHECK (library.nativeTables() == nullptr);                                              // intactas: o motor usa as de dentro do programa
    CHECK_FALSE (library.hasEs2());

    auto named = [&] (int i) { return folder.getChildFile (utf8 (es3::digiwaveNames()[(size_t) i]) + ".wav"); };
    auto update = [&] { library.rescan(); deliverMessages(); p.updateDigiwaves(); };
    p.param (P::Osc1Wave).setFromUi (0.0f);
    p.setDigiwave (0, { {}, es3::digiwaveNames()[4] });
    const int original = harmonicHeard (p);

    // ---- substituir: o som muda na hora
    put (named (4), singleCycle (7));
    update();
    CHECK (harmonicHeard (p) == 7);
    CHECK (library.nativeTables() != nullptr);

    // ---- apagar: sai do menu, e os presets que a usam continuam tocando
    named (4).deleteFile();
    named (9).deleteFile();
    update();
    CHECK ((int) library.native().waves.size() == es3::kNumDigiwaves - 2);
    CHECK (harmonicHeard (p) == original);

    // ---- renomear e por uma onda a mais: aparecem ao lado das outras e podem ser escolhidas
    named (12).moveFileTo (folder.getChildFile ("minha preferida.wav"));
    put (folder.getChildFile ("nova.wav"), singleCycle (5));
    update();
    const auto native = library.native();
    CHECK ((int) native.waves.size() == es3::kNumDigiwaves - 2 + 1);
    const auto added = std::find_if (native.waves.begin(), native.waves.end(), [] (const DigiwaveLibrary::Wave& x) { return x.name == "nova"; });
    REQUIRE (added != native.waves.end());
    p.setDigiwave (0, added->ref);
    CHECK (harmonicHeard (p) == 5);

    // ---- mover para outra pasta: vira uma pasta comum
    const auto mine = userfolder::digiwaves().getChildFile ("Separadas");
    mine.createDirectory();
    named (20).moveFileTo (mine.getChildFile (named (20).getFileName()));
    update();
    REQUIRE (library.tree().folders.size() == 1);
    CHECK (library.tree().folders[0].waves.size() == 1);

    // ---- abrir de novo nao devolve nada; restaurar devolve as que faltam sem tocar no que e do usuario
    written = 0;
    REQUIRE (library.installNative (false, &written).wasOk());
    CHECK (written == 0);
    REQUIRE (library.installNative (true, &written).wasOk());
    CHECK (written == 4);
    update();
    CHECK (folder.getChildFile ("nova.wav").existsAsFile());
    CHECK (folder.getChildFile ("minha preferida.wav").existsAsFile());
    CHECK (named (20).existsAsFile());
    p.setDigiwave (0, { {}, es3::digiwaveNames()[4] });
    CHECK (harmonicHeard (p) == original);

    // ---- desinstalar e instalar de novo tambem nao devolve o que foi mudado de lugar
    named (30).deleteFile();
    REQUIRE (folder.moveFileTo (mine.getChildFile ("Do ES3")));
    REQUIRE (userfolder::root().getChildFile ("Digiwaves de fabrica.txt").deleteFile());
    const auto before = everythingIn (userfolder::digiwaves());
    REQUIRE (library.installNative().wasOk());
    CHECK (everythingIn (userfolder::digiwaves()) == before);
}

TEST_CASE ("Ondas dos osciladores: ES3 ou ES2, para os presets de todos os sintetizadores", "[plugin][digiwaves][ondas]")
{
    OwnFolder own;
    const WithSettings keep;
    ES3Processor p;
    auto& library = p.digiwaveLibrary();
    auto choose = [&] (Settings::Waves w) { keep.settings->change ([w] (Settings::Values& v) { v.waves = w; }); library.rescan(); deliverMessages(); p.updateDigiwaves(); };
    auto play = [&] (es3::Synth s)
    {
        ES3Processor::PresetInfo info;
        info.name = "Som";
        info.origin = es3::synthInfo (s).key;
        p.setPresetInfo (info);
        p.updateDigiwaves();
        return harmonicHeard (p, 2.0f);
    };
    choose (Settings::Waves::Es2);
    for (int i = 1; i < es3::kNumSynths; ++i) CHECK (play ((es3::Synth) i) == 1);               // nada importado: as do ES3

    put (userfolder::digiwaves().getChildFile ("Minhas").getChildFile ("saw.wav"), singleCycle (4));
    choose (Settings::Waves::Es2);
    for (int i = 1; i < es3::kNumSynths; ++i) CHECK (play ((es3::Synth) i) == 4);
    choose (Settings::Waves::Es3);
    for (int i = 1; i < es3::kNumSynths; ++i) CHECK (play ((es3::Synth) i) == 1);

    juce::MemoryBlock state;                                                                    // a origem acompanha o projeto
    p.getStateInformation (state);
    ES3Processor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    CHECK (q.presetInfo().synth() == es3::Synth::Rfm2);

    // a 1.5.4 tinha uma opcao por sintetizador (0 = automatico, 1 = ES3, 2 = ES2, 3 a 7 = os outros)
    for (int old = 0; old < 8; ++old)
    {
        put (Settings::file(), std::string ("<ES3Preferencias waves=\"") + std::to_string (old) + "\"/>");
        INFO ("opcao " << old);
        CHECK (Settings().get().waves == (old == 1 ? Settings::Waves::Es3 : Settings::Waves::Es2));
    }
}

TEST_CASE ("Projeto com uma onda que falta neste computador: o nome fica guardado e volta com a onda", "[plugin][digiwaves][estado]")
{
    OwnFolder own;
    juce::MemoryBlock state;
    ES3Processor p;
    put (userfolder::digiwaves().getChildFile ("Banco/rara.wav"), singleCycle (7));
    p.digiwaveLibrary().rescan();
    p.param (P::Osc1Wave).setFromUi (0.0f);
    p.setDigiwave (0, { "Banco", "rara" });
    p.markAsLoaded();
    p.getStateInformation (state);

    userfolder::digiwaves().getChildFile ("Banco").deleteRecursively();
    p.digiwaveLibrary().rescan();
    ES3Processor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    CHECK (q.digiwaveMissing (0));
    CHECK (q.digiwaveName (0, juce::roundToInt (q.param (P::Osc1Digi).get())) == "rara");
    juce::MemoryBlock saved;
    q.getStateInformation (saved);                                                 // salvar de novo nao perde a referencia
    put (userfolder::digiwaves().getChildFile ("Banco/rara.wav"), singleCycle (7));
    q.digiwaveLibrary().rescan();
    deliverMessages();
    CHECK_FALSE (q.digiwaveMissing (0));
    CHECK (harmonicHeard (q) == 7);
    ES3Processor r;
    r.setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (harmonicHeard (r) == 7);
}

TEST_CASE ("Troca de banco com o audio tocando: a memoria so e liberada quando ninguem mais a usa", "[plugin][digiwaves][tempo-real]")
{
    std::vector<es3::DigiwaveSource> waves (1);
    waves[0].name = "x"; waves[0].s[1] = 1.0;
    BankHandover h;
    std::weak_ptr<const es3::DigiwaveBank> first;
    {
        auto bank = std::make_shared<const es3::DigiwaveBank> (waves);
        first = bank;
        h.publish (0, std::move (bank));
    }
    {
        const BankHandover::Block block (h);                                       // um bloco de audio em andamento usa o primeiro banco
        const auto* used = block.bank (0);
        REQUIRE (used != nullptr);
        h.publish (0, nullptr);
        h.collect();
        CHECK_FALSE (first.expired());
        CHECK (used->count() == 1);
    }
    h.collect();
    CHECK (first.expired());
    CHECK (h.waiting() == 0);

    std::atomic<bool> stop { false };
    std::atomic<int> wrong { 0 }, blocks { 0 };
    std::thread audio ([&]
    {
        while (! stop)
        {
            const BankHandover::Block block (h);
            for (int o = 0; o < 3; ++o) if (const auto* b = block.bank (o); b != nullptr && (b->count() != 1 || b->name (0) != "x")) ++wrong;
            ++blocks;
        }
    });
    for (int i = 0; i < 300 || blocks < 1000; ++i) h.publish (i % 3, i % 4 == 0 ? nullptr : std::make_shared<const es3::DigiwaveBank> (waves));
    stop = true;
    audio.join();
    h.collect();
    CHECK (wrong == 0);
    CHECK (h.waiting() == 0);
}

// ==================================================================== pasta vigiada e preferencias
TEST_CASE ("O vigia percebe mudancas feitas no Explorador de Arquivos", "[plugin][pastas]")
{
    OwnFolder own;
    put (userfolder::presets().getChildFile ("A/um.es3"), std::string ("ES3 preset\n"));
    FolderWatcher watcher;
    // o normal sao dois segundos; o limite cobre a maior espera do vigia, a que ele usa quando o computador esta muito ocupado
    auto waitFor = [] (auto&& changed) { for (int i = 0; i < 800 && ! changed(); ++i) juce::Thread::sleep (50); return changed(); };
    juce::Thread::sleep (100);
    const int presets = watcher.presetsRevision(), waves = watcher.digiwavesRevision();
    userfolder::presets().getChildFile ("A").moveFileTo (userfolder::presets().getChildFile ("B"));
    CHECK (waitFor ([&] { return watcher.presetsRevision() != presets; }));
    CHECK (watcher.digiwavesRevision() == waves);
    put (userfolder::digiwaves().getChildFile ("x/onda.wav"), singleCycle (2));
    CHECK (waitFor ([&] { return watcher.digiwavesRevision() != waves; }));
}

TEST_CASE ("Preferencias: gravadas em arquivo proprio, lidas de volta e tolerantes a erros", "[plugin][ajustes]")
{
    const WithSettings keep;
    const auto file = Settings::file();
    Settings::Values v;
    v.language = Settings::LanguageChoice::English; v.skin = Settings::Skin::Dark; v.topBar = Settings::TopBar::Modern;
    v.tips = false; v.animations = false; v.wheel = false; v.knobSpeed = 2; v.quality = es3::Quality::HQ; v.hqOffline = true; v.scale = 1.75f;
    const int revision = keep.settings->revision();
    keep.settings->set (v);
    CHECK (keep.settings->revision() != revision);
    CHECK (es3::english());
    CHECK (Settings().get() == v);                                                 // outra copia le o arquivo

    const auto text = file.loadFileAsString();
    file.replaceWithText (text.replace ("skin=\"1\"", "skin=\"99\"").replace ("scale=\"1.75\"", "scale=\"900\""));
    CHECK (Settings().get().skin == Settings::Skin::Classic);
    CHECK (Settings().get().scale == 0.0f);
    CHECK (Settings().get().wheel == false);
    file.replaceWithText ("nada");
    CHECK (Settings().get() == Settings::Values());
    file.deleteFile();
    CHECK (Settings().get() == Settings::Values());
}

TEST_CASE ("Qualidade: vale para o projeto, e a exportacao em HQ so age fora do tempo real", "[plugin][qualidade][estado]")
{
    const WithSettings keep;
    ES3Processor p;
    CHECK (p.quality() == es3::Quality::Default);
    p.setQuality (es3::Quality::Draft);
    juce::MemoryBlock state;
    p.getStateInformation (state);
    ES3Processor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    CHECK (q.quality() == es3::Quality::Draft);

    keep.settings->change ([] (Settings::Values& v) { v.quality = es3::Quality::HQ; });
    ES3Processor fresh;
    CHECK (fresh.quality() == es3::Quality::HQ);                                    // so as janelas novas comecam na qualidade preferida
    CHECK (q.quality() == es3::Quality::Draft);

    auto render = [] (es3::Quality quality, bool offline)
    {
        ES3Processor r;
        auto patch = r.getPatch();
        patch[P::Analog] = 0; patch[P::OscStart] = (float) (int) es3::OscStart::Hard; patch[P::FltDrive] = 1.0f; patch[P::DistAmount] = 0.8f;
        r.setPatch (patch);
        r.setQuality (quality);
        r.setNonRealtime (offline);
        r.setPlayConfigDetails (0, 2, 44100.0, 512);
        r.prepareToPlay (44100.0, 512);
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, 76, 0.9f), 0);
        std::vector<float> out;
        for (int i = 0; i < 20; ++i) { r.processBlock (b, m); m.clear(); out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + 512); }
        return out;
    };
    keep.settings->change ([] (Settings::Values& v) { v.hqOffline = false; });
    CHECK (render (es3::Quality::Draft, true) == render (es3::Quality::Draft, false));
    keep.settings->change ([] (Settings::Values& v) { v.hqOffline = true; });
    CHECK (render (es3::Quality::Draft, true) == render (es3::Quality::HQ, false));
    CHECK (render (es3::Quality::Draft, false) != render (es3::Quality::HQ, false));
}

TEST_CASE ("Compare alterna entre o som editado e o original, e o projeto guarda os dois", "[plugin][estado][compare]")
{
    OwnFolder own;
    ES3Processor p;
    CHECK_FALSE (p.isEdited());
    p.compare();                                                                   // nada foi mexido: nada acontece
    CHECK_FALSE (p.isComparing());
    const float original = p.param (P::Flt2Cut).get();
    p.param (P::Flt2Cut).setFromUi (0.2f);
    p.setDigiwave (0, { {}, es3::digiwaveNames()[8] });
    CHECK (p.isEdited());
    p.compare();
    CHECK (p.isComparing());
    CHECK (p.param (P::Flt2Cut).get() == Approx (original));
    CHECK (p.digiwave (0).wave == es3::digiwaveNames()[0]);

    juce::MemoryBlock state;
    p.getStateInformation (state);
    ES3Processor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    for (auto* x : { &p, &q })
    {
        CHECK (x->isComparing());
        x->compare();
        CHECK_FALSE (x->isComparing());
        CHECK (x->param (P::Flt2Cut).get() == Approx (0.2f));
        CHECK (x->digiwave (0).wave == es3::digiwaveNames()[8]);
    }
    REQUIRE (p.presets().load (3).wasOk());                                        // abrir outro preset recomeca
    CHECK_FALSE (p.isEdited());
    CHECK_FALSE (p.isComparing());
}
