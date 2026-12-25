#include "UserFolder.h"

#include "Settings.h"
#include "Text.h"

namespace
{
juce::CriticalSection& rootLock() { static juce::CriticalSection c; return c; }
juce::File& customRoot()          { static juce::File f; return f; }
}

namespace userfolder
{
juce::File root()
{
    {
        const juce::ScopedLock l (rootLock());
        if (customRoot() != juce::File()) return customRoot();
    }
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("ES3");
}

void setRoot (const juce::File& f) { const juce::ScopedLock l (rootLock()); customRoot() = f; }

juce::uint64 fingerprint (const juce::File& folder)
{
    juce::uint64 sum = 1469598103934665603ull;
    int count = 0;
    if (folder.isDirectory())
        for (const auto& e : juce::RangedDirectoryIterator (folder, true, "*", juce::File::findFilesAndDirectories, juce::File::FollowSymlinks::noCycles))
        {
            // a ordem em que o sistema lista os arquivos nao importa: cada um entra somado
            auto h = (juce::uint64) e.getFile().getFullPathName().hashCode64();
            h = (h ^ (juce::uint64) (e.isDirectory() ? 0 : e.getModificationTime().toMilliseconds())) * 1099511628211ull;
            h = (h ^ (juce::uint64) (e.isDirectory() ? -1 : e.getFileSize())) * 1099511628211ull;
            sum += h ^ (h >> 29);
            ++count;
        }
    return sum + (juce::uint64) count;
}

bool isHiddenName (const juce::String& name) { return name.isEmpty() || name.startsWithChar ('.') || name == "__MACOSX"; }

bool sameContent (const juce::File& f, const void* data, size_t size)
{
    juce::MemoryBlock m;
    return f.getSize() == (juce::int64) size && f.loadFileAsData (m) && m.matches (data, size);
}

juce::String legalName (const juce::String& wanted)
{
    const auto name = juce::File::createLegalFileName (wanted).trim().trimCharactersAtStart (".").trimCharactersAtEnd (". ");
    // nomes de dispositivos: o Windows nao cria arquivos assim, nem com extensao
    static const juce::StringArray reserved { "CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
                                              "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9" };
    return reserved.contains (name.upToFirstOccurrenceOf (".", false, false).trim(), true) ? "_" + name : name;
}

juce::String relativePath (const juce::File& f, const juce::File& from) { return f.getRelativePathFrom (from).replaceCharacter ('\\', '/'); }

Listing list (const juce::File& folder)
{
    Listing l;
    if (! folder.isDirectory()) return l;
    for (const auto& e : juce::RangedDirectoryIterator (folder, false, "*", juce::File::findFilesAndDirectories))
        if (! isHiddenName (e.getFile().getFileName())) (e.isDirectory() ? l.folders : l.files).add (e.getFile());
    for (auto* some : { &l.folders, &l.files })
        std::sort (some->begin(), some->end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return l;
}

juce::StringArray deliveries (const juce::File& folder, const juce::String& list)
{
    if (! folder.isDirectory()) return {};                              // apagada inteira: a entrega recomeca
    const bool here = hasDeliveries (list);
    auto lines = juce::StringArray::fromLines ((here ? root().getChildFile (list) : Settings::file().getSiblingFile (list)).loadFileAsString());
    if (! here && lines[0] != folder.getFullPathName()) return {};
    lines.remove (0);
    lines.removeEmptyStrings();
    return lines;
}

bool setDeliveries (const juce::String& list, juce::StringArray lines)
{
    lines.insert (0, say ("Com esta lista o ES3 sabe o que já gravou aqui, para não trazer de volta o que você apagou, moveu ou mudou.",
                          "With this list ES3 knows what it has already written here, so it does not bring back what you deleted, moved or changed."));
    return root().createDirectory().wasOk() && root().getChildFile (list).replaceWithText (lines.joinIntoString ("\n") + "\n");
}
}

// ==================================================================== vigia
// O ponto de partida e lido aqui, e nao no thread: com o computador ocupado ele demora a comecar, e o que mudasse antes disso passaria em branco.
FolderWatcher::FolderWatcher()
    : Thread ("ES3 pastas"), lastPresets (userfolder::fingerprint (userfolder::presets())), lastWaves (userfolder::fingerprint (userfolder::digiwaves()))
{
    startThread (juce::Thread::Priority::low);
}
FolderWatcher::~FolderWatcher() { stopThread (5000); }

void FolderWatcher::run()
{
    juce::uint32 before = 0;
    while (! threadShouldExit())
    {
        const auto start = juce::Time::getMillisecondCounter();
        if (const auto now = userfolder::fingerprint (userfolder::presets()); now != lastPresets) { lastPresets = now; presets.fetch_add (1); }
        if (const auto now = userfolder::fingerprint (userfolder::digiwaves()); now != lastWaves) { lastWaves = now; digiwaves.fetch_add (1); }
        // pastas enormes sao conferidas mais devagar; uma demora isolada, com o computador ocupado, nao conta
        const auto took = juce::Time::getMillisecondCounter() - start;
        wait (juce::jlimit (2000, 30000, 20 * (int) juce::jmin (took, before)));
        before = took;
    }
}
