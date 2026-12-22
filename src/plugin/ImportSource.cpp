#include "ImportSource.h"

#include "UserFolder.h"

namespace
{
constexpr int kMaxItems = 20000;            // alguem pode arrastar o disco inteiro por engano

// "a/../b", "C:\x" e nomes que o Windows nao aceita: devolve as partes ja limpas, ou nada se o caminho for suspeito.
bool safeParts (const juce::String& path, juce::StringArray& parts)
{
    parts.clear();
    for (const auto& raw : juce::StringArray::fromTokens (path.replaceCharacter ('\\', '/'), "/", ""))
    {
        if (raw.isEmpty() || raw == ".") continue;
        if (raw == ".." || userfolder::isHiddenName (raw)) return false;
        const auto clean = userfolder::legalName (raw);
        if (clean.isEmpty()) return false;
        parts.add (clean);
    }
    return ! parts.isEmpty();
}
}

ImportSource::ImportSource (const juce::File& source)
{
    name = source.isDirectory() ? source.getFileName() : source.getFileNameWithoutExtension();
    std::vector<std::pair<juce::StringArray, Item>> found;
    juce::StringArray parts;

    if (source.isDirectory())
    {
        int seen = 0;
        for (const auto& e : juce::RangedDirectoryIterator (source, true, "*", juce::File::findFiles, juce::File::FollowSymlinks::noCycles))
        {
            if (++seen > kMaxItems) break;
            if (! safeParts (userfolder::relativePath (e.getFile(), source), parts)) continue;
            Item i;
            i.file = e.getFile();
            found.emplace_back (parts, i);
        }
    }
    else
    {
        zip = std::make_unique<juce::ZipFile> (source);
        for (int k = 0; k < juce::jmin (kMaxItems, zip->getNumEntries()); ++k)
        {
            const auto* e = zip->getEntry (k);
            if (e == nullptr || e->isSymbolicLink || e->filename.endsWithChar ('/') || ! safeParts (e->filename, parts)) continue;
            Item i;
            i.zipIndex = k;
            found.emplace_back (parts, i);
        }
        // um ZIP feito a partir de uma pasta guarda essa pasta dentro dele: ela da o nome, em vez de virar mais um nivel
        const bool wrapped = ! found.empty() && std::all_of (found.begin(), found.end(), [&] (const auto& f) { return f.first.size() > 1 && f.first[0] == found[0].first[0]; });
        if (wrapped)
        {
            name = found[0].first[0];
            for (auto& f : found) f.first.remove (0);
        }
    }

    for (auto& [path, item] : found)
    {
        item.name = path[path.size() - 1];
        item.folder = path.joinIntoString ("/", 0, path.size() - 1);
        list.push_back (std::move (item));
    }
    std::sort (list.begin(), list.end(), [] (const Item& a, const Item& b)
    {
        const int byFolder = a.folder.compareNatural (b.folder);
        return byFolder != 0 ? byFolder < 0 : a.name.compareNatural (b.name) < 0;
    });
    name = userfolder::legalName (name);
    if (name.isEmpty()) name = "Importados";
}

bool ImportSource::read (const Item& item, juce::MemoryBlock& data, juce::int64 limit) const
{
    data.reset();
    if (item.zipIndex < 0) return item.file.getSize() <= limit && item.file.loadFileAsData (data);
    const auto* e = zip->getEntry (item.zipIndex);
    if (e == nullptr || e->uncompressedSize > limit) return false;
    const std::unique_ptr<juce::InputStream> in (zip->createStreamForEntry (item.zipIndex));
    if (in == nullptr) return false;
    in->readIntoMemoryBlock (data, (juce::pointer_sized_int) (limit + 1));             // o tamanho anunciado pelo ZIP pode ser falso
    return (juce::int64) data.getSize() <= limit;
}

SafeWrite writeWithoutReplacing (const juce::File& wanted, const void* data, size_t size)
{
    auto target = wanted;
    for (int n = 2; target.exists(); ++n)
    {
        if (target.existsAsFile() && userfolder::sameContent (target, data, size)) return { SafeWrite::Outcome::AlreadyThere, target };
        target = wanted.getSiblingFile (wanted.getFileNameWithoutExtension() + " (" + juce::String (n) + ")" + wanted.getFileExtension());
    }
    const bool ok = target.getParentDirectory().createDirectory().wasOk() && target.replaceWithData (data, size);
    return { ok ? SafeWrite::Outcome::Written : SafeWrite::Outcome::Failed, target };
}
