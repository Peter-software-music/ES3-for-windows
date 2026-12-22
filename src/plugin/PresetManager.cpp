#include "PresetManager.h"

#include "ES3Assets.h"
#include "PluginProcessor.h"
#include "presets/Es2Import.h"

namespace
{
juce::String utf8 (const std::string& s) { return juce::String::fromUTF8 (s.data(), (int) s.size()); }
}

PresetManager::PresetManager (ES3Processor& p) : processor (p)
{
    rescan();
    reset();            // uma instancia nova ja comeca no primeiro preset de fabrica, o som inicial
}

juce::File PresetManager::userFolder()
{
    if (customFolder() != juce::File()) return customFolder();
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("ES3").getChildFile ("Presets");
}

void PresetManager::rescan()
{
    list.clear();
    std::string error;
    for (auto& p : es3::readPresets (std::string (ES3Assets::fabrica_es3bank, (size_t) ES3Assets::fabrica_es3bankSize), error))
    {
        Entry e;
        e.name = utf8 (p.name);
        e.category = utf8 (p.category);
        e.factory = true;
        e.preset = std::move (p);
        list.push_back (std::move (e));
    }
    jassert (error.empty());

    auto files = userFolder().findChildFiles (juce::File::findFiles, true, "*.es3");
    files.sort();
    for (const auto& f : files)
    {
        Entry e;
        e.name = f.getFileNameWithoutExtension();
        const auto folder = f.getParentDirectory();
        e.category = folder == userFolder() ? juce::String() : folder.getFileName();
        e.file = f;
        list.push_back (std::move (e));
    }
}

int PresetManager::currentIndex() const
{
    const auto info = processor.presetInfo();
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i].name == info.name && list[i].factory == info.factory) return (int) i;
    return -1;
}

void PresetManager::apply (const es3::Preset& p, const juce::String& name, const juce::String& category, bool factory)
{
    processor.setPatch (p.patch);
    processor.setPresetInfo ({ name, category, factory, p.unknown, utf8 (p.author), utf8 (p.comment) });
}

juce::Result PresetManager::load (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return juce::Result::fail ("Preset inexistente.");
    const auto e = list[(size_t) index];
    if (! e.factory) return loadFile (e.file);
    apply (e.preset, e.name, e.category, true);
    return juce::Result::ok();
}

juce::Result PresetManager::loadFile (const juce::File& f)
{
    juce::MemoryBlock data;
    if (f.getSize() > 4 * 1024 * 1024 || ! f.loadFileAsData (data))
        return juce::Result::fail (juce::String::fromUTF8 ("Não foi possível abrir o arquivo:\n") + f.getFullPathName());
    std::string error;
    const auto presets = es3::readPresets (data.toString().toStdString(), error);
    if (presets.empty()) return juce::Result::fail (f.getFileName() + ":\n" + utf8 (error));
    apply (presets.front(), f.getFileNameWithoutExtension(), utf8 (presets.front().category), false);
    return juce::Result::ok();
}

juce::Result PresetManager::save (const juce::File& f, const juce::String& category)
{
    es3::Preset p;
    p.name = f.getFileNameWithoutExtension().toStdString();
    p.category = category.toStdString();
    p.patch = processor.getPatch();
    const auto info = processor.presetInfo();
    p.unknown = info.unknown;
    p.author = info.author.toStdString();
    p.comment = info.factory ? std::string() : info.comment.toStdString();      // a descricao de fabrica pode nao valer para o som editado
    const auto text = es3::writePreset (p);

    if (const auto r = f.getParentDirectory().createDirectory(); r.failed()) return r;
    if (! f.replaceWithData (text.data(), text.size()))              // grava em arquivo temporario e troca no fim
        return juce::Result::fail (juce::String::fromUTF8 ("Não foi possível gravar:\n") + f.getFullPathName());
    processor.setPresetInfo ({ f.getFileNameWithoutExtension(), category, false, p.unknown, info.author, utf8 (p.comment) });
    rescan();
    return juce::Result::ok();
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
    if (! list.empty() && list.front().factory) load (0);
    else { processor.setPatch (es3::Patch()); processor.setPresetInfo ({}); }
}

// ---------------------------------------------------------------------------------- presets do ES2 (.pst)
namespace
{
juce::Result convertPst (const juce::File& f, es3::Es2Import& out, es3::PstFile& raw)
{
    juce::MemoryBlock data;
    if (f.getSize() > 16 * 1024 * 1024 || ! f.loadFileAsData (data))
        return juce::Result::fail (juce::String::fromUTF8 ("Não foi possível abrir o arquivo:\n") + f.getFullPathName());
    std::string error;
    if (! es3::readPst (static_cast<const std::uint8_t*> (data.getData()), data.getSize(), raw, error)
        || ! es3::convertEs2 (raw, f.getFileNameWithoutExtension().toStdString(), out, error))
        return juce::Result::fail (f.getFileName() + ":\n" + utf8 (error));
    for (const auto& n : out.notes) out.preset.comment += " " + n;           // os avisos acompanham o preset
    return juce::Result::ok();
}
}

juce::Result PresetManager::loadPst (const juce::File& f, juce::StringArray& notes)
{
    es3::Es2Import result;
    es3::PstFile raw;
    if (const auto r = convertPst (f, result, raw); r.failed()) return r;
    apply (result.preset, f.getFileNameWithoutExtension(), {}, false);

    juce::String report;
    for (const auto& n : result.notes) { notes.add (utf8 (n)); report << "- " << utf8 (n) << "\n"; }
    if (reportFolder().createDirectory().wasOk())
        reportFolder().getChildFile (f.getFileNameWithoutExtension() + ".txt").replaceWithText (report + "\n" + utf8 (es3::describePst (raw, f.getFileName().toStdString())));
    return juce::Result::ok();
}

PresetManager::ImportSummary PresetManager::importPst (const juce::Array<juce::File>& filesOrFolders)
{
    ImportSummary sum;
    juce::String log;
    const auto root = userFolder().getChildFile ("ES2 importados");

    auto one = [&] (const juce::File& f, const juce::String& category)
    {
        es3::Es2Import result;
        es3::PstFile raw;
        if (const auto r = convertPst (f, result, raw); r.failed())
        {
            sum.failures.add (r.getErrorMessage().replaceCharacter ('\n', ' '));
            log << f.getFullPathName() << juce::String::fromUTF8 ("\n    NÃO CONVERTIDO: ") << sum.failures[sum.failures.size() - 1] << "\n";
            return;
        }
        result.preset.category = category.fromLastOccurrenceOf ("/", false, false).toStdString();
        const auto text = es3::writePreset (result.preset);
        auto same = [&] (const juce::File& existing) { juce::MemoryBlock m; return existing.loadFileAsData (m) && m.matches (text.data(), text.size()); };

        // um arquivo ja existente com outro conteudo nao e tocado: o novo recebe "(2)", "(3)"...
        const auto folder = root.getChildFile (category);
        auto target = folder.getChildFile (f.getFileNameWithoutExtension() + ".es3");
        for (int n = 2; target.existsAsFile() && ! same (target); ++n)
            target = folder.getChildFile (f.getFileNameWithoutExtension() + " (" + juce::String (n) + ").es3");
        if (target.existsAsFile()) ++sum.existing;
        else if (folder.createDirectory().failed() || ! target.replaceWithData (text.data(), text.size()))
        {
            sum.failures.add (juce::String::fromUTF8 ("Não foi possível gravar ") + target.getFullPathName());
            return;
        }
        else ++sum.converted;
        if (! result.notes.empty()) ++sum.approximate;
        log << f.getFullPathName() << "\n    -> " << target.getRelativePathFrom (userFolder()) << "\n";
        for (const auto& n : result.notes) log << "    - " << utf8 (n) << "\n";
    };

    for (const auto& item : filesOrFolders)
    {
        if (! item.isDirectory()) { one (item, item.getParentDirectory().getFileName()); continue; }
        auto files = item.findChildFiles (juce::File::findFiles, true, "*.pst");
        files.sort();
        for (const auto& f : files)
        {
            const auto parent = f.getParentDirectory();
            one (f, parent == item ? item.getFileName() : parent.getRelativePathFrom (item).replaceCharacter ('\\', '/'));
        }
    }

    sum.report = reportFolder().getChildFile (juce::String::fromUTF8 ("Última importação.txt"));
    if (reportFolder().createDirectory().failed() || ! sum.report.replaceWithText (log)) sum.report = juce::File();
    rescan();
    return sum;
}
