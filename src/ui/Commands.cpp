#include "Commands.h"

#include "Dialog.h"
#include "dsp/Digiwaves.h"
#include "plugin/UpdateNotice.h"
#include "plugin/UserFolder.h"

namespace ui
{

namespace P = es3::P;

namespace
{
enum Item : int
{
    Save = 1, SaveAs, SavePst, SaveDefault, RemoveDefault, Open, ImportFolder, ImportFiles, RestoreFactory, ShowFolder, CopySound, PasteSound, ResetSound,
    NewSoundbank, ImportSoundbank, NextPreset, PreviousPreset, About, Help, Report,
    ExportFirst = 100, SaveIntoFirst = 300, SizeFirst = 500, PresetFirst = 1000
};

String counted (int n, const char* onePt, const char* manyPt, const char* oneEn, const char* manyEn)
{
    return String (n) + " " + (n == 1 ? say (onePt, oneEn) : say (manyPt, manyEn));
}

String quoted (const juce::StringArray& names)
{
    juce::StringArray q;
    for (const auto& n : names) q.add ("\"" + n + "\"");
    if (q.size() > 4) { const int rest = q.size() - 3; q.removeRange (3, rest); q.add (say ("e mais ", "and ") + String (rest) + say ("", " more")); }
    return q.joinIntoString (", ");
}

String firstOf (const juce::StringArray& lines, int most)
{
    String s;
    for (int i = 0; i < juce::jmin (most, lines.size()); ++i) s << "\n- " << lines[i];
    if (lines.size() > most) s << "\n- " << say ("… e mais ", "… and ") << (lines.size() - most) << say (".", " more.");
    return s;
}

// Uma aba do menu com suas sub-abas. Devolve se o preset atual esta dentro dela.
bool fill (juce::PopupMenu& menu, const PresetManager::Folder& folder, const std::vector<PresetManager::Entry>& list, int current)
{
    bool here = false;
    for (const auto& f : folder.folders)
    {
        juce::PopupMenu sub;
        const bool inside = fill (sub, f, list, current);
        if (sub.getNumItems() == 0) sub.addItem (-1, say ("(vazio)", "(empty)"), false);
        menu.addSubMenu (f.title, sub, true, nullptr, inside);
        here = here || inside;
    }
    for (int i : folder.presets)
    {
        menu.addItem (PresetFirst + i, list[(size_t) i].name, true, i == current);
        here = here || i == current;
    }
    return here;
}
}

// ==================================================================== menu de presets
juce::PopupMenu Commands::sizes() const
{
    juce::PopupMenu m;
    for (int s : kSizes) m.addItem (SizeFirst + s, String (s) + " %", true, currentSize() == s);
    return m;
}

void Commands::sizeMenu (const Options& where)
{
    auto m = sizes();
    services.showMenu (m, where, [this] (int choice) { if (choice > SizeFirst) services.requestScale ((float) (choice - SizeFirst) / 100.0f); });
}

// O mesmo submenu aparece em "Soundbanks" e em "Importar".
juce::PopupMenu Commands::soundbankMenu (const juce::StringArray& banks) const
{
    juce::PopupMenu m, into, out;
    for (int i = 0; i < juce::jmin (190, banks.size()); ++i) { into.addItem (SaveIntoFirst + i, banks[i]); out.addItem (ExportFirst + i, banks[i]); }
    m.addItem (ImportSoundbank, say ("Importar soundbank…", "Import soundbank…"));
    m.addItem (NewSoundbank, say ("Criar soundbank…", "Create soundbank…"));
    m.addSubMenu (say ("Guardar o som atual em", "Store the current sound in"), into, ! banks.isEmpty());
    m.addSubMenu (say ("Exportar", "Export"), out, ! banks.isEmpty());
    return m;
}

void Commands::presetMenu (const Options& where)
{
    auto& manager = processor.presets();
    manager.rescan();
    const auto& list = manager.entries();
    const int current = manager.currentIndex();
    const auto banks = manager.soundbanks();

    juce::PopupMenu m, as, import;
    m.addItem (NextPreset, say ("Próximo", "Next"), ! list.empty());
    m.addItem (PreviousPreset, say ("Anterior", "Previous"), ! list.empty());
    m.addSeparator();
    m.addItem (CopySound, say ("Copiar", "Copy"));
    m.addItem (PasteSound, say ("Colar", "Paste"), canPaste());
    m.addSeparator();
    m.addItem (Open, say ("Carregar…", "Load…"));
    m.addItem (Save, say ("Salvar", "Save"));
    as.addItem (SaveAs, utf8 (".es3…"));
    as.addItem (SavePst, utf8 (".pst (Logic)…"));
    as.addItem (SaveDefault, say ("Preset padrão", "Default preset"));
    if (manager.defaultFile().existsAsFile())
    {
        as.addSeparator();
        as.addItem (RemoveDefault, say ("Remover o preset padrão", "Remove the default preset"));
    }
    m.addSubMenu (say ("Salvar como", "Save as"), as);
    m.addSubMenu ("Soundbanks", soundbankMenu (banks));
    import.addItem (ImportFolder, say ("Pasta de presets…", "Preset folder…"));
    import.addItem (ImportFiles, say ("Arquivos ou ZIP…", "Files or ZIP…"));
    import.addSubMenu ("Soundbank", soundbankMenu (banks));
    import.addSeparator();
    import.addItem (RestoreFactory, say ("Restaurar os presets de fábrica", "Restore the factory presets"));
    m.addSubMenu (say ("Importar", "Import"), import);
    m.addItem (ShowFolder, say ("Mostrar a pasta do usuário", "Show the user folder"));
    m.addItem (ResetSound, "Init");
    m.addSubMenu (say ("Tamanho da janela", "Window size"), sizes());

    m.addSeparator();
    fill (m, manager.user(), list, current);
    for (int set = 0; set < PresetManager::kFactorySets; ++set)
    {
        juce::PopupMenu factory;
        const bool inside = fill (factory, manager.factory (set), list, current);
        if (factory.getNumItems() > 0) m.addSubMenu (manager.factory (set).title, factory, true, nullptr, inside);
    }
    m.addItem (About, say ("Sobre", "About"));
    m.addItem (Help, say ("Ajuda", "Help"));
    m.addItem (Report, say ("Relatar um problema…", "Report a problem…"));

    services.showMenu (m, where, [this, banks] (int choice)
    {
        if (choice <= 0) return;
        if (choice >= PresetFirst) failed (processor.presets().load (choice - PresetFirst));
        else if (choice > SizeFirst) services.requestScale ((float) (choice - SizeFirst) / 100.0f);
        else if (choice >= SaveIntoFirst) saveInto (banks[choice - SaveIntoFirst]);
        else if (choice >= ExportFirst) exportSoundbank (banks[choice - ExportFirst]);
        else switch (choice)
        {
            case Save:            save(); break;
            case SaveAs:          saveAs(); break;
            case SavePst:         savePst(); break;
            case SaveDefault:     saveAsDefault(); break;
            case RemoveDefault:   removeDefault(); break;
            case RestoreFactory:  restoreFactory(); break;
            case NextPreset:      processor.presets().step (1); break;
            case PreviousPreset:  processor.presets().step (-1); break;
            case About:           about(); break;
            case Help:            services.showHelp(); break;
            case Report:          services.showReport(); break;
            case Open:            open(); break;
            case ImportFolder:    bringIn (What::Presets, true); break;
            case ImportFiles:     bringIn (What::Presets, false); break;
            case ImportSoundbank: bringIn (What::Soundbank, false); break;
            case ShowFolder:      userfolder::presets().createDirectory(); showFolder (userfolder::root()); break;
            case CopySound:       copySound(); break;
            case PasteSound:      pasteSound(); break;
            case ResetSound:      resetSound(); break;
            case NewSoundbank:    createSoundbank(); break;
            default: break;
        }
    });
}

// ==================================================================== menu de Digiwaves
void Commands::digiwaveMenu (int oscillator, const Options& where)
{
    auto& library = processor.digiwaveLibrary();
    library.rescan();
    const auto now = processor.digiwave (oscillator);
    const bool missing = processor.digiwaveMissing (oscillator);
    std::vector<es3::DigiwaveRef> refs;
    juce::PopupMenu m, native, imported;
    constexpr int kPerColumn = 25;

    auto addWave = [&] (juce::PopupMenu& menu, int row, const String& name, const es3::DigiwaveRef& ref)
    {
        if (row > 0 && row % kPerColumn == 0) menu.addColumnBreak();
        menu.addItem (PresetFirst + (int) refs.size(), name, true, ref == now);
        refs.push_back (ref);
        return ref == now;
    };
    bool inNative = false;
    const auto& names = es3::digiwaveNames();
    auto files = library.native();                                    // sem titulo: ainda nao sao arquivos, e valem as de dentro do programa
    if (files.title.isEmpty())
        for (int i = 0; i < es3::kNumDigiwaves; ++i)
            if (addWave (native, i, String (i + 1) + "  " + utf8 (names[(size_t) i]), { {}, names[(size_t) i] })) inNative = true;

    auto addFolder = [&] (auto&& self, juce::PopupMenu& menu, const DigiwaveLibrary::Folder& folder) -> bool
    {
        bool here = false;
        for (const auto& f : folder.folders)
        {
            juce::PopupMenu sub;
            const bool inside = self (self, sub, f);
            menu.addSubMenu (f.title, sub, true, nullptr, inside);
            here = here || inside;
        }
        int row = (int) folder.folders.size();
        for (const auto& w : folder.waves) here = addWave (menu, row++, w.name, w.ref) || here;
        return here;
    };
    const bool inImported = addFolder (addFolder, imported, library.tree());
    if (files.title.isNotEmpty())
    {
        // as nativas na ordem e com o numero de sempre; o que o usuario pos na pasta vem depois
        auto number = [&names] (const DigiwaveLibrary::Wave& w)
        {
            const auto at = std::find (names.begin(), names.end(), w.ref.wave);
            return w.ref.bank.empty() && at != names.end() ? (int) (at - names.begin()) : es3::kNumDigiwaves;
        };
        std::stable_sort (files.waves.begin(), files.waves.end(), [&] (const auto& a, const auto& b) { return number (a) < number (b); });
        for (auto& w : files.waves) if (const int n = number (w); n < es3::kNumDigiwaves) w.name = String (n + 1) + "  " + w.name;
        inNative = addFolder (addFolder, native, files);
    }

    if (missing)
    {
        m.addItem (-1, say ("\"", "\"") + utf8 (now.wave) + say ("\" não está importada: toca uma onda nativa no lugar", "\" is not imported: a native wave plays instead"), false);
        m.addSeparator();
    }
    m.addSubMenu (say ("Nativas do ES3", "ES3 native"), native, native.getNumItems() > 0, nullptr, inNative && ! missing);
    m.addSubMenu (say ("Importadas", "Imported"), imported, imported.getNumItems() > 0, nullptr, inImported);
    m.addSeparator();
    m.addItem (ImportFolder, say ("Importar uma pasta de Digiwaves…", "Import a Digiwave folder…"));
    m.addItem (ImportFiles, say ("Importar arquivos ou ZIP…", "Import files or ZIP…"));
    m.addItem (ShowFolder, say ("Mostrar a pasta das Digiwaves", "Show the Digiwave folder"));
    m.addItem (RestoreFactory, say ("Restaurar as Digiwaves nativas", "Restore the native Digiwaves"));

    services.showMenu (m, where, [this, oscillator, refs] (int choice)
    {
        if (choice >= PresetFirst && choice - PresetFirst < (int) refs.size())
        {
            const ES3Processor::ChangeGroup together (processor, "Digiwave");
            auto& wave = processor.param (P::osc (oscillator, P::OWave));                 // escolher uma onda tambem a coloca em uso
            if (wave.get() != 0.0f) { wave.beginChangeGesture(); wave.setFromUi (0.0f); wave.endChangeGesture(); }
            processor.setDigiwave (oscillator, refs[(size_t) (choice - PresetFirst)]);
        }
        if (choice == ImportFolder) bringIn (What::Digiwaves, true);
        if (choice == ImportFiles) bringIn (What::Digiwaves, false);
        if (choice == ShowFolder) showFolder (userfolder::digiwaves());
        if (choice == RestoreFactory) restoreDigiwaves();
    });
}

// ==================================================================== janelas do sistema
void Commands::choose (const String& title, const juce::File& start, const String& pattern, int flags, std::function<void (const Files&)> done)
{
    if (onChoose)
    {
        if (const auto files = onChoose (title, start); ! files.isEmpty()) done (files);
        return;
    }
    chooser = std::make_unique<juce::FileChooser> (title, start, pattern);
    chooser->launchAsync (flags, [this, done = std::move (done)] (const juce::FileChooser& c)
    {
        const auto files = c.getResults();
        if (files.isEmpty()) return;
        lastFolder = files.getFirst().isDirectory() ? files.getFirst() : files.getFirst().getParentDirectory();
        done (files);
    });
}

void Commands::showFolder (const juce::File& folder)
{
    folder.createDirectory();
    if (onShowFolder) onShowFolder (folder); else folder.startAsProcess();
}

// ==================================================================== presets
void Commands::open()
{
    using F = juce::FileBrowserComponent;
    userfolder::presets().createDirectory();
    choose (say ("Abrir preset", "Open preset"), userfolder::presets(), "*.es3;*.pst", F::openMode | F::canSelectFiles, [this] (const Files& f) { receive (f, true); });
}

void Commands::save()
{
    if (const auto f = processor.presets().currentFile(); f != juce::File()) failed (processor.presets().save (f));
    else saveAs();
}

void Commands::saveAs()
{
    using F = juce::FileBrowserComponent;
    auto& manager = processor.presets();
    const auto current = manager.currentFile();
    const auto folder = current.isAChildOf (userfolder::presets()) ? current.getParentDirectory() : userfolder::presets();
    folder.createDirectory();
    choose (say ("Salvar preset", "Save preset"), folder.getChildFile (userfolder::legalName (manager.currentName()) + ".es3"), "*.es3",
            F::saveMode | F::canSelectFiles | F::warnAboutOverwriting, [this] (const Files& f) { failed (processor.presets().save (f.getFirst().withFileExtension ("es3"))); });
}

void Commands::savePst()
{
    using F = juce::FileBrowserComponent;
    const auto folder = lastFolder.isDirectory() ? lastFolder : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    choose (say ("Salvar para o ES2 (.pst)", "Save for the ES2 (.pst)"), folder.getChildFile (userfolder::legalName (processor.presets().currentName()) + ".pst"), "*.pst",
            F::saveMode | F::canSelectFiles | F::warnAboutOverwriting, [this] (const Files& f)
    {
        juce::StringArray notes;
        const auto file = f.getFirst().withFileExtension ("pst");
        if (const auto r = processor.presets().savePst (file, notes); r.failed()) { failed (r); return; }
        auto text = say ("Arquivo gravado:\n", "File written:\n") + file.getFullPathName() + "\n\n"
                  + say ("O ES3 lê este arquivo de volta sem diferenças, mas ele ainda não foi conferido dentro do Logic. Guarde também uma cópia em .es3.",
                         "ES3 reads this file back without differences, but it has not been checked inside Logic yet. Keep an .es3 copy as well.");
        if (! notes.isEmpty()) text << "\n\n" << say ("O que muda no ES2:", "What changes in the ES2:") << firstOf (notes, 5);
        services.message (say ("Preset salvo em .pst", "Preset saved as .pst"), text);
    });
}

void Commands::copySound()  { juce::SystemClipboard::copyTextToClipboard (processor.presets().copySound()); }
bool Commands::canPaste()   { return PresetManager::holdsSound (juce::SystemClipboard::getTextFromClipboard()); }
void Commands::pasteSound() { failed (processor.presets().pasteSound (juce::SystemClipboard::getTextFromClipboard())); }
void Commands::resetSound() { processor.presets().reset(); }

void Commands::saveAsDefault()
{
    const auto r = processor.presets().saveAsDefault();
    if (r.failed()) { failed (r); return; }
    services.dialog().ask (say ("Preset padrão", "Default preset"),
                           "\"" + processor.presets().currentName() + "\" " + say ("agora é o som com que cada ES3 novo começa. Os projetos já salvos não mudam.\n\nPara voltar ao som inicial de fábrica, use Salvar como > Remover o preset padrão.",
                                                                                 "is now the sound every new ES3 starts with. Projects you have already saved do not change.\n\nTo go back to the factory initial sound, use Save as > Remove the default preset."),
                           { { "OK", {} } });
}

void Commands::removeDefault()
{
    processor.presets().defaultFile().deleteFile();
    services.message (say ("Preset padrão removido", "Default preset removed"), say ("Os próximos ES3 começam de novo no som inicial de fábrica.", "New ES3 instances start with the factory initial sound again."));
}

void Commands::restoreFactory()
{
    int written = 0;
    const auto r = processor.presets().installFactory (true, &written);
    if (r.failed()) { failed (r); return; }
    services.message (say ("Presets de fábrica", "Factory presets"), written == 0
        ? say ("Todos os presets de fábrica já estão na pasta, como foram criados.", "All the factory presets are already in the folder, as they were created.")
        : counted (written, "preset de fábrica voltou para a pasta.", "presets de fábrica voltaram para a pasta.", "factory preset is back in the folder.", "factory presets are back in the folder.")
            + say (" Os que você moveu ou renomeou continuam onde estão.", " The ones you moved or renamed are still where you left them."));
}

void Commands::restoreDigiwaves()
{
    int written = 0;
    const auto r = processor.digiwaveLibrary().installNative (true, &written);
    if (r.failed()) { failed (r); return; }
    services.message (say ("Digiwaves nativas", "Native Digiwaves"), written == 0
        ? say ("Todas as ondas nativas já estão na pasta, como foram criadas.", "All the native waves are already in the folder, as they were created.")
        : counted (written, "onda voltou a ser a original.", "ondas voltaram a ser as originais.", "wave is the original one again.", "waves are the original ones again."));
}

// ==================================================================== soundbanks
void Commands::createSoundbank()
{
    services.dialog().type (say ("Criar soundbank", "Create soundbank"),
                            say ("Um soundbank é uma pasta de presets com o nome que você escolher. Ele aparece como uma aba no menu e pode ser exportado em um único arquivo.",
                                 "A soundbank is a preset folder with a name of your choice. It shows up as a tab in the menu and can be exported as a single file."),
                            say ("Meu soundbank", "My soundbank"), say ("Criar", "Create"), [this] (const String& name) -> String
    {
        if (const auto r = processor.presets().createSoundbank (name, false); r.failed()) return r.getErrorMessage().replaceCharacter ('\n', ' ');
        const auto folder = userfolder::legalName (name);
        services.dialog().ask (say ("Soundbank criado", "Soundbank created"),
                               "\"" + folder + "\" " + say ("está pronto e vazio. Quer guardar nele o som que está tocando agora?", "is ready and empty. Store the sound you are playing now in it?"),
                               { { say ("Guardar o som", "Store sound"), [this, folder] { saveInto (folder); } }, { say ("Agora não", "Not now"), {} } });
        return {};
    });
}

void Commands::saveInto (const String& soundbank)
{
    services.dialog().type (say ("Guardar em \"", "Store in \"") + soundbank + "\"", say ("Nome do preset:", "Preset name:"), userfolder::legalName (processor.presets().currentName()),
                            say ("Salvar", "Save"), [this, soundbank] (const String& typed) -> String
    {
        const auto name = userfolder::legalName (typed);
        if (name.isEmpty()) return say ("Digite um nome.", "Type a name.");
        const auto file = userfolder::presets().getChildFile (soundbank).getChildFile (name + ".es3");
        if (file.exists()) return say ("Já existe um preset com este nome neste soundbank.", "This soundbank already has a preset with this name.");
        const auto r = processor.presets().save (file);
        return r.failed() ? r.getErrorMessage().replaceCharacter ('\n', ' ') : String();
    });
}

void Commands::exportSoundbank (const String& name)
{
    using F = juce::FileBrowserComponent;
    const auto folder = lastFolder.isDirectory() ? lastFolder : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    choose (say ("Exportar soundbank", "Export soundbank"), folder.getChildFile (name + ".es3bank"), "*.es3bank", F::saveMode | F::canSelectFiles | F::warnAboutOverwriting, [this, name] (const Files& f)
    {
        int count = 0;
        const auto file = f.getFirst().withFileExtension ("es3bank");
        if (const auto r = processor.presets().exportSoundbank (name, file, count); r.failed()) { failed (r); return; }
        services.message (say ("Soundbank exportado", "Soundbank exported"),
                          "\"" + name + "\": " + counted (count, "preset.", "presets.", "preset.", "presets.") + "\n\n" + file.getFullPathName() + "\n\n"
                          + say ("Para usar em outro computador, arraste o arquivo para a janela do ES3.", "To use it on another computer, drag the file onto the ES3 window."));
    });
}

// ==================================================================== importacao
void Commands::bringIn (What what, bool folder)
{
    using F = juce::FileBrowserComponent;
    const auto start = lastFolder.isDirectory() ? lastFolder : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    const auto title = what == What::Digiwaves ? (folder ? say ("Escolha a pasta com as Digiwaves", "Choose the folder with the Digiwaves") : say ("Escolha as Digiwaves (.wav, .aif) ou um ZIP", "Choose the Digiwaves (.wav, .aif) or a ZIP"))
                     : what == What::Soundbank ? say ("Escolha o soundbank (.es3bank ou ZIP)", "Choose the soundbank (.es3bank or ZIP)")
                     : (folder ? say ("Escolha a pasta com os presets (.pst ou .es3)", "Choose the folder with the presets (.pst or .es3)") : say ("Escolha os presets (.pst, .es3) ou um ZIP", "Choose the presets (.pst, .es3) or a ZIP"));
    const char* pattern = what == What::Digiwaves ? "*.wav;*.aif;*.aiff;*.aifc;*.zip" : what == What::Soundbank ? "*.es3bank;*.zip" : "*.pst;*.es3;*.es3bank;*.zip";
    choose (title, start, folder ? String() : String (pattern), F::openMode | (folder ? F::canSelectDirectories : F::canSelectFiles | F::canSelectMultipleItems), [this] (const Files& f) { receive (f, false); });
}

bool Commands::accepts (const juce::StringArray& paths)
{
    for (const auto& path : paths)
        if (const juce::File f (path); ImportSource::accepts (f) || f.hasFileExtension ("es3;pst;es3bank") || f.hasFileExtension (DigiwaveLibrary::kExtensions)) return true;
    return false;
}

void Commands::openPst (const juce::File& f)
{
    juce::StringArray notes;
    if (const auto r = processor.presets().loadPst (f, notes); r.failed()) { services.message (say ("Não foi possível converter", "Could not convert"), r.getErrorMessage()); return; }
    if (! notes.isEmpty())
        services.message (say ("Preset convertido", "Preset converted"), say ("O som está carregado. O que pode soar diferente do original:\n", "The sound is loaded. What may sound different from the original:\n") + firstOf (notes, 5));
}

void Commands::receive (const Files& files, bool openSinglePreset)
{
    auto& presets = processor.presets();
    auto& library = processor.digiwaveLibrary();
    if (openSinglePreset && files.size() == 1)
    {
        const auto& f = files.getReference (0);
        if (f.hasFileExtension ("es3")) { failed (presets.loadFile (f)); return; }
        if (f.hasFileExtension ("pst")) { openPst (f); return; }
    }

    PresetManager::ImportSummary sum;
    DigiwaveLibrary::ImportResult waves;
    const bool hadEs2 = library.hasEs2();
    juce::MouseCursor::showWaitCursor();
    Files loosePresets, looseWaves;
    for (const auto& f : files)
    {
        if (ImportSource::accepts (f))
        {
            const ImportSource source (f);
            presets.importFrom (source, sum);
            library.importFrom (source, waves);
        }
        else if (f.hasFileExtension ("es3;pst;es3bank")) loosePresets.add (f);
        else if (f.hasFileExtension (DigiwaveLibrary::kExtensions)) looseWaves.add (f);
        else sum.failures.add (f.getFileName() + ": " + say ("tipo de arquivo não reconhecido", "unknown file type"));
    }
    presets.importFiles (loosePresets, sum);
    library.importFiles (looseWaves, waves);
    presets.finish (sum);
    const auto unlocked = services.settings->unlock (sum.synths);
    if (waves.waves + waves.basic > 0) processor.updateDigiwaves();
    if (sum.total() == 1 && sum.last.existsAsFile()) presets.loadFile (sum.last);                    // importou um so: ja fica aberto
    juce::MouseCursor::hideWaitCursor();
    summary (sum, waves, library.hasEs2() && ! hadEs2, unlocked);
}

void Commands::summary (const PresetManager::ImportSummary& sum, const DigiwaveLibrary::ImportResult& waves, bool es2WavesAreNew, const std::vector<es3::Synth>& unlocked)
{
    juce::StringArray parts;
    if (sum.converted + sum.copied > 0)
        parts.add (counted (sum.converted + sum.copied, "preset importado", "presets importados", "preset imported", "presets imported") + say (", no menu de presets, em ", ", in the preset menu, under ") + quoted (sum.folders) + ".");
    if (sum.existing > 0)
        parts.add (counted (sum.existing, "preset já estava importado.", "presets já estavam importados.", "preset was already imported.", "presets were already imported."));
    if (sum.approximate > 0)
        parts.add (counted (sum.approximate, "tem alguma parte aproximada. O relatório diz qual.", "têm alguma parte aproximada. O relatório diz quais.", "has an approximated part. The report tells which.", "have approximated parts. The report tells which."));
    if (! unlocked.empty())
    {
        juce::StringArray names;
        for (auto s : unlocked) names.add (es3::synthInfo (s).name);
        parts.add (counted (names.size(), "UI liberada: ", "UIs liberadas: ", "UI unlocked: ", "UIs unlocked: ") + names.joinIntoString (", ") + ". "
                   + say ("Escolha em Avançado > Aparência e crie os seus próprios presets.", "Choose in Advanced > Appearance and create your own presets."));
    }
    if (waves.waves > 0)
        parts.add (counted (waves.waves, "Digiwave importada", "Digiwaves importadas", "Digiwave imported", "Digiwaves imported") + say (", em ", ", under ") + quoted (waves.folders) + ".");
    if (waves.existing > 0)
        parts.add (counted (waves.existing, "Digiwave já estava importada.", "Digiwaves já estavam importadas.", "Digiwave was already imported.", "Digiwaves were already imported."));
    if (waves.basic > 0)
        parts.add (say ("Ondas básicas reconhecidas: ", "Basic waves recognised: ") + processor.digiwaveLibrary().basicNames().joinIntoString (", ") + ". "
                   + (services.settings->get().waves == Settings::Waves::Es2
                          ? say ("O ES3 passa a usá-las no lugar das próprias, em todos os presets. Elas não aparecem na lista de Digiwaves. Para voltar às do ES3: Avançado > Ondas dos osciladores.",
                                 "ES3 now uses them in place of its own, in every preset. They do not appear in the Digiwave list. To go back to the ES3 ones: Advanced > Oscillator waves.")
                          : say ("Para usá-las: Avançado > Ondas dos osciladores > ES2.", "To use them: Advanced > Oscillator waves > ES2.")));
    if (es2WavesAreNew)
        parts.add (say ("As Digiwaves do ES2 foram reconhecidas e agora são as ondas padrão neste computador. Os presets .pst, inclusive os que você já tinha convertido, passam a usar a onda certa.",
                        "The ES2 Digiwaves were recognised and are now the default waves on this computer. The .pst presets, including the ones you had already converted, now use the right wave."));

    const bool nothing = parts.isEmpty();
    if (nothing) parts.add (say ("Nenhum preset, soundbank ou Digiwave foi encontrado.", "No preset, soundbank or Digiwave was found."));
    auto failures = sum.failures;
    failures.addArray (waves.failures);
    if (! failures.isEmpty())
        parts.add (counted (failures.size(), "arquivo não pôde ser importado:", "arquivos não puderam ser importados:", "file could not be imported:", "files could not be imported:") + firstOf (failures, 4));
    if (sum.report != juce::File() && (sum.approximate > 0 || ! sum.failures.isEmpty()))
        parts.add (say ("Relatório: ", "Report: ") + sum.report.getFullPathName());
    services.message (nothing ? say ("Nada para importar", "Nothing to import") : say ("Importação concluída", "Import finished"), parts.joinIntoString ("\n\n"));
}

// ==================================================================== informacoes
void Commands::about()
{
    const auto newer = juce::SharedResourcePointer<UpdateNotice>()->newer();
    services.dialog().about ({ { "OK", {} }, { say ("Ajuda", "Help"), [this] { services.showHelp(); } }, { say ("Termos de uso", "Terms of use"), [this] { services.showHelp (true); } },
                               { newer.isEmpty() ? String ("GitHub") : say ("Baixar a ", "Download ") + newer,
                                 [this, newer] { openPage (newer.isEmpty() ? UpdateNotice::kProjectPage : UpdateNotice::kDownloadPage); } } });
}

void Commands::newVersion (const String& version)
{
    services.dialog().ask (say ("Nova versão do ES3", "New ES3 version"),
                           say ("A versão ", "Version ") + version + say (" já pode ser baixada. Você está usando a ", " is ready to download. You are using ") + JucePlugin_VersionString
                               + say (".\n\nSeus presets, suas Digiwaves e seus ajustes são mantidos ao atualizar.", ".\n\nYour presets, Digiwaves and settings are kept when you update."),
                           { { say ("Baixar", "Download"), [this] { openPage (UpdateNotice::kDownloadPage); } }, { say ("Mais tarde", "Later"), {} },
                             { say ("Ignorar esta", "Skip this one"), [version] { juce::SharedResourcePointer<UpdateNotice>()->ignore (version); } } });
}

// O Windows corta os enderecos com mais de 2083 caracteres. Os maiores vao dentro de uma pagina local, que so leva o navegador ate la.
void Commands::openPage (const String& address)
{
    if (onOpenPage) { onOpenPage (address); return; }
    if (address.length() < 2000) { juce::Process::openDocument (address, {}); return; }
    bridge = std::make_unique<juce::TemporaryFile> (".html");
    const auto target = address.replace ("&", "&amp;").replace ("\"", "&quot;");
    bridge->getFile().replaceWithText ("<!doctype html><meta charset=\"utf-8\"><title>ES3</title><meta http-equiv=\"refresh\" content=\"0; url=" + target + "\"><p><a href=\"" + target + "\">GitHub</a></p>\n");
    bridge->getFile().startAsProcess();
}

// ==================================================================== relato de problema
// O GitHub aceita enderecos de ate uns 8000 caracteres. Um relato maior abre a pagina com o comeco dele e o pedido para colar o resto.
String Commands::reportAddress (const String& title, const String& report)
{
    auto encoded = [] (const String& s) { return juce::URL::addEscapeChars (s, true).replace ("%20", "+"); };
    const auto start = String (UpdateNotice::kProjectPage) + "/issues/new?title=" + encoded (title.substring (0, 200)) + "&body=";
    constexpr int kMost = 7600;
    if (const auto whole = start + encoded (report); whole.length() <= kMost) return whole;
    const auto rest = utf8 ("\n\n") + say ("(O relato inteiro foi copiado. Apague este texto e cole com Ctrl+V.)", "(The whole report was copied. Delete this text and paste with Ctrl+V.)");
    int low = 0, high = report.length();
    while (low < high)
    {
        const int middle = (low + high + 1) / 2;
        if ((start + encoded (report.substring (0, middle) + rest)).length() <= kMost) low = middle; else high = middle - 1;
    }
    return start + encoded (report.substring (0, low) + rest);
}

void Commands::sendReport (const String& title, const String& report)
{
    juce::SystemClipboard::copyTextToClipboard (report);                  // quem ainda precisa entrar na conta pode cair em uma pagina vazia
    openPage (reportAddress (title, report));
    services.message (say ("Falta publicar no GitHub", "One step left, on GitHub"),
                      say ("O relato está pronto no seu navegador, na página do ES3 no GitHub. Entre com a sua conta, confira o texto e publique com o botão verde. Lá também dá para arrastar imagens, vídeos e presets.\n\nO texto também foi copiado: se a página abrir vazia, cole com Ctrl+V.",
                           "The report is ready in your browser, on the ES3 page on GitHub. Sign in with your account, check the text and publish it with the green button. You can also drag images, videos and presets there.\n\nThe text was copied too: if the page opens empty, paste it with Ctrl+V."));
}

void Commands::copyReport (const String& title, const String& report)
{
    juce::SystemClipboard::copyTextToClipboard (title + "\n\n" + report);
    services.message (say ("Relato copiado", "Report copied"), say ("Cole onde quiser com Ctrl+V.", "Paste it anywhere with Ctrl+V."));
}

bool Commands::sideChainAvailable() const
{
    const auto* bus = processor.getBus (true, 0);
    return bus != nullptr && bus->isEnabled();
}

void Commands::toggleSideChain()
{
    processor.setSideChainWanted (! sideChainActive());
    if (processor.sideChainWanted() && ! sideChainAvailable()) explainSideChain();
}

void Commands::sideChainMenu (const Options& where)
{
    juce::PopupMenu m;
    m.addItem (1, say ("Nenhum", "None"), true, ! sideChainActive());
    m.addItem (2, say ("Entrada do plugin", "Plugin input"), true, sideChainActive());
    m.addSeparator();
    m.addItem (3, say ("Como ligar o Side Chain…", "How to connect the Side Chain…"));
    services.showMenu (m, where, [this] (int choice)
    {
        if (choice == 1 || choice == 2) processor.setSideChainWanted (choice == 2);
        if (choice == 3 || (choice == 2 && ! sideChainAvailable())) explainSideChain();
    });
}

void Commands::explainSideChain()
{
    services.message ("Side Chain", sideChainAvailable()
        ? say ("A entrada auxiliar está ligada. Escolha a fonte SideCh no Router para modular o som com o volume dela.",
               "The auxiliary input is connected. Choose the SideCh source in the Router to modulate the sound with its level.")
        : services.processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone
        ? say ("O Side Chain só existe no plugin: o programa em que o ES3 está aberto envia o áudio de outra pista para ele. Aqui, no programa independente, não há essa entrada.",
               "The Side Chain only exists in the plugin: the program hosting ES3 sends it the audio of another track. This standalone program does not have that input.")
        : say ("Nenhum áudio está chegando à entrada auxiliar do ES3.\n\nEla é ligada no programa em que o ES3 está aberto, nas conexões de entrada do plugin. Depois, escolha a fonte SideCh no Router.",
               "No audio is reaching the ES3 auxiliary input.\n\nIt is connected in the program hosting ES3, in the plugin's input routing. Then choose the SideCh source in the Router."));
}

} // namespace ui
