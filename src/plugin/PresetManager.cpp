#include "PresetManager.h"

#include "ES3Assets.h"
#include "PluginProcessor.h"
#include "Text.h"
#include "UserFolder.h"
#include "dsp/DigiwaveImport.h"
#include "presets/Family.h"

namespace
{
constexpr juce::int64 kMaxPresetFile = 16 * 1024 * 1024;

juce::String categoryTitle (const juce::String& portuguese, bool english)
{
    static const std::pair<const char*, const char*> titles[] = {
        { "Ondas puras", "Pure waves" }, { "Osciladores", "Oscillators" }, { "Filtros", "Filters" }, { "Envelopes", "Envelopes" },
        { "Modulação", "Modulation" }, { "Efeitos", "Effects" },
        { "Baixos", "Basses" }, { "Acordes", "Chords" }, { "Sequências", "Sequences" }, { "Impactos e subidas", "Hits and risers" }
    };
    if (english)
        for (const auto& [pt, en] : titles) if (portuguese == utf8 (pt)) return en;
    return portuguese;
}

// As colecoes de fabrica, na ordem em que foram lancadas. Para lancar mais presets, acrescente uma no fim (com o arquivo em cmake/Plugin.cmake e
// kFactorySets): quem ja tem o ES3 recebe so a pasta nova, "Factory presets 3". Uma colecao ja lancada nao ganha presets.
std::string factoryBank (int set)
{
    const std::pair<const char*, int> banks[] { { ES3Assets::fabrica_es3bank, ES3Assets::fabrica_es3bankSize }, { ES3Assets::fabrica2_es3bank, ES3Assets::fabrica2_es3bankSize } };
    static_assert (std::size (banks) == PresetManager::kFactorySets);
    return { banks[set].first, (size_t) banks[set].second };
}

// Ate a 1.5.4 a pasta da primeira colecao tinha outro nome, um em cada idioma. Quem ja a tem continua com ela.
juce::String factoryTitle (int set)       { return "Factory presets " + juce::String (set + 1); }
juce::String formerTitle (bool english)   { return english ? juce::String ("ES3 Factory Presets") : utf8 ("Presets de fábrica do ES3"); }
juce::StringArray factoryTitles (int set) { return set > 0 ? juce::StringArray (factoryTitle (set)) : juce::StringArray (formerTitle (es3::english()), formerTitle (! es3::english()), factoryTitle (0)); }
int factorySetNamed (const juce::String& folder)
{
    for (int set = 0; set < PresetManager::kFactorySets; ++set) if (factoryTitles (set).contains (folder, true)) return set;
    return -1;
}
juce::File factoryFolder (int set)                                       // a que ja existe, ou a que vai ser criada
{
    for (const auto& name : factoryTitles (set)) if (const auto f = userfolder::presets().getChildFile (name); f.isDirectory()) return f;
    return userfolder::presets().getChildFile (factoryTitle (set));
}
constexpr const char* kRecord = "Presets de fabrica.txt";
juce::String nameIn (const es3::Preset& p, bool english) { return utf8 (english ? p.englishName : p.name); }

juce::Result cannotOpen (const juce::File& f)  { return juce::Result::fail (say ("Não foi possível abrir o arquivo:\n", "Could not open the file:\n") + f.getFullPathName()); }
juce::Result cannotWrite (const juce::File& f) { return juce::Result::fail (say ("Não foi possível gravar:\n", "Could not write:\n") + f.getFullPathName()); }

juce::String safeName (const juce::String& name)
{
    const auto clean = userfolder::legalName (name);
    return clean.isEmpty() ? say ("Sem nome", "Untitled") : clean;
}

// "a/b" vindo de um arquivo: cada parte vira um nome de pasta valido
juce::String safeFolder (const juce::String& path)
{
    juce::StringArray parts;
    for (const auto& part : juce::StringArray::fromTokens (path.replaceCharacter ('\\', '/'), "/", ""))
        if (const auto clean = userfolder::legalName (part); clean.isNotEmpty()) parts.add (clean);
    return parts.joinIntoString ("/");
}

juce::String fileNameIn (const es3::Preset& p, bool english)               { return safeName (nameIn (p, english)) + ".es3"; }
juce::File fileIn (const juce::File& folder, const es3::Preset& p, bool english) { return folder.getChildFile (safeName (categoryTitle (utf8 (p.category), english))).getChildFile (fileNameIn (p, english)); }

juce::String joined (const juce::String& a, const juce::String& b) { return a.isEmpty() ? b : (b.isEmpty() ? a : a + "/" + b); }

// Dentro da pasta dos presets vale o caminho relativo: o projeto continua certo se a pasta mudar de computador.
juce::String locationOf (const juce::File& f)
{
    return f.isAChildOf (userfolder::presets()) ? userfolder::relativePath (f, userfolder::presets()) : f.getFullPathName();
}

std::vector<es3::Preset> parse (const juce::MemoryBlock& data, std::string& error)
{
    return es3::readPresets (std::string (static_cast<const char*> (data.getData()), data.getSize()), error);
}

juce::Result convertPst (const juce::MemoryBlock& data, const juce::String& name, const juce::String& what, es3::Es2Import& out, es3::PstFile& raw)
{
    std::string error;
    if (! es3::readPst (static_cast<const std::uint8_t*> (data.getData()), data.getSize(), raw, error) || ! es3::convertPst (raw, name.toStdString(), out, error))
        return juce::Result::fail (what + ":\n" + utf8 (error));
    for (const auto& n : out.notes) out.preset.comment += " " + n;           // os avisos acompanham o preset
    const auto prefs = juce::SharedResourcePointer<Settings>()->get();
    out.preset.patch[es3::P::Aliasing] = prefs.defaultOf (es3::P::Aliasing);      // o arquivo nao diz nada sobre ele
    return juce::Result::ok();
}
}

PresetManager::PresetManager (ES3Processor& p) : processor (p)
{
    for (int set = 0; set < kFactorySets; ++set)
    {
        std::string error;
        firstOfSet[(size_t) set] = factoryPresets.size();
        for (auto& p : es3::readPresets (factoryBank (set), error))
        {
            p.patch[es3::P::Aliasing] = es3::spec (es3::P::Aliasing).def;          // os de fabrica seguem o padrao atual, seja qual for o formato
            factoryPresets.push_back (std::move (p));
        }
        jassert (error.empty());
    }
    for (size_t i = 0; i < factoryPresets.size(); ++i)
        for (bool category : { false, true })
            for (bool name : { false, true })
                originals[(size_t) setOf (i)][safeName (categoryTitle (utf8 (factoryPresets[i].category), category)) + "/" + fileNameIn (factoryPresets[i], name)] = (int) i;
    rescan();
    start();
    processor.forgetHistory();
}

int PresetManager::setOf (size_t factoryPreset) const
{
    int set = kFactorySets - 1;
    while (set > 0 && factoryPreset < firstOfSet[(size_t) set]) --set;
    return set;
}

void PresetManager::start()
{
    juce::MemoryBlock data;
    std::string error;
    if (const auto f = defaultFile(); f.existsAsFile() && f.getSize() <= kMaxPresetFile && f.loadFileAsData (data))
        if (const auto found = parse (data, error); ! found.empty())
        {
            startWith (found.front(), utf8 (found.front().name), utf8 (found.front().category), false, {});
            return;
        }
    reset();
}

// Os valores que o usuario salvou como padrao na pagina Avancado
void PresetManager::startWith (es3::Preset p, const juce::String& name, const juce::String& category, bool factory, const juce::String& location)
{
    const auto prefs = juce::SharedResourcePointer<Settings>()->get();
    for (size_t i = 0; i < Settings::kDefaults.size(); ++i) if (prefs.defaults[i]) p.patch[Settings::kDefaults[i]] = *prefs.defaults[i];
    apply (p, name, category, factory, location);
}

// ==================================================================== lista
void PresetManager::rescan()
{
    examinedUpTo = 0;
    list.clear();
    userRoot = {};
    scan (userfolder::presets(), {}, userRoot, 0);
    std::erase_if (bankFiles, [] (const BankFile& b) { return ! b.file.existsAsFile(); });

    for (int set = 0; set < kFactorySets; ++set)
    {
        auto& root = factoryRoots[(size_t) set] = { factoryTitle (set), {}, {} };
        for (const auto& name : factoryTitles (set))
            if (const auto folder = userfolder::presets().getChildFile (name); folder.isDirectory())
            {
                if (name != factoryTitle (set)) root.title = formerTitle (es3::english());
                scanFactory (folder, name, root);
            }
    }
    if (! delivered().empty()) return;                                 // os arquivos ja foram entregues: vale o que estiver na pasta

    std::array<bool, kFactorySets> onDisk {};
    for (int set = 0; set < kFactorySets; ++set) onDisk[(size_t) set] = factoryFolder (set).isDirectory();
    for (size_t i = 0; i < factoryPresets.size(); ++i)
    {
        if (onDisk[(size_t) setOf (i)]) continue;
        const auto& p = factoryPresets[i];
        const auto title = categoryTitle (utf8 (p.category), es3::english());
        auto& root = factoryRoots[(size_t) setOf (i)];
        if (root.folders.empty() || root.folders.back().title != title) root.folders.push_back ({ title, {}, {} });
        root.folders.back().presets.push_back ((int) list.size());
        list.push_back ({ nameIn (p, es3::english()), utf8 (p.name), true, {}, (int) i, (int) i });
    }
}

// Aqui os presets que continuam como vieram seguem a ordem e o idioma do programa. O resto aparece como em qualquer pasta.
void PresetManager::scanFactory (const juce::File& where, const juce::String& path, Folder& into)
{
    Folder found;
    const auto first = list.size();
    scan (where, path, found, 1);
    std::vector<int> rank;
    for (size_t i = first; i < list.size(); ++i)
        if (const auto* p = originalOf (list[i].location))
        {
            list[i].original = (int) (p - factoryPresets.data());
            list[i].name = nameIn (*p, es3::english());
        }
    auto order = [&] (const Folder& f) { int best = 100000; for (int i : f.presets) if (list[(size_t) i].original >= 0) best = std::min (best, list[(size_t) i].original); return best; };
    std::stable_sort (found.folders.begin(), found.folders.end(), [&] (const Folder& a, const Folder& b) { return order (a) < order (b); });
    for (auto& f : found.folders)
    {
        std::stable_sort (f.presets.begin(), f.presets.end(), [&] (int a, int b)
        {
            const int x = list[(size_t) a].original, y = list[(size_t) b].original;
            return (x >= 0 ? x : 100000) < (y >= 0 ? y : 100000);
        });
        for (const auto& p : factoryPresets)
            if (f.title == categoryTitle (utf8 (p.category), false) || f.title == categoryTitle (utf8 (p.category), true)) { f.title = categoryTitle (utf8 (p.category), es3::english()); break; }
        into.folders.push_back (std::move (f));
    }
    into.presets.insert (into.presets.end(), found.presets.begin(), found.presets.end());

    // as setas seguem a ordem do menu
    std::vector<Entry> sorted;
    auto visit = [&] (auto&& self, Folder& f) -> void
    {
        for (auto& sub : f.folders) self (self, sub);
        for (int& i : f.presets)
            if ((size_t) i >= first) { sorted.push_back (list[(size_t) i]); i = -(int) (first + sorted.size()); }
    };
    auto settle = [&] (auto&& self, Folder& f) -> void { for (auto& sub : f.folders) self (self, sub); for (int& i : f.presets) if (i < 0) i = -i - 1; };
    visit (visit, into);
    settle (settle, into);
    list.resize (first);
    list.insert (list.end(), sorted.begin(), sorted.end());
}

// "Factory presets 1/Filtros/Baixo Ácido.es3", em qualquer um dos idiomas e com qualquer um dos nomes da pasta
const es3::Preset* PresetManager::originalOf (const juce::String& location) const
{
    const int set = factorySetNamed (location.upToFirstOccurrenceOf ("/", false, false));
    if (set < 0) return nullptr;
    const auto found = originals[(size_t) set].find (location.fromFirstOccurrenceOf ("/", false, false));
    return found != originals[(size_t) set].end() ? &factoryPresets[(size_t) found->second] : nullptr;
}

// ==================================================================== presets de fabrica como arquivos
// Cada linha da lista tem o resumo e o nome de um preset entregue.
std::map<juce::String, juce::String> PresetManager::delivered() const
{
    std::map<juce::String, juce::String> found;
    for (const auto& line : userfolder::deliveries (userfolder::presets(), kRecord))
        if (line.containsChar (' ')) found[line.fromFirstOccurrenceOf (" ", false, false)] = line.upToFirstOccurrenceOf (" ", false, false);
    return found;
}

// Quem recebeu uma colecao recebeu tambem as anteriores. Sem a lista, que desinstalar a 1.5.4 apagava, os proprios arquivos contam, em qualquer pasta
// onde estejam agora: so os de fabrica trazem o nome em ingles.
int PresetManager::lastDelivered (const std::map<juce::String, juce::String>& record) const
{
    int last = -1;
    std::map<juce::String, size_t> names;
    for (size_t i = 0; i < factoryPresets.size(); ++i)
    {
        if (record.count (utf8 (factoryPresets[i].name)) > 0) last = setOf (i);
        for (bool english : { false, true }) names[fileNameIn (factoryPresets[i], english)] = i;
    }
    if (record.empty() && userfolder::presets().isDirectory())
        for (const auto& e : juce::RangedDirectoryIterator (userfolder::presets(), true, "*.es3", juce::File::findFiles))
            if (const auto known = names.find (e.getFile().getFileName()); known != names.end() && setOf (known->second) > last)
                if (juce::StringArray::fromLines (e.getFile().loadFileAsString()).contains ("name_en = " + utf8 (factoryPresets[known->second].englishName))) last = setOf (known->second);
    return last;
}

juce::Result PresetManager::installFactory (bool restore, int* count)
{
    auto summaryOf = [] (const std::string& text) { return juce::String::toHexString (juce::String::fromUTF8 (text.data(), (int) text.size()).hashCode64()); };
    const auto before = delivered();
    const int last = lastDelivered (before);

    // o idioma dos arquivos de cada pasta: o dos que ja estao nela, o da colecao anterior ou, na falta dos dois, o atual
    std::array<juce::File, kFactorySets> folders;
    std::array<bool, kFactorySets> inEnglish {};
    bool english = es3::english();
    for (int set = 0; set < kFactorySets; ++set)
    {
        folders[(size_t) set] = factoryFolder (set);
        int balance = 0;
        if (folders[(size_t) set].isDirectory())
            for (size_t i = 0; i < factoryPresets.size(); ++i)
                if (setOf (i) == set) for (bool e : { false, true }) if (fileIn (folders[(size_t) set], factoryPresets[i], e).existsAsFile()) balance += e ? 1 : -1;
        inEnglish[(size_t) set] = english = balance == 0 ? english : balance > 0;
    }

    // Esta versao mudou o som de um preset: o arquivo so e trocado se continua no lugar e ninguem mexeu nele. Sem a lista, vale o que so difere
    // no que a versao mudou.
    auto untouched = [&] (const juce::File& f, const es3::Preset& p, const juce::String& summary)
    {
        const auto text = f.loadFileAsString().toStdString();
        if (summary.isNotEmpty()) return summaryOf (text) == summary;
        std::string error;
        auto found = es3::readPresets (text, error);
        if (found.size() != 1) return false;
        found[0].patch[es3::P::Aliasing] = p.patch[es3::P::Aliasing];
        return es3::writePreset (found[0]) == es3::writePreset (p);
    };

    juce::StringArray record;
    bool changed = ! userfolder::hasDeliveries (kRecord);
    for (size_t i = 0; i < factoryPresets.size(); ++i)
    {
        const auto& p = factoryPresets[i];
        const auto set = (size_t) setOf (i);
        const auto text = es3::writePreset (p);
        const auto name = utf8 (p.name), summary = summaryOf (text);
        const auto old = before.find (name);
        const bool known = old != before.end() && old->second == summary;
        const auto file = fileIn (folders[set], p, inEnglish[set]);
        bool write = false;
        if (restore) write = ! userfolder::sameContent (file, text.data(), text.size());
        else if ((int) set > last) write = ! file.exists();
        else if (! known) write = file.existsAsFile() && ! userfolder::sameContent (file, text.data(), text.size()) && untouched (file, p, old != before.end() ? old->second : juce::String());
        if (write)
        {
            if (const auto r = file.getParentDirectory().createDirectory(); r.failed()) return r;
            if (! file.replaceWithData (text.data(), text.size())) return cannotWrite (file);
            if (count != nullptr) ++*count;
        }
        changed = changed || write || ! known;
        record.add (summary + " " + name);
    }
    if (changed)
    {
        if (! userfolder::setDeliveries (kRecord, record)) return cannotWrite (userfolder::root().getChildFile (kRecord));
        rescan();
    }
    return juce::Result::ok();
}

// ==================================================================== preset padrao
juce::File PresetManager::defaultFile() const { return userfolder::root().getChildFile ("Preset padrao.es3"); }

juce::Result PresetManager::saveAsDefault()
{
    const auto text = es3::writePreset (currentPreset (currentName(), {}));
    const auto f = defaultFile();
    if (const auto r = f.getParentDirectory().createDirectory(); r.failed()) return r;
    if (! f.replaceWithData (text.data(), text.size())) return cannotWrite (f);
    // o ultimo que o usuario salvou e o que vale: os padroes da pagina Avancado passam a ser os deste som
    juce::SharedResourcePointer<Settings>()->change ([this] (Settings::Values& v)
    { for (size_t i = 0; i < Settings::kDefaults.size(); ++i) if (v.defaults[i]) v.defaults[i] = processor.param (Settings::kDefaults[i]).get(); });
    return juce::Result::ok();
}

void PresetManager::scan (const juce::File& where, const juce::String& path, Folder& into, int depth)
{
    if (depth > 12) return;
    const auto found = userfolder::list (where);
    for (const auto& f : found.folders)
    {
        if (depth == 0 && factorySetNamed (f.getFileName()) >= 0) continue;      // tem a propria aba
        Folder sub { f.getFileName(), {}, {} };
        scan (f, joined (path, f.getFileName()), sub, depth + 1);
        if (depth == 0 || ! sub.presets.empty() || ! sub.folders.empty()) into.folders.push_back (std::move (sub));      // um soundbank novo aparece mesmo vazio
    }
    for (const auto& f : found.files)
        if (f.hasFileExtension ("es3bank")) scanBank (f, joined (path, f.getFileName()), into);
    // um .pst deixado aqui pelo Explorador aparece no menu e e convertido ao abrir; se ja existe a versao .es3, vale ela
    juce::StringArray own;
    for (const auto& f : found.files) if (f.hasFileExtension ("es3")) own.add (f.getFileNameWithoutExtension());
    for (const auto& f : found.files)
        if (f.hasFileExtension ("es3") || (f.hasFileExtension ("pst") && ! own.contains (f.getFileNameWithoutExtension(), true)))
        {
            into.presets.push_back ((int) list.size());
            list.push_back ({ f.getFileNameWithoutExtension(), joined (path, f.getFileName()), false, f, -1 });
        }
}

// Um .es3bank deixado na pasta tambem e uma aba, dividida pelas categorias que houver dentro dele.
void PresetManager::scanBank (const juce::File& f, const juce::String& path, Folder& into)
{
    Folder bank { f.getFileNameWithoutExtension(), {}, {} };
    const auto& presets = bankFile (f);
    const bool grouped = std::any_of (presets.begin(), presets.end(), [&] (const es3::Preset& p) { return p.category != presets.front().category; });
    for (size_t i = 0; i < presets.size(); ++i)
    {
        auto* group = &bank;
        if (const auto title = utf8 (presets[i].category); grouped && title.isNotEmpty())
        {
            const auto at = std::find_if (bank.folders.begin(), bank.folders.end(), [&] (const Folder& g) { return g.title == title; });
            group = at != bank.folders.end() ? &*at : &bank.folders.emplace_back (Folder { title, {}, {} });
        }
        group->presets.push_back ((int) list.size());
        list.push_back ({ utf8 (presets[i].name), path + "/" + juce::String ((int) i), false, f, (int) i });
    }
    if (! presets.empty()) into.folders.push_back (std::move (bank));
}

const std::vector<es3::Preset>& PresetManager::bankFile (const juce::File& f)
{
    for (auto& b : bankFiles)
        if (b.file == f)
        {
            if (b.time == f.getLastModificationTime() && b.size == f.getSize()) return b.presets;
            bankFiles.erase (bankFiles.begin() + (&b - bankFiles.data()));
            break;
        }
    BankFile fresh { f, f.getLastModificationTime(), f.getSize(), {} };
    juce::MemoryBlock data;
    std::string error;
    if (fresh.size <= kMaxPresetFile && f.loadFileAsData (data)) fresh.presets = parse (data, error);
    bankFiles.push_back (std::move (fresh));
    return bankFiles.back().presets;
}

int PresetManager::currentIndex() const
{
    const auto info = processor.presetInfo();
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i].factory == info.factory && list[i].location == info.location) return (int) i;
    if (const auto* p = originalOf (info.location))                          // a pasta de fabrica deste computador tem outro nome ou outro idioma
        for (size_t i = 0; i < list.size(); ++i)
            if (list[i].original == (int) (p - factoryPresets.data())) return (int) i;
    if (info.factory)                                                        // guardado antes de os presets de fabrica serem arquivos
        for (size_t i = 0; i < list.size(); ++i)
            if (list[i].original >= 0 && utf8 (factoryPresets[(size_t) list[i].original].name) == info.name) return (int) i;
    if (info.location.isEmpty())                                             // projetos da versao 1.0.0 guardavam so o nome
        for (size_t i = 0; i < list.size(); ++i)
            if (list[i].factory == info.factory && (info.factory ? list[i].location : list[i].name) == info.name) return (int) i;
    return -1;
}

juce::String PresetManager::currentName() const
{
    const auto info = processor.presetInfo();
    if (info.factory && es3::english())
        for (const auto& p : factoryPresets) if (utf8 (p.name) == info.name) return utf8 (p.englishName);
    if (const auto* p = originalOf (info.location)) return nameIn (*p, es3::english());
    return info.name;
}

juce::String PresetManager::currentComment() const
{
    const auto info = processor.presetInfo();
    if (info.factory && es3::english())
        for (const auto& p : factoryPresets) if (utf8 (p.name) == info.name) return utf8 (p.englishComment);
    if (const auto* p = originalOf (info.location); p != nullptr && info.comment == utf8 (p->comment)) return utf8 (es3::english() ? p->englishComment : p->comment);
    return info.comment;
}

// ==================================================================== abrir e salvar
void PresetManager::apply (const es3::Preset& p, const juce::String& name, const juce::String& category, bool factory, const juce::String& location)
{
    using Choice = ES3Processor::PanelChoice;
    const auto shown = processor.faceInUse();
    processor.aboutToChange (name);
    processor.setPresetInfo ({ name, category, factory, p.unknown, utf8 (p.author), utf8 (p.comment), location, utf8 (p.origin), utf8 (p.ui) });
    auto patch = p.patch;                                                    // como tocar pela velocidade e escolha de quem toca, nao do preset
    for (int i : { es3::P::VelVolume, es3::P::VelPan }) patch[i] = processor.param (i).get();
    processor.setSound (patch, processor.withDefaultBank (patch, p.digiwaves));
    processor.markAsLoaded();
    // cada preset traz a sua UI ou, se o usuario preferir, a que esta a mostra continua
    if (juce::SharedResourcePointer<Settings>()->get().followSynth) processor.setPanelChoice (Choice::Own);
    else processor.chooseFace (shown);
}

juce::Result PresetManager::load (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return juce::Result::fail (say ("Preset inexistente.", "Preset not found."));
    const auto e = list[(size_t) index];
    if (e.factory)
    {
        const auto& p = factoryPresets[(size_t) e.inBank];
        apply (p, utf8 (p.name), utf8 (p.category), true, e.location);
        return juce::Result::ok();
    }
    if (e.inBank < 0)
    {
        juce::StringArray notes;                                             // ficam na descricao do preset
        return e.file.hasFileExtension ("pst") ? loadPst (e.file, notes, false) : loadFile (e.file);
    }
    const auto& presets = bankFile (e.file);
    if (! juce::isPositiveAndBelow (e.inBank, (int) presets.size())) return cannotOpen (e.file);
    const auto& p = presets[(size_t) e.inBank];
    apply (p, utf8 (p.name), utf8 (p.category), false, e.location);
    return juce::Result::ok();
}

juce::Result PresetManager::loadFile (const juce::File& f)
{
    juce::MemoryBlock data;
    if (f.getSize() > kMaxPresetFile || ! f.loadFileAsData (data)) return cannotOpen (f);
    std::string error;
    const auto presets = parse (data, error);
    if (presets.empty()) return juce::Result::fail (f.getFileName() + ":\n" + utf8 (error));
    apply (presets.front(), f.getFileNameWithoutExtension(), utf8 (presets.front().category), false, locationOf (f));
    return juce::Result::ok();
}

es3::Preset PresetManager::currentPreset (const juce::String& name, const juce::String& category) const
{
    es3::Preset p;
    p.name = name.toStdString();
    p.category = category.toStdString();
    p.patch = processor.getPatch();
    for (int o = 0; o < es3::kNumOscs; ++o) p.digiwaves[(size_t) o] = processor.digiwave (o);
    const auto info = processor.presetInfo();
    const auto shown = processor.faceInUse();
    p.unknown = info.unknown;
    p.author = info.author.toStdString();
    p.origin = info.origin.toStdString();
    p.ui = es3::isFamily (shown) ? es3::synthInfo (shown).key : es3::isFamily (info.synth()) ? es3::kEs3Ui : "";
    p.comment = info.factory ? std::string() : info.comment.toStdString();      // a descricao de fabrica pode nao valer para o som editado
    return p;
}

juce::Result PresetManager::save (const juce::File& f)
{
    const auto folder = f.getParentDirectory();
    const bool ours = f.isAChildOf (userfolder::presets());
    const auto category = ours && folder != userfolder::presets() ? userfolder::relativePath (folder, userfolder::presets()) : juce::String();
    const auto p = currentPreset (f.getFileNameWithoutExtension(), category);
    const auto text = es3::writePreset (p);

    if (const auto r = folder.createDirectory(); r.failed()) return r;
    if (! f.replaceWithData (text.data(), text.size())) return cannotWrite (f);              // grava em arquivo temporario e troca no fim
    auto info = processor.presetInfo();                                      // a UI a mostra nao muda ao salvar
    info.name = f.getFileNameWithoutExtension();
    info.category = category;
    info.factory = false;
    info.comment = utf8 (p.comment);
    info.location = locationOf (f);
    processor.setPresetInfo (info);
    processor.markAsLoaded();
    rescan();
    return juce::Result::ok();
}

juce::File PresetManager::currentFile() const
{
    const auto info = processor.presetInfo();
    if (info.factory || ! info.location.endsWithIgnoreCase (".es3")) return {};
    const auto f = juce::File::isAbsolutePath (info.location) ? juce::File (info.location) : userfolder::presets().getChildFile (info.location);
    return f.existsAsFile() ? f : juce::File();
}

void PresetManager::step (int direction)
{
    if (list.empty()) return;
    const int n = (int) list.size(), now = currentIndex();
    int next = now < 0 ? (direction > 0 ? 0 : n - 1) : (now + direction + n) % n;
    for (int tries = 0; tries < n && load (next).failed(); ++tries) next = (next + direction + n) % n;      // pula arquivos danificados
}

void PresetManager::reset()
{
    const auto before = processor.uiState();
    const auto shown = processor.faceInUse();
    if (! es3::isFamily (shown))
    {
        const auto& p = factoryPresets.front();
        startWith (p, utf8 (p.name), utf8 (p.category), true, utf8 (p.name));
        return;
    }
    // Com a UI de um dos cinco, o som inicial e o dele, montado para todos os controles dela funcionarem. A UI continua como estava. Dos
    // valores padrao do usuario so vale o Aliasing: a transposicao e as vozes sao controles do proprio sintetizador.
    es3::Preset p;
    p.patch = es3::familyStart (shown);
    p.patch[es3::P::Aliasing] = juce::SharedResourcePointer<Settings>()->get().defaultOf (es3::P::Aliasing);
    p.ui = es3::synthInfo (shown).key;
    apply (p, say ("Inicial ", "Init ") + es3::synthInfo (shown).name, {}, false, {});
    processor.setPanelChoice (before.panel, before.face);
}

juce::String PresetManager::copySound() const { return utf8 (es3::writePreset (currentPreset (currentName(), processor.presetInfo().category))); }

juce::Result PresetManager::pasteSound (const juce::String& text)
{
    std::string error;
    const auto found = es3::readPresets (text.toStdString(), error);
    if (found.empty()) return juce::Result::fail (utf8 (error));
    apply (found.front(), utf8 (found.front().name), utf8 (found.front().category), false, {});
    return juce::Result::ok();
}

// ==================================================================== presets do ES2 (.pst)
juce::Result PresetManager::loadPst (const juce::File& f, juce::StringArray& notes, bool withReport)
{
    juce::MemoryBlock data;
    if (f.getSize() > kMaxPresetFile || ! f.loadFileAsData (data)) return cannotOpen (f);
    es3::Es2Import result;
    es3::PstFile raw;
    if (const auto r = convertPst (data, f.getFileNameWithoutExtension(), f.getFileName(), result, raw); r.failed()) return r;
    apply (result.preset, f.getFileNameWithoutExtension(), {}, false, locationOf (f));

    juce::String report;
    for (const auto& n : result.notes) { notes.add (utf8 (n)); report << "- " << utf8 (n) << "\n"; }
    if (withReport && userfolder::reports().createDirectory().wasOk())
        userfolder::reports().getChildFile (f.getFileNameWithoutExtension() + ".txt").replaceWithText (report + "\n" + utf8 (es3::describePst (raw, f.getFileName().toStdString())));
    return juce::Result::ok();
}

juce::Result PresetManager::savePst (const juce::File& f, juce::StringArray& notes)
{
    std::vector<std::string> about;
    const auto bytes = es3::exportEs2 (currentPreset (f.getFileNameWithoutExtension(), {}), about);
    for (const auto& n : about) notes.add (utf8 (n));
    if (const auto r = f.getParentDirectory().createDirectory(); r.failed()) return r;
    return f.replaceWithData (bytes.data(), bytes.size()) ? juce::Result::ok() : cannotWrite (f);
}

// ==================================================================== importacao
bool PresetManager::lookForSynths (std::array<bool, es3::kNumSynths>& found, int files)
{
    for (; examinedUpTo < list.size() && files > 0; ++examinedUpTo)
    {
        const auto& e = list[examinedUpTo];
        if (e.factory || e.original >= 0 || ! examined.insert (e.location).second) continue;
        --files;
        std::string origin;
        if (e.inBank >= 0)
        {
            const auto& presets = bankFile (e.file);
            if (juce::isPositiveAndBelow (e.inBank, (int) presets.size())) origin = presets[(size_t) e.inBank].origin;
        }
        else if (juce::FileInputStream in (e.file); in.openedOk())
        {
            juce::MemoryBlock data;
            const bool pst = e.file.hasFileExtension ("pst");
            in.readIntoMemoryBlock (data, pst ? kMaxPresetFile : 4096);                // a linha vem no comeco, antes dos parametros
            es3::PstFile raw;
            std::string error;
            if (pst)
            {
                if (es3::readPst (static_cast<const std::uint8_t*> (data.getData()), data.getSize(), raw, error))
                    if (const auto s = es3::synthFromPlugin (raw.pluginId); s != es3::Synth::Count) origin = es3::synthInfo (s).key;
            }
            else
                for (const auto& line : juce::StringArray::fromLines (data.toString()))
                    if (line.upToFirstOccurrenceOf ("=", false, false).trim() == "origin") origin = line.fromFirstOccurrenceOf ("=", false, false).trim().toStdString();
        }
        found[(size_t) es3::synthFromKey (origin)] = true;
    }
    return examinedUpTo < list.size();
}

void PresetManager::addPst (const juce::MemoryBlock& data, const juce::String& what, const juce::String& folder, const juce::String& stem, ImportSummary& sum)
{
    es3::Es2Import result;
    es3::PstFile raw;
    if (const auto r = convertPst (data, stem, what, result, raw); r.failed())
    {
        sum.failures.add (r.getErrorMessage().replaceCharacter ('\n', ' '));
        sum.log << what << "\n    " << say ("NÃO CONVERTIDO: ", "NOT CONVERTED: ") << sum.failures[sum.failures.size() - 1] << "\n";
        return;
    }
    result.preset.category = folder.fromLastOccurrenceOf ("/", false, false).toStdString();
    const auto text = es3::writePreset (result.preset);
    const auto written = writeWithoutReplacing (userfolder::presets().getChildFile (folder).getChildFile (safeName (stem) + ".es3"), text.data(), text.size());
    if (written.outcome == SafeWrite::Outcome::Failed) { sum.failures.add (cannotWrite (written.file).getErrorMessage().replaceCharacter ('\n', ' ')); return; }
    ++(written.outcome == SafeWrite::Outcome::Written ? sum.converted : sum.existing);
    sum.synths[(size_t) es3::synthFromKey (result.preset.origin)] = true;
    sum.last = written.file;
    if (! result.notes.empty()) ++sum.approximate;
    sum.folders.addIfNotAlreadyThere (folder.upToFirstOccurrenceOf ("/", false, false));
    sum.log << what << "\n    -> " << written.file.getRelativePathFrom (userfolder::presets()) << "\n";
    for (const auto& n : result.notes) sum.log << "    - " << utf8 (n) << "\n";
}

// Um .es3 e copiado como esta; um .es3bank vira uma pasta com um arquivo por preset.
void PresetManager::addPresets (const juce::MemoryBlock& data, const juce::String& what, const juce::String& folder, const juce::String& stem, bool isBank, ImportSummary& sum)
{
    std::string error;
    const auto presets = parse (data, error);
    if (presets.empty()) { sum.failures.add (what + ": " + utf8 (error)); return; }
    for (const auto& p : presets) sum.synths[(size_t) es3::synthFromKey (p.origin)] = true;
    auto store = [&] (const juce::String& where, const juce::String& name, const void* bytes, size_t size)
    {
        const auto written = writeWithoutReplacing (userfolder::presets().getChildFile (where).getChildFile (safeName (name) + ".es3"), bytes, size);
        if (written.outcome == SafeWrite::Outcome::Failed) { sum.failures.add (cannotWrite (written.file).getErrorMessage().replaceCharacter ('\n', ' ')); return; }
        ++(written.outcome == SafeWrite::Outcome::Written ? sum.copied : sum.existing);
        sum.last = written.file;
        sum.folders.addIfNotAlreadyThere (where.upToFirstOccurrenceOf ("/", false, false));
        sum.log << what << "\n    -> " << written.file.getRelativePathFrom (userfolder::presets()) << "\n";
    };
    if (! isBank) { store (folder, stem, data.getData(), data.getSize()); return; }
    for (const auto& p : presets)
    {
        const auto text = es3::writePreset (p);
        store (joined (folder, safeFolder (utf8 (p.category))), utf8 (p.name), text.data(), text.size());
    }
}

void PresetManager::add (const ImportSource& source, const ImportSource::Item& item, const juce::String& folder, ImportSummary& sum)
{
    const bool pst = item.is ("pst"), bank = item.is ("es3bank");
    if (! pst && ! bank && ! item.is ("es3")) return;
    juce::MemoryBlock data;
    if (! source.read (item, data, kMaxPresetFile)) { sum.failures.add (item.name + ": " + say ("não foi possível ler", "could not be read")); return; }
    if (pst) addPst (data, joined (item.folder, item.name), folder, item.stem(), sum);
    else     addPresets (data, joined (item.folder, item.name), bank ? joined (folder, safeName (item.stem())) : folder, item.stem(), bank, sum);
}

void PresetManager::importFrom (const ImportSource& source, ImportSummary& sum)
{
    for (const auto& item : source.items()) add (source, item, joined (source.title(), item.folder), sum);
}

void PresetManager::importFiles (const juce::Array<juce::File>& files, ImportSummary& sum)
{
    for (const auto& f : files)
    {
        juce::MemoryBlock data;
        if (f.getSize() > kMaxPresetFile || ! f.loadFileAsData (data)) { sum.failures.add (f.getFileName() + ": " + say ("não foi possível ler", "could not be read")); continue; }
        const auto parent = safeName (f.getParentDirectory().getFileName()), stem = f.getFileNameWithoutExtension();
        if (f.hasFileExtension ("pst"))          addPst (data, f.getFullPathName(), parent, stem, sum);
        else if (f.hasFileExtension ("es3bank")) addPresets (data, f.getFullPathName(), safeName (stem), stem, true, sum);
        else                                     addPresets (data, f.getFullPathName(), parent, stem, false, sum);
    }
}

void PresetManager::finish (ImportSummary& sum)
{
    if (sum.log.isNotEmpty() || ! sum.failures.isEmpty())
    {
        const auto report = userfolder::reports().getChildFile (utf8 ("Última importação.txt"));
        if (userfolder::reports().createDirectory().wasOk() && report.replaceWithText (sum.log + "\n" + sum.failures.joinIntoString ("\n"))) sum.report = report;
    }
    rescan();
}

// ==================================================================== soundbanks
juce::StringArray PresetManager::soundbanks() const
{
    juce::StringArray names;
    for (const auto& f : userRoot.folders) if (userfolder::presets().getChildFile (f.title).isDirectory()) names.add (f.title);
    return names;
}

juce::Result PresetManager::createSoundbank (const juce::String& wanted, bool withCurrentSound)
{
    const auto name = safeName (wanted);
    if (wanted.trim().isEmpty()) return juce::Result::fail (say ("Digite um nome para o soundbank.", "Type a name for the soundbank."));
    const auto folder = userfolder::presets().getChildFile (name);
    const bool taken = folder.exists() || std::any_of (userRoot.folders.begin(), userRoot.folders.end(), [&] (const Folder& f) { return f.title.equalsIgnoreCase (name); });
    if (taken) return juce::Result::fail (say ("Já existe um soundbank com este nome.", "A soundbank with this name already exists."));
    if (const auto r = folder.createDirectory(); r.failed()) return r;
    if (withCurrentSound) return save (folder.getChildFile (safeName (currentName()) + ".es3"));
    rescan();
    return juce::Result::ok();
}

juce::Result PresetManager::exportSoundbank (const juce::String& name, const juce::File& destination, int& count)
{
    count = 0;
    const auto root = userfolder::presets().getChildFile (name);
    if (name.isEmpty() || ! root.isDirectory()) return juce::Result::fail (say ("Este soundbank não existe mais.", "This soundbank no longer exists."));
    std::string text = "# Soundbank do ES3: " + name.toStdString() + "\n";
    juce::StringArray damaged;
    const ImportSource source (root);
    for (const auto& item : source.items())
    {
        const bool pst = item.is ("pst"), single = pst || item.is ("es3");
        if (! single && ! item.is ("es3bank")) continue;
        if (pst && std::any_of (source.items().begin(), source.items().end(), [&] (const ImportSource::Item& other)
                                { return other.is ("es3") && other.folder == item.folder && other.stem().equalsIgnoreCase (item.stem()); })) continue;
        juce::MemoryBlock data;
        std::string error;
        std::vector<es3::Preset> presets;
        if (source.read (item, data, kMaxPresetFile))
        {
            es3::Es2Import converted;
            es3::PstFile raw;
            if (! pst) presets = parse (data, error);
            else if (convertPst (data, item.stem(), item.name, converted, raw).wasOk()) presets.push_back (converted.preset);
        }
        if (presets.empty()) damaged.add (item.name);
        for (auto& p : presets)
        {
            if (single) p.name = item.stem().toStdString();
            p.category = (single ? item.folder : joined (joined (item.folder, item.stem()), utf8 (p.category))).toStdString();
            text += "\n" + es3::writePreset (p);
            ++count;
        }
    }
    if (count == 0) return juce::Result::fail (say ("Não há presets neste soundbank.", "There are no presets in this soundbank."));
    if (! destination.replaceWithData (text.data(), text.size())) return cannotWrite (destination);
    if (! damaged.isEmpty()) return juce::Result::fail (say ("O soundbank foi exportado, mas estes arquivos não puderam ser lidos:\n", "The soundbank was exported, but these files could not be read:\n") + damaged.joinIntoString ("\n"));
    return juce::Result::ok();
}
