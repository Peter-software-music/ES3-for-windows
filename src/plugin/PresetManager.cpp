#include "PresetManager.h"

#include "ES3Assets.h"
#include "PluginProcessor.h"
#include "Text.h"
#include "UserFolder.h"
#include "dsp/DigiwaveImport.h"
#include "presets/Es2Import.h"

namespace
{
constexpr juce::int64 kMaxPresetFile = 16 * 1024 * 1024;

juce::String categoryTitle (const juce::String& portuguese)
{
    static const std::pair<const char*, const char*> english[] = {
        { "Ondas puras", "Pure waves" }, { "Osciladores", "Oscillators" }, { "Filtros", "Filters" }, { "Envelopes", "Envelopes" },
        { "Modulação", "Modulation" }, { "Efeitos", "Effects" }
    };
    if (es3::english())
        for (const auto& [pt, en] : english) if (portuguese == utf8 (pt)) return en;
    return portuguese;
}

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
    if (! es3::readPst (static_cast<const std::uint8_t*> (data.getData()), data.getSize(), raw, error) || ! es3::convertEs2 (raw, name.toStdString(), out, error))
        return juce::Result::fail (what + ":\n" + utf8 (error));
    for (const auto& n : out.notes) out.preset.comment += " " + n;           // os avisos acompanham o preset
    return juce::Result::ok();
}
}

PresetManager::PresetManager (ES3Processor& p) : processor (p)
{
    std::string error;
    factoryPresets = es3::readPresets (std::string (ES3Assets::fabrica_es3bank, (size_t) ES3Assets::fabrica_es3bankSize), error);
    jassert (error.empty());
    rescan();
    reset();            // uma janela nova ja comeca no primeiro preset de fabrica, o som inicial
}

// ==================================================================== lista
void PresetManager::rescan()
{
    list.clear();
    factoryRoot = { "Factory Presets", {}, {} };
    for (size_t i = 0; i < factoryPresets.size(); ++i)
    {
        const auto& p = factoryPresets[i];
        const auto title = categoryTitle (utf8 (p.category));
        if (factoryRoot.folders.empty() || factoryRoot.folders.back().title != title) factoryRoot.folders.push_back ({ title, {}, {} });
        factoryRoot.folders.back().presets.push_back ((int) list.size());
        list.push_back ({ utf8 (es3::english() ? p.englishName : p.name), utf8 (p.name), true, {}, (int) i });
    }

    userRoot = {};
    scan (userfolder::presets(), {}, userRoot, 0);
    std::erase_if (bankFiles, [] (const BankFile& b) { return ! b.file.existsAsFile(); });
}

void PresetManager::scan (const juce::File& where, const juce::String& path, Folder& into, int depth)
{
    if (depth > 12) return;
    const auto found = userfolder::list (where);
    for (const auto& f : found.folders)
    {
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
    return info.name;
}

juce::String PresetManager::currentComment() const
{
    const auto info = processor.presetInfo();
    if (info.factory && es3::english())
        for (const auto& p : factoryPresets) if (utf8 (p.name) == info.name) return utf8 (p.englishComment);
    return info.comment;
}

// ==================================================================== abrir e salvar
void PresetManager::apply (const es3::Preset& p, const juce::String& name, const juce::String& category, bool factory, const juce::String& location)
{
    processor.setPresetInfo ({ name, category, factory, p.unknown, utf8 (p.author), utf8 (p.comment), location });
    processor.setSound (p.patch, processor.withDefaultBank (p.patch, p.digiwaves));
    processor.markAsLoaded();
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
    p.unknown = info.unknown;
    p.author = info.author.toStdString();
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
    processor.setPresetInfo ({ f.getFileNameWithoutExtension(), category, false, p.unknown, utf8 (p.author), utf8 (p.comment), locationOf (f) });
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
    const auto& p = factoryPresets.front();
    apply (p, utf8 (p.name), utf8 (p.category), true, utf8 (p.name));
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
