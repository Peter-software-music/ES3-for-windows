#include "DigiwaveLibrary.h"

#include "Text.h"
#include "UserFolder.h"

namespace
{
constexpr juce::int64 kMaxFileSize = 1024 * 1024;          // um ciclo cabe com folga; o que passa disso e uma gravacao

bool readSource (const void* data, size_t size, const std::string& name, es3::DigiwaveSource& out, std::string& error)
{
    es3::WaveFile file;
    return es3::readWaveFile (static_cast<const std::uint8_t*> (data), size, file, error) && es3::analyseWave (file, name, out, error);
}
}

DigiwaveLibrary::DigiwaveLibrary() { rescan(); }

DigiwaveLibrary::Folder DigiwaveLibrary::tree() const { const juce::ScopedLock l (lock); return root; }
bool DigiwaveLibrary::hasEs2() const                  { const juce::ScopedLock l (lock); return ! es2.empty(); }

// ==================================================================== leitura da pasta
void DigiwaveLibrary::scan (const juce::File& where, Folder& into, int depth)
{
    if (depth > 12) return;
    const auto found = userfolder::list (where);
    for (const auto& f : found.folders)
    {
        Folder sub;
        sub.title = f.getFileName();
        sub.path = into.path.isEmpty() ? sub.title : into.path + "/" + sub.title;
        scan (f, sub, depth + 1);
        if (! sub.waves.empty() || ! sub.folders.empty()) into.folders.push_back (std::move (sub));
    }
    juce::StringArray used;
    for (const auto& f : found.files)
    {
        if (! f.hasFileExtension (kExtensions) || f.getSize() > kMaxFileSize) continue;
        if (const auto bad = unreadable.find (f.getFullPathName()); bad != unreadable.end() && bad->second == f.getLastModificationTime().toMilliseconds()) continue;
        const auto stem = f.getFileNameWithoutExtension();
        const auto shown = used.contains (stem) ? f.getFileName() : stem;          // "a.wav" e "a.aif" na mesma pasta
        used.add (shown);
        into.waves.push_back ({ shown, { into.path.isEmpty() ? "." : into.path.toStdString(), shown.toStdString() }, f });
    }
}

void DigiwaveLibrary::rescan()
{
    const juce::ScopedLock l (lock);
    const auto now = userfolder::fingerprint (userfolder::digiwaves()) + unreadable.size();
    if (counter.load() > 0 && now == print) return;
    print = now;

    root = {};
    scan (userfolder::digiwaves(), root, 0);

    // ---- ondas do ES2: podem estar todas juntas ou espalhadas. Se um nome se repete, vale o da pasta com mais ondas do ES2
    std::vector<Folder*> all;
    auto collect = [&all] (auto&& self, Folder& f) -> void { all.push_back (&f); for (auto& s : f.folders) self (self, s); };
    collect (collect, root);
    auto known = [] (const Folder& f) { return std::count_if (f.waves.begin(), f.waves.end(), [] (const Wave& w) { return es3::es2DigiwaveNumber (w.name.toStdString()) >= 0; }); };
    std::stable_sort (all.begin(), all.end(), [&] (const Folder* a, const Folder* b) { return known (*a) > known (*b); });
    std::array<Wave*, (size_t) es3::kNumDigiwaves> chosen {};
    std::vector<std::string> names;
    for (auto* f : all)
        for (auto& w : f->waves)
            if (const int n = es3::es2DigiwaveNumber (w.name.toStdString()); n >= 0 && chosen[(size_t) n] == nullptr)
            {
                chosen[(size_t) n] = &w;
                names.push_back (w.name.toStdString());
            }
    es2.clear();
    if (es3::looksLikeEs2Set (names))
        for (int n = 0; n < es3::kNumDigiwaves; ++n)
            if (auto* w = chosen[(size_t) n])
            {
                w->name = es3::es2DigiwaveNames()[(size_t) n];
                w->ref = { es3::kEs2Bank, w->name.toStdString() };
                es2.push_back (*w);
            }

    // ---- as demais formam um banco por pasta
    banks.clear();
    for (auto* f : all)
    {
        std::stable_sort (f->waves.begin(), f->waves.end(), [] (const Wave& a, const Wave& b)
        {
            const bool ea = a.ref.bank == es3::kEs2Bank, eb = b.ref.bank == es3::kEs2Bank;
            return ea != eb ? ea : (ea && es3::es2DigiwaveNumber (a.ref.wave) < es3::es2DigiwaveNumber (b.ref.wave));
        });
        for (const auto& w : f->waves)
            if (w.ref.bank != es3::kEs2Bank) banks[w.ref.bank].push_back (w);
    }
    counter.fetch_add (1, std::memory_order_release);
    sendChangeMessage();
}

// ==================================================================== tabelas para o motor
// Devolve nada se algum arquivo nao serve; ele fica anotado e sai da lista na proxima leitura da pasta. Assim os
// numeros das ondas sempre correspondem aos nomes.
DigiwaveLibrary::Tables DigiwaveLibrary::load (const juce::String& key, const std::vector<Wave>& waves, bool isEs2)
{
    juce::uint64 now = waves.size();
    for (const auto& w : waves)
        now = now * 31 + (juce::uint64) (w.file.getFullPathName().hashCode64() ^ w.file.getLastModificationTime().toMilliseconds() ^ (w.file.getSize() << 40));
    auto& entry = cache[key];
    if (entry.tables != nullptr && entry.print == now) return entry.tables;

    std::vector<es3::DigiwaveSource> sources;
    bool complete = true;
    for (const auto& w : waves)
    {
        juce::MemoryBlock data;
        es3::DigiwaveSource source;
        std::string error;
        if (w.file.loadFileAsData (data) && readSource (data.getData(), data.getSize(), w.ref.wave, source, error)) { sources.push_back (std::move (source)); continue; }
        unreadable[w.file.getFullPathName()] = w.file.getLastModificationTime().toMilliseconds();
        complete = false;
    }
    if (! complete || sources.empty()) return nullptr;
    if (isEs2) es3::arrangeAsEs2 (sources);
    entry.tables = std::make_shared<const es3::DigiwaveBank> (sources);
    entry.print = now;
    return entry.tables;
}

DigiwaveLibrary::Found DigiwaveLibrary::lookUp (const es3::DigiwaveRef& ref)
{
    if (ref.bank == es3::kEs2Bank)
        return es2.empty() ? Found() : Found { load ("es2", es2, true), juce::jmax (0, es3::es2DigiwaveNumber (ref.wave)) };

    const auto bank = banks.find (ref.bank);
    if (bank == banks.end()) return {};
    const auto& waves = bank->second;
    const auto at = std::find_if (waves.begin(), waves.end(), [&] (const Wave& w) { return w.ref.wave == ref.wave; });
    if (at == waves.end()) return {};

    // o motor recebe no maximo 100 ondas por vez; pastas maiores sao divididas
    const int position = (int) (at - waves.begin()), part = position / es3::kNumDigiwaves, first = part * es3::kNumDigiwaves;
    const std::vector<Wave> some (waves.begin() + first, waves.begin() + juce::jmin ((int) waves.size(), first + es3::kNumDigiwaves));
    return { load (utf8 (ref.bank) + "|" + juce::String (part), some, false), position - first };
}

DigiwaveLibrary::Found DigiwaveLibrary::find (const es3::DigiwaveRef& ref)
{
    const juce::ScopedLock l (lock);
    for (int attempt = 0; attempt < 20; ++attempt)
    {
        const auto before = unreadable.size();
        const auto found = lookUp (ref);
        if (unreadable.size() == before) return found;
        rescan();
    }
    return {};
}

// ==================================================================== importacao
void DigiwaveLibrary::store (const juce::String& folder, const juce::String& name, const juce::MemoryBlock& data, ImportResult& result)
{
    es3::DigiwaveSource ignored;
    std::string error;
    if (! readSource (data.getData(), data.getSize(), name.toStdString(), ignored, error)) { result.failures.add (name + ": " + utf8 (error)); return; }
    const auto written = writeWithoutReplacing (userfolder::digiwaves().getChildFile (folder).getChildFile (name), data.getData(), data.getSize());
    if (written.outcome == SafeWrite::Outcome::Failed) { result.failures.add (name + ": " + say ("não foi possível gravar", "could not be written")); return; }
    ++(written.outcome == SafeWrite::Outcome::Written ? result.waves : result.existing);
    result.folders.addIfNotAlreadyThere (folder.upToFirstOccurrenceOf ("/", false, false));
}

void DigiwaveLibrary::importFrom (const ImportSource& source, ImportResult& result)
{
    for (const auto& item : source.items())
    {
        if (! item.is (kExtensions)) continue;
        juce::MemoryBlock data;
        if (! source.read (item, data, kMaxFileSize)) { result.failures.add (item.name + ": " + say ("grande demais para ser uma onda de ciclo único", "too large to be a single-cycle wave")); continue; }
        store (item.folder.isEmpty() ? source.title() : source.title() + "/" + item.folder, item.name, data, result);
    }
    rescan();
}

void DigiwaveLibrary::importFiles (const juce::Array<juce::File>& files, ImportResult& result)
{
    for (const auto& f : files)
    {
        juce::MemoryBlock data;
        if (f.getSize() > kMaxFileSize || ! f.loadFileAsData (data)) { result.failures.add (f.getFileName() + ": " + say ("grande demais para ser uma onda de ciclo único", "too large to be a single-cycle wave")); continue; }
        store (userfolder::legalName (f.getParentDirectory().getFileName()), f.getFileName(), data, result);
    }
    rescan();
}
