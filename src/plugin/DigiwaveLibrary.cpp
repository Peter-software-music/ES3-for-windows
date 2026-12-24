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

juce::String nativeTitle (bool english) { return english ? "ES3 Digiwaves" : "Digiwaves do ES3"; }

int nativeNumber (const juce::String& name)
{
    const auto& names = es3::digiwaveNames();
    for (int i = 0; i < es3::kNumDigiwaves; ++i) if (name.equalsIgnoreCase (utf8 (names[(size_t) i]))) return i;
    return -1;
}

// Um ciclo de 512 amostras em WAV de 24 bits: abre em qualquer editor e guarda os 128 harmonicos inteiros.
juce::MemoryBlock nativeFile (const es3::DigiwaveSource& wave)
{
    constexpr int n = 512;
    std::array<double, (size_t) n> x {};
    double peak = 1.0e-9;
    for (int i = 0; i < n; ++i)
    {
        for (int k = 1; k <= es3::kDigiHarmonics; ++k)
        {
            const double a = 2.0 * es3::kPi * (double) ((i * k) % n) / n;
            x[(size_t) i] += wave.c[(size_t) k] * std::cos (a) + wave.s[(size_t) k] * std::sin (a);
        }
        peak = std::max (peak, std::fabs (x[(size_t) i]));
    }
    juce::MemoryOutputStream out;
    out.write ("RIFF", 4); out.writeInt (36 + 3 * n); out.write ("WAVEfmt ", 8); out.writeInt (16);
    out.writeShort (1); out.writeShort (1); out.writeInt (44100); out.writeInt (3 * 44100); out.writeShort (3); out.writeShort (24);
    out.write ("data", 4); out.writeInt (3 * n);
    for (double v : x)
    {
        const int s = juce::roundToInt (v * 0.9 / peak * 8388607.0);
        for (int b = 0; b < 3; ++b) out.writeByte ((char) ((s >> (8 * b)) & 0xff));
    }
    return out.getMemoryBlock();
}
constexpr juce::int64 kNativeSize = 44 + 3 * 512;

juce::String printOf (const juce::MemoryBlock& data)
{
    juce::uint64 h = 1469598103934665603ull;                    // FNV-1a
    for (char c : data) h = (h ^ (juce::uint8) c) * 1099511628211ull;
    return juce::String::toHexString ((juce::int64) h);
}

// O sintetizador de onde vem uma onda, pelo nome do arquivo ou da pasta mais proxima. Es2: nenhum outro nome.
es3::Synth ownerOf (const DigiwaveLibrary::Folder& folder, const DigiwaveLibrary::Wave& w)
{
    auto known = [] (es3::Synth s) { return s != es3::Synth::Count && s != es3::Synth::Es3; };
    if (const auto s = es3::synthFromName (w.file.getFileNameWithoutExtension().toStdString()); known (s)) return s;
    auto parts = juce::StringArray::fromTokens (folder.path, "/", "");
    for (int i = parts.size(); --i >= 0;) if (const auto s = es3::synthFromName (parts[i].toStdString()); known (s)) return s;
    return es3::Synth::Es2;
}
}

DigiwaveLibrary::DigiwaveLibrary() { readNativeRecord(); rescan(); }

DigiwaveLibrary::Folder DigiwaveLibrary::tree() const { const juce::ScopedLock l (lock); return root; }
DigiwaveLibrary::Folder DigiwaveLibrary::native() const { const juce::ScopedLock l (lock); return nativeFolder; }
bool DigiwaveLibrary::hasWavesOf (es3::Synth s) const    { const juce::ScopedLock l (lock); return present[(size_t) s]; }

juce::StringArray DigiwaveLibrary::basicNames (es3::Synth synth) const
{
    const juce::ScopedLock l (lock);
    const juce::String names[] { say ("senoide", "sine"), say ("triângulo", "triangle"), say ("dente de serra", "sawtooth"), say ("quadrada", "square"), say ("pulso", "pulse") };
    juce::StringArray found;
    for (size_t i = 0; i < std::size (names); ++i) if (basic[(size_t) synth][i].name.isNotEmpty()) found.add (names[i]);
    return found;
}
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

// ==================================================================== ondas nativas como arquivos
juce::File DigiwaveLibrary::nativeRecord() const { return Settings::file().getSiblingFile ("Digiwaves de fabrica.txt"); }

// A pasta na primeira linha; em cada uma das outras, o resumo, a data e o nome de uma onda entregue.
void DigiwaveLibrary::readNativeRecord()
{
    delivered.clear();
    const auto lines = juce::StringArray::fromLines (nativeRecord().loadFileAsString());
    if (lines[0] != userfolder::digiwaves().getFullPathName() || ! userfolder::digiwaves().isDirectory()) return;
    for (int i = 1; i < lines.size(); ++i)
        if (const auto parts = juce::StringArray::fromTokens (lines[i], " ", ""); parts.size() == 3) delivered[parts[2]] = { parts[0], parts[1].getLargeIntValue() };
}

int DigiwaveLibrary::nativeContent (const juce::File& f)
{
    if (delivered.empty() || f.getSize() != kNativeSize) return -1;
    const auto time = f.getLastModificationTime().toMilliseconds();
    auto& seen = contents[f.getFullPathName()];
    if (seen.first == time) return seen.second;
    seen = { time, -1 };
    // a data de cada arquivo e diferente das outras: se ela nao mudou, o conteudo tambem nao
    for (const auto& [name, d] : delivered) if (d.time == time) return seen.second = nativeNumber (name);
    juce::MemoryBlock data;
    if (f.loadFileAsData (data))
        for (const auto print = printOf (data); const auto& [name, d] : delivered) if (d.print == print) seen.second = nativeNumber (name);
    return seen.second;
}

juce::Result DigiwaveLibrary::installNative (bool restore, int* written)
{
    const juce::ScopedLock l (lock);
    readNativeRecord();
    const auto before = delivered;
    if (! restore && (int) before.size() == es3::kNumDigiwaves) return juce::Result::ok();
    const auto other = userfolder::digiwaves().getChildFile (nativeTitle (! es3::english()));
    const auto folder = other.isDirectory() ? other : userfolder::digiwaves().getChildFile (nativeTitle (es3::english()));
    auto failed = [] (const juce::File& f) { return juce::Result::fail (say ("Não foi possível gravar:\n", "Could not write:\n") + f.getFullPathName()); };
    if (folder.createDirectory().failed()) return failed (folder);
    juce::StringArray record (userfolder::digiwaves().getFullPathName());
    const auto newest = juce::Time::getCurrentTime().toMilliseconds() / 1000 * 1000;
    for (int i = 0; i < es3::kNumDigiwaves; ++i)
    {
        const auto name = utf8 (es3::digiwaveNames()[(size_t) i]);
        const auto file = folder.getChildFile (name + ".wav");
        const auto data = nativeFile (es3::nativeDigiwaves()[(size_t) i]);
        const bool same = userfolder::sameContent (file, data.getData(), data.getSize());
        if (! same && (restore || (before.count (name) == 0 && ! file.exists())))
        {
            if (! file.replaceWithData (data.getData(), data.getSize())) return failed (file);
            file.setLastModificationTime (juce::Time (newest - 4000 * i));
            if (written != nullptr) ++*written;
        }
        const auto time = file.existsAsFile() && userfolder::sameContent (file, data.getData(), data.getSize()) ? file.getLastModificationTime().toMilliseconds() : 0;
        record.add (printOf (data) + " " + juce::String (time) + " " + name);
    }
    if (! nativeRecord().getParentDirectory().createDirectory().wasOk() || ! nativeRecord().replaceWithText (record.joinIntoString ("\n") + "\n")) return failed (nativeRecord());
    contents.clear();
    readNativeRecord();
    print = 0;
    rescan();
    return juce::Result::ok();
}

// Separa a pasta das nativas do resto. Um arquivo com o nome de uma nativa e ela; os outros sao Digiwaves comuns.
void DigiwaveLibrary::takeNative()
{
    nativeFolder = {};
    changed = {};
    if (delivered.empty()) return;
    nativeFolder.title = nativeTitle (es3::english());
    auto& at = root.folders;
    for (bool english : { es3::english(), ! es3::english() })
        if (const auto f = std::find_if (at.begin(), at.end(), [&] (const Folder& x) { return x.title.equalsIgnoreCase (nativeTitle (english)); }); f != at.end())
        {
            for (auto& w : f->waves)
                if (const int n = nativeNumber (w.file.getFileNameWithoutExtension()); n >= 0 && std::none_of (nativeFolder.waves.begin(), nativeFolder.waves.end(), [&] (const Wave& x) { return x.ref.bank.empty() && nativeNumber (x.name) == n; }))
                {
                    w.name = utf8 (es3::digiwaveNames()[(size_t) n]);
                    w.ref = { {}, es3::digiwaveNames()[(size_t) n] };
                    if (nativeContent (w.file) != n) changed[(size_t) n] = w;
                }
            nativeFolder.path = f->path;
            nativeFolder.waves.insert (nativeFolder.waves.end(), f->waves.begin(), f->waves.end());
            for (auto& s : f->folders) nativeFolder.folders.push_back (std::move (s));
            at.erase (f);
        }
    auto rank = [] (const Wave& w) { return w.ref.bank.empty() ? nativeNumber (w.name) : 1000; };
    std::stable_sort (nativeFolder.waves.begin(), nativeFolder.waves.end(), [&] (const Wave& a, const Wave& b) { return rank (a) < rank (b); });
}

DigiwaveLibrary::Tables DigiwaveLibrary::nativeTables()
{
    const juce::ScopedLock l (lock);
    juce::uint64 now = 0;
    for (size_t i = 0; i < changed.size(); ++i)
        if (const auto& f = changed[i].file; changed[i].name.isNotEmpty())
            now = now * 31 + (juce::uint64) (i + 1 + (size_t) f.getSize() * 128) + (juce::uint64) f.getLastModificationTime().toMilliseconds() * 1000003;
    if (now == nativePrint) return nativeBank;
    nativePrint = now;
    auto sources = es3::nativeDigiwaves();
    bool any = false;
    for (size_t i = 0; i < changed.size(); ++i)
    {
        juce::MemoryBlock data;
        es3::DigiwaveSource source;
        std::string error;
        if (changed[i].name.isEmpty() || ! changed[i].file.loadFileAsData (data) || ! readSource (data.getData(), data.getSize(), sources[i].name, source, error)) continue;
        sources[i] = std::move (source);
        any = true;
    }
    nativeBank = any ? std::make_shared<const es3::DigiwaveBank> (sources) : nullptr;
    return nativeBank;
}

// ==================================================================== ondas basicas
// Em cada pasta, os arquivos com nome de onda basica. "sine" tambem e a primeira Digiwave do ES2: sozinha no meio delas, e
// uma Digiwave; junto de "saw", "square"... serve para as duas coisas. Se ha mais de um conjunto do mesmo sintetizador, vale
// o mais completo.
void DigiwaveLibrary::findBasicWaves (const std::vector<Folder*>& all)
{
    basic = {};
    present = {};
    hidden.clear();
    recognised.clear();
    const bool inUse = settings->get().waves != Settings::Waves::Es3;
    std::array<int, (size_t) es3::kNumSynths> most {};
    for (auto* f : all)
    {
        std::array<std::array<const Wave*, (size_t) es3::kNumBasicWaves>, (size_t) es3::kNumSynths> here {};
        std::array<int, (size_t) es3::kNumSynths> found {};
        int es2Waves = 0;
        for (const auto& w : f->waves)
        {
            if (w.own) continue;
            const auto stem = w.file.getFileNameWithoutExtension().toStdString();
            const auto owner = (size_t) ownerOf (*f, w);
            present[owner] = true;
            es2Waves += es3::es2DigiwaveNumber (stem) > 0 ? 1 : 0;
            if (const int b = es3::basicWaveNumber (stem); b >= 0 && here[owner][(size_t) b] == nullptr) { here[owner][(size_t) b] = &w; ++found[owner]; }
        }
        const auto sine = (size_t) es3::BasicWave::Sine;
        const bool withDigiwaves = es2Waves >= 10;
        juce::Array<juce::File> taken;
        for (size_t s = 0; s < here.size(); ++s)
        {
            if (found[s] == 0 || (found[s] == 1 && here[s][sine] != nullptr && withDigiwaves)) continue;
            for (size_t b = 0; b < here[s].size(); ++b)
                if (here[s][b] != nullptr)
                {
                    recognised.add (here[s][b]->file);
                    if (basic[s][b].name.isEmpty() || found[s] > most[s]) basic[s][b] = *here[s][b];
                }
            most[s] = juce::jmax (most[s], found[s]);
            for (const auto& w : f->waves)
                if (! w.own && (size_t) ownerOf (*f, w) == s && es3::basicWaveNumber (w.file.getFileNameWithoutExtension().toStdString()) >= 0) taken.add (w.file);
        }
        if (inUse)
            std::erase_if (f->waves, [&] (const Wave& w)
            {
                if (! taken.contains (w.file)) return false;
                hidden.push_back (w);
                return ! (es3::basicWaveNumber (w.file.getFileNameWithoutExtension().toStdString()) == (int) sine && withDigiwaves);
            });
    }
}

void DigiwaveLibrary::rescan()
{
    const juce::ScopedLock l (lock);
    const auto now = (userfolder::fingerprint (userfolder::digiwaves()) + unreadable.size()) * 16 + (juce::uint64) settings->get().waves * 2 + (es3::english() ? 1 : 0);
    if (counter.load() > 0 && now == print) return;
    print = now;

    root = {};
    scan (userfolder::digiwaves(), root, 0);
    takeNative();

    // ---- ondas do ES2: podem estar todas juntas ou espalhadas. Se um nome se repete, vale o da pasta com mais ondas do ES2
    std::vector<Folder*> all;
    auto collect = [&all] (auto&& self, Folder& f) -> void { all.push_back (&f); for (auto& s : f.folders) self (self, s); };
    collect (collect, root);
    for (auto* f : all) for (auto& w : f->waves) w.own = nativeContent (w.file) >= 0;
    findBasicWaves (all);
    auto known = [] (const Folder& f) { return std::count_if (f.waves.begin(), f.waves.end(), [] (const Wave& w) { return ! w.own && es3::es2DigiwaveNumber (w.name.toStdString()) >= 0; }); };
    std::stable_sort (all.begin(), all.end(), [&] (const Folder* a, const Folder* b) { return known (*a) > known (*b); });
    std::array<Wave*, (size_t) es3::kNumDigiwaves> chosen {};
    std::vector<std::string> names;
    for (auto* f : all)
        for (auto& w : f->waves)
            if (const int n = es3::es2DigiwaveNumber (w.name.toStdString()); n >= 0 && ! w.own && chosen[(size_t) n] == nullptr)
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
    auto keep = [this] (auto&& self, const Folder& f) -> void          // o que o usuario pos junto das nativas
    {
        for (const auto& w : f.waves) if (! w.ref.bank.empty()) banks[w.ref.bank].push_back (w);
        for (const auto& x : f.folders) self (self, x);
    };
    keep (keep, nativeFolder);
    auto prune = [] (auto&& self, Folder& f) -> void          // pastas que ficaram sem Digiwaves
    {
        for (auto& s : f.folders) self (self, s);
        std::erase_if (f.folders, [] (const Folder& s) { return s.waves.empty() && s.folders.empty(); });
    };
    prune (prune, root);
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

    static const std::vector<Wave> none;
    const auto bank = banks.find (ref.bank);
    const auto& waves = bank != banks.end() ? bank->second : none;
    const auto at = std::find_if (waves.begin(), waves.end(), [&] (const Wave& w) { return w.ref.wave == ref.wave; });
    if (at == waves.end())
    {
        for (const auto& w : hidden) if (w.ref == ref) return { load (utf8 (ref.bank) + "|" + utf8 (ref.wave), { w }, false), 0 };
        return {};
    }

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

DigiwaveLibrary::Basic DigiwaveLibrary::basicWaves (es3::Synth origin)
{
    const juce::ScopedLock l (lock);
    auto any = [this] (es3::Synth s) { return std::any_of (basic[(size_t) s].begin(), basic[(size_t) s].end(), [] (const Wave& w) { return w.name.isNotEmpty(); }); };
    const auto choice = settings->get().waves;
    auto synth = choice == Settings::Waves::Automatic ? origin : Settings::synthOf (choice);
    if (choice == Settings::Waves::Automatic && (synth == es3::Synth::Es3 || ! any (synth))) synth = es3::Synth::Es2;
    if (synth == es3::Synth::Es3 || ! any (synth)) return nullptr;

    const auto& shapes = basic[(size_t) synth];
    auto& [last, tables] = basicTables[(size_t) synth];
    juce::uint64 now = 0;
    for (const auto& w : shapes)
        now = now * 31 + (w.name.isEmpty() ? 7 : (juce::uint64) (w.file.getFullPathName().hashCode64() ^ w.file.getLastModificationTime().toMilliseconds() ^ (w.file.getSize() << 40)));
    if (now == last) return tables;
    last = now;

    es3::BasicWaves::Sources sources;
    bool some = false;
    for (size_t i = 0; i < shapes.size(); ++i)
    {
        juce::MemoryBlock data;
        std::string error;
        if (shapes[i].name.isEmpty() || ! shapes[i].file.loadFileAsData (data) || ! readSource (data.getData(), data.getSize(), shapes[i].name.toStdString(), sources[i], error)) sources[i] = {};
        else some = true;
    }
    tables = some ? std::make_shared<const es3::BasicWaves> (sources) : nullptr;
    return tables;
}

// ==================================================================== importacao
void DigiwaveLibrary::store (const juce::String& folder, const juce::String& name, const juce::MemoryBlock& data, ImportResult& result)
{
    es3::DigiwaveSource ignored;
    std::string error;
    if (! readSource (data.getData(), data.getSize(), name.toStdString(), ignored, error)) { result.failures.add (name + ": " + utf8 (error)); return; }
    const auto written = writeWithoutReplacing (userfolder::digiwaves().getChildFile (folder).getChildFile (name), data.getData(), data.getSize());
    if (written.outcome == SafeWrite::Outcome::Failed) { result.failures.add (name + ": " + say ("não foi possível gravar", "could not be written")); return; }
    const bool fresh = written.outcome == SafeWrite::Outcome::Written;
    result.folders.addIfNotAlreadyThere (folder.upToFirstOccurrenceOf ("/", false, false));
    if (es3::basicWaveNumber (name.toStdString()) >= 0) result.doubtful.push_back ({ written.file, fresh });
    else ++(fresh ? result.waves : result.existing);
}

// Com a pasta lida, ja se sabe o que cada arquivo "sine", "saw"... e: onda basica, Digiwave ou as duas coisas.
void DigiwaveLibrary::settle (ImportResult& result)
{
    const juce::ScopedLock l (lock);
    auto shown = [] (auto&& self, const Folder& f, const juce::File& file) -> bool
    {
        for (const auto& w : f.waves) if (w.file == file) return true;
        for (const auto& s : f.folders) if (self (self, s, file)) return true;
        return false;
    };
    for (const auto& [file, fresh] : result.doubtful)
    {
        if (recognised.contains (file)) ++result.basic;
        if (shown (shown, root, file)) ++(fresh ? result.waves : result.existing);
    }
    result.doubtful.clear();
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
    settle (result);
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
    settle (result);
}
