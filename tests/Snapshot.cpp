// Gera imagens da interface real, sem abrir janela:
//
//   es3_snapshot <pasta de saida>             fotos de todas as telas
//   es3_snapshot <pasta de saida> <texto>     so as fotos com este texto no nome
//   es3_snapshot --desenhos <pasta resources> refaz o icone e as imagens do instalador
//
// O estado usado nas fotos repete os ajustes visiveis na imagem de referencia, para comparacao lado a lado.
#include <juce_audio_utils/juce_audio_utils.h>

#include "FakeAudio.h"
#include "plugin/UserFolder.h"
#include "standalone/Window.h"

namespace
{
es3::Patch referencePatch()
{
    namespace P = es3::P;
    es3::Patch p;
    p[P::Osc1Coarse] = 22; p[P::Osc1Wave] = 6.0f; p[P::Osc1Digi] = 1;
    p[P::Osc2Coarse] = 19; p[P::Osc2Wave] = 0.0f; p[P::Osc2Digi] = 18;
    p[P::Osc3Coarse] = 0;  p[P::Osc3Wave] = 8.5f; float digi = 0; es3::textToValue (P::Osc3Digi, "glas2", digi); p[P::Osc3Digi] = digi;
    p[P::Analog] = 0.0324f; p[P::KeyMode] = 1; p[P::Voices] = 4; p[P::Unison] = 1;
    p[P::Volume] = -9.2f; p[P::DistAmount] = 0.167f; p[P::ModFxSpeed] = 0.19f;
    p[P::FltBlend] = 1; p[P::Flt1Cut] = 0.48f; p[P::Flt1Res] = 0.09f; p[P::FltDrive] = 0.35f; p[P::Flt2Cut] = 0.78f; p[P::Flt2Res] = 0.77f;
    p[P::Lfo1Rate] = es3::lfoRatePosition (0.5f); p[P::Lfo1Wave] = 4;
    float bars = 0; es3::textToValue (P::Lfo2Rate, "8 bars", bars); p[P::Lfo2Rate] = bars;
    p[P::Env1Dec] = es3::timeFromPosition (0.34f);
    p[P::Env2Dec] = 10000; p[P::Env2Sus] = 1; p[P::Env2Rel] = es3::timeFromPosition (0.97f);
    p[P::Env3Dec] = es3::timeFromPosition (0.66f); p[P::Env3Rel] = es3::timeFromPosition (0.2f); p[P::Env3Vel] = 0.66f;
    p[P::VecMode] = 3; p[P::VecCount] = 12; p[P::VecSelected] = 9; p[P::VecSustain] = 9; p[P::VecLoop] = 8; p[P::VecEnvMode] = 1;
    float curve = 0; es3::textToValue (P::VecCurve, "convx3", curve); p[P::VecCurve] = curve;
    p[P::VecLoopMode] = 1; p[P::VecLoopSmooth] = 276.8f;
    float half = 0; es3::textToValue (P::VecLoopRate, "1/2", half); p[P::VecLoopRate] = half;
    p[P::VecXTarget] = (float) (int) es3::Target::Amp; p[P::VecXInt] = 1;
    p[P::VecYTarget] = (float) (int) es3::Target::Cut12; p[P::VecYInt] = 0.11f;
    const float times[] = { 0, 380, 0.5f, 190, 0, 190, 190, 0, 190, 0, 190, 0.1f };
    for (int i = 0; i < 12; ++i) p[P::point (i, P::PtTime)] = times[i];
    p[P::point (8, P::PtMixX)] = 0.37f; p[P::point (8, P::PtMixY)] = 0.51f; p[P::point (8, P::PtPadX)] = -0.3f; p[P::point (8, P::PtPadY)] = -0.38f;
    return p;
}

bool savePng (const juce::Image& image, const juce::File& f)
{
    f.getParentDirectory().createDirectory();
    f.deleteFile();
    juce::FileOutputStream out (f);
    return out.openedOk() && juce::PNGImageFormat().writeImageToStream (image, out);
}

juce::Image picture (juce::Component& c, juce::Rectangle<int> area, float scale)
{
    return c.createComponentSnapshot (area, true, scale, juce::SoftwareImageType());
}

// Aperta e arrasta sem soltar: e assim que os valores ficam a mostra.
void hold (ui::Panel& p, ui::Point from, ui::Point to)
{
    auto* c = p.getComponentAt (from.roundToInt());
    if (c == nullptr) return;
    const auto origin = p.getLocalPoint (c, ui::Point());
    const auto now = juce::Time::getCurrentTime();
    auto event = [&] (ui::Point at) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at - origin, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, now, from - origin, now, 1, at != from); };
    c->mouseDown (event (from));
    c->mouseDrag (event (to));
}

// ==================================================================== icone e imagens do instalador
juce::Image icon (int size)
{
    juce::Image im (juce::Image::ARGB, size, size, true, juce::SoftwareImageType());
    juce::Graphics g (im);
    const float half = 0.5f * (float) size;
    ui::discLogo (g, { half, half }, half - (size >= 64 ? 0.02f * (float) size : 0.0f));
    return im;
}

// Um arquivo .ico com cada tamanho desenhado em separado: reduzir um desenho grande deixaria os pequenos borrados.
bool saveIco (const juce::File& f)
{
    const int sizes[] = { 16, 20, 24, 32, 40, 48, 64, 128, 256 };
    std::vector<juce::MemoryBlock> images;
    for (int n : sizes)
    {
        juce::MemoryOutputStream png;
        if (! juce::PNGImageFormat().writeImageToStream (icon (n), png)) return false;
        images.push_back (png.getMemoryBlock());
    }
    juce::MemoryOutputStream out;
    out.writeShort (0); out.writeShort (1); out.writeShort ((short) std::size (sizes));
    int offset = 6 + 16 * (int) std::size (sizes);
    for (size_t i = 0; i < images.size(); ++i)
    {
        out.writeByte ((char) (sizes[i] & 255)); out.writeByte ((char) (sizes[i] & 255));               // 256 se escreve como 0
        out.writeByte (0); out.writeByte (0); out.writeShort (1); out.writeShort (32);
        out.writeInt ((int) images[i].getSize()); out.writeInt (offset);
        offset += (int) images[i].getSize();
    }
    for (const auto& i : images) out << i;
    return f.replaceWithData (out.getData(), out.getDataSize());
}

// A lateral do instalador e uma fatia do proprio painel. Os tamanhos sao os que o assistente ocupa na tela com o Windows
// em 100% (medidos em uma captura), 125%, 150%, 175% e 200%.
bool saveInstallerImages (ES3Editor& editor, const juce::File& folder)
{
    bool ok = true;
    const std::pair<int, int> sides[] = { { 202, 386 }, { 252, 482 }, { 303, 579 }, { 353, 675 }, { 404, 772 } };
    for (const auto& [w, h] : sides)
    {
        const float units = 205.0f, scale = (float) w / units;
        const auto slice = picture (editor.getPanel(), { 297, 42, (int) units, (int) std::ceil ((float) h / scale) + 1 }, scale);
        juce::Image im (juce::Image::RGB, w, h, true, juce::SoftwareImageType());
        juce::Graphics g (im);
        g.drawImageAt (slice, 0, 0);
        ok = savePng (im, folder.getChildFile ("lateral-" + juce::String (w).paddedLeft ('0', 3) + ".png")) && ok;
    }
    const std::pair<int, int> small[] = { { 58, 58 }, { 73, 73 }, { 87, 87 }, { 102, 102 }, { 116, 116 } };
    for (const auto& [w, h] : small)
    {
        juce::Image im (juce::Image::RGB, w, h, true, juce::SoftwareImageType());
        juce::Graphics g (im);
        g.fillAll (juce::Colours::white);
        ui::discLogo (g, { 0.5f * (float) w, 0.5f * (float) h }, 0.43f * (float) w);
        ok = savePng (im, folder.getChildFile ("simbolo-" + juce::String (w).paddedLeft ('0', 3) + ".png")) && ok;
    }
    return ok;
}
}

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const bool drawings = argc > 2 && juce::String (argv[1]) == "--desenhos";
    const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile (drawings ? argv[2] : argc > 1 ? argv[1] : ".");
    folder.createDirectory();

    // preferencias e pasta do usuario proprias: nada do computador aparece nas imagens, nem e alterado
    const auto own = juce::File::createTempFile ("es3-fotos");
    Settings::setFile (own.getChildFile ("Preferencias.xml"));
    userfolder::setRoot (own);
    UpdateNotice::source() = [] { return juce::String(); };
    juce::SharedResourcePointer<Settings> settings;
    using V = Settings::Values;
    settings->change ([] (V& v) { v.language = Settings::LanguageChoice::Portuguese; v.welcomed = Settings::installation(); });

    ES3Processor processor;
    auto state = processor.uiState();
    state.scale = 1.0f;
    processor.setUiState (state);
    processor.setPlayConfigDetails (0, 2, 44100.0, 512);
    processor.prepareToPlay (44100.0, 512);

    bool ok = true;
    using Change = std::function<void (ui::Panel&)>;
    const juce::String only = ! drawings && argc > 2 ? argv[2] : "";
    auto shoot = [&] (const char* name, bool router, float scale, const Change& change = {})
    {
        if (! juce::String (name).contains (only)) return;
        std::unique_ptr<juce::AudioProcessorEditor> base (processor.createEditor());
        auto& editor = dynamic_cast<ES3Editor&> (*base);
        editor.getPanel().setRouterPage (router);
        editor.getPanel().refreshNow();
        if (change) { change (editor.getPanel()); }
        ok = savePng (picture (editor, editor.getLocalBounds(), scale), folder.getChildFile (juce::String::fromUTF8 (name) + ".png")) && ok;
    };
    auto advanced = [] (ui::Panel& p) { p.setAdvancedVisible (true); };
    auto set = [&] (int p, float v) { processor.param (p).setFromUi (v); };
    namespace P = es3::P;

    if (drawings)
    {
        processor.setPatch (referencePatch());
        const std::unique_ptr<juce::AudioProcessorEditor> base (processor.createEditor());
        auto& editor = dynamic_cast<ES3Editor&> (*base);
        editor.getPanel().setRouterPage (false);
        editor.getPanel().refreshNow();
        ok = saveInstallerImages (editor, folder.getChildFile ("installer"));
        const auto icons = folder.getChildFile ("icons");
        ok = savePng (icon (512), icons.getChildFile ("es3-512.png")) && savePng (icon (64), icons.getChildFile ("es3-64.png")) && saveIco (icons.getChildFile ("es3.ico")) && ok;
        own.deleteRecursively();
        return ok ? 0 : 1;
    }

    shoot ("inicial", true, 2.0f);
    processor.setPatch (referencePatch());
    shoot ("referencia-100", false, 1.0f);
    shoot ("referencia-200", false, 2.0f);
    shoot ("router-100", true, 1.0f);
    shoot ("router-200", true, 2.0f);
    shoot ("avancado-100", false, 1.0f, advanced);
    shoot ("avancado-200", false, 2.0f, advanced);

    // ---- os campos da faixa central com o botao do mouse apertado: um com menu, um que se arrasta e a bolinha do zero
    auto pressed = [] (ui::Point where) { return [where] (ui::Panel& p) { p.onMenu = [] (const juce::PopupMenu&, std::function<void (int)>) {}; hold (p, where, where); }; };
    shoot ("router-campo-200", true, 2.0f, pressed ({ 80.0f, 296.0f }));
    set (P::router (0, P::RViaInt), 0.8f); set (P::router (1, P::RInt), 0.3f); set (P::router (1, P::RViaInt), -0.55f);
    shoot ("router-via-200", true, 2.0f, pressed ({ 260.0f, 352.0f }));
    shoot ("router-zero-200", true, 2.0f, pressed ({ 112.3f, 318.0f }));
    processor.setPatch (referencePatch());
    shoot ("vetor-campo-200", false, 2.0f, pressed ({ 620.0f, 313.0f }));
    shoot ("vetor-loop-200", false, 2.0f, pressed ({ 475.0f, 352.0f }));
    shoot ("vetor-modo-200", false, 2.0f, pressed ({ 670.0f, 340.0f }));

    // ---- o formato escolhido para a ressonancia, no meio dos dois botoes
    set (P::Flt1Band, 3); set (P::Flt2Band, 1);
    shoot ("banda-200", true, 2.0f);
    set (P::Flt1Band, 0); set (P::Flt2Band, 2);
    shoot ("banda-estreita-200", true, 2.0f);
    set (P::Flt2Band, 0);

    // ---- filtros em paralelo e osciladores desligados, no fim e no meio do movimento
    set (P::FltSeries, 0); set (P::Osc2On, 0); set (P::Osc3On, 0);
    shoot ("paralelo-200", true, 2.0f);
    set (P::FltSeries, 1); set (P::Osc2On, 1); set (P::Osc3On, 1);
    shoot ("girando-200", true, 2.0f, [&] (ui::Panel& p)
    {
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        set (P::FltSeries, 0); set (P::Osc2On, 0);
        for (int i = 1; i <= 14; ++i) p.tick (now + 0.05 * i);
    });
    set (P::FltSeries, 1); set (P::Osc2On, 1);

    // ---- faixa de baixo, valores a mostra e o painel reduzido aos macros
    auto strip = [&] (bool midi, bool only) { auto s = processor.uiState(); s.midiStrip = midi; s.macroOnly = only; processor.setUiState (s); };
    strip (true, false);
    shoot ("midi-200", false, 2.0f);
    strip (false, true);
    shoot ("so-macros-100", false, 1.0f);
    shoot ("so-macros-200", false, 2.0f);
    strip (false, false);
    shoot ("valor-200", false, 2.0f, [] (ui::Panel& p) { hold (p, ui::macroKnob (2).centre, ui::macroKnob (2).centre.translated (0.0f, -40.0f)); });
    shoot ("triangulo-200", false, 2.0f, [] (ui::Panel& p) { hold (p, { 250.0f, 162.0f }, { 243.0f, 172.0f }); });
    shoot ("quadrado-200", false, 2.0f, [] (ui::Panel& p) { hold (p, { 650.0f, 166.0f }, { 664.0f, 186.0f }); });

    // ---- boas-vindas e janelas
    shoot ("boas-vindas-200", false, 2.0f, [] (ui::Panel& p) { p.welcomePage().open (ui::WelcomePage::View::Steps); });
    shoot ("novidades-200", false, 2.0f, [] (ui::Panel& p) { p.welcomePage().open (ui::WelcomePage::View::Changes); });
    shoot ("sobre-200", false, 2.0f, [] (ui::Panel& p) { p.commands().about(); });
    shoot ("side-chain-200", false, 2.0f, [] (ui::Panel& p) { p.commands().toggleSideChain(); });
    shoot ("versao-nova-200", false, 2.0f, [] (ui::Panel& p) { p.commands().newVersion ("9.9.9"); });
    shoot ("soundbank-200", false, 2.0f, [] (ui::Panel& p) { p.commands().createSoundbank(); });
    shoot ("dica-200", true, 2.0f, [] (ui::Panel& p)
    {
        p.mousePosition = [] { return ui::Point (361.0f, 112.0f); };
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        p.tick (now); p.tick (now + 0.1); p.tick (now + 3.0);
    });

    // ---- relatar um problema: vazia e com os campos escritos
    auto written = [] (ui::Panel& p)
    {
        using R = ui::ReportPage;
        p.showReport();
        const std::pair<int, const char*> values[] { { R::Machine, "Dell Inspiron 15 3520" }, { R::System, "Windows 11 Home" }, { R::Version, "24H2 (26100.2605)" }, { R::Processor, "Intel Core i5-1235U, 16 GB" },
                                                     { R::Screen, "1920 x 1080, 125%" }, { R::Host, "FL Studio 24.2.2" }, { R::Audio, "48000 Hz, 512" }, { R::Title, "O som estala com acordes grandes" },
                                                     { R::Story, "Abri o preset Pad Largo e segurei um acorde de seis notas.\nEsperava um som limpo, mas ele estala.\n\nPassos:\n1. abrir o ES3 no FL Studio\n2. escolher o preset\n3. segurar o acorde" } };
        for (const auto& [field, value] : values) p.reportPage().field (field).setText (juce::String::fromUTF8 (value), false);
    };
    shoot ("relatar-200", false, 2.0f, [] (ui::Panel& p) { p.showReport(); });
    shoot ("relatar-escrito-200", false, 2.0f, written);

    // ---- o painel de cada sintetizador que o ES3 le
    auto faces = [&] (const char* prefix)
    {
        for (int i = 2; i < es3::kNumSynths; ++i)
        {
            const auto s = (es3::Synth) i;
            const auto keep = processor.getPatch();
            processor.setPatch (es3::familyStart (s));
            ES3Processor::PresetInfo info;
            info.name = juce::String ("Preset ") + es3::synthInfo (s).name;
            info.origin = es3::synthInfo (s).key;
            processor.setPresetInfo (info);
            shoot ((juce::String (prefix) + es3::synthInfo (s).name + "-100").toRawUTF8(), false, 1.0f);
            shoot ((juce::String (prefix) + es3::synthInfo (s).name + "-137").toRawUTF8(), false, 1.37f);
            shoot ((juce::String (prefix) + es3::synthInfo (s).name + "-200").toRawUTF8(), false, 2.0f);
            set (P::Flt2Band, 3);
            shoot ((juce::String ("banda-") + prefix + es3::synthInfo (s).name + "-200").toRawUTF8(), false, 2.0f);
            processor.setPresetInfo ({});
            processor.setPatch (keep);
        }
    };
    faces ("painel-");

    // ---- o programa independente, em um computador de mentira
    auto program = [&] (const char* name, bool open, const std::function<void (standalone::AudioPage&, juce::AudioDeviceManager&)>& change = {})
    {
        if (! juce::String (name).contains (only)) return;
        standalone::keyboardSource() = []
        {
            juce::Array<juce::MidiDeviceInfo> all;
            for (const char* k : { "Keystation 49 MK3", "LPK25 mk2", "USB MIDI Interface" }) all.add ({ k, k });
            return all;
        };
        juce::PropertySet file;
        juce::MemoryBlock sound;
        processor.getStateInformation (sound);
        file.setValue ("filterState", sound.toBase64Encoding());
        auto devices = std::make_unique<es3::test::FakeDevices> (change != nullptr);
        auto& manager = *devices;
        standalone::Host host (&file, std::move (devices));
        standalone::Window window (host);
        if (open) window.openAudio();
        if (change) change (window.audioPage(), manager);
        ok = savePng (picture (window, window.getLocalBounds(), 1.5f), folder.getChildFile (juce::String (name) + ".png")) && ok;
        standalone::keyboardSource() = {};
    };
    auto usual = [] (standalone::AudioPage&, juce::AudioDeviceManager&) {};
    program ("programa-150", false, usual);
    program ("programa-audio-150", true, usual);

    // ---- o manual, folha por folha
    auto manual = [&] (const char* language)
    {
        for (int i = 0; i < (int) ui::helpTopics().size(); ++i)
            shoot ((juce::String (language) + juce::String (i + 1).paddedLeft ('0', 2)).toRawUTF8(), false, 1.5f, [i] (ui::Panel& p) { p.showHelp (false); p.helpPage().choose (i); });
    };
    manual ("manual-pt-");

    // ---- barra moderna, skin escura e ingles
    settings->change ([] (V& v) { v.topBar = Settings::TopBar::Modern; });
    shoot ("moderna-100", false, 1.0f);
    shoot ("moderna-200", false, 2.0f);
    program ("programa-moderna-150", false, usual);
    settings->change ([] (V& v) { v.skin = Settings::Skin::Dark; });
    shoot ("escura-moderna-200", false, 2.0f);
    settings->change ([] (V& v) { v.topBar = Settings::TopBar::Classic; });
    shoot ("escura-100", true, 1.0f);
    shoot ("escura-200", true, 2.0f);
    shoot ("escura-vector-200", false, 2.0f);
    shoot ("escura-sobre-200", false, 2.0f, [] (ui::Panel& p) { p.commands().about(); });
    faces ("escura-painel-");
    settings->change ([] (V& v) { v.skin = Settings::Skin::Modern; });
    shoot ("nova-100", true, 1.0f);
    shoot ("nova-137", false, 1.37f);
    shoot ("nova-200", true, 2.0f);
    shoot ("nova-vector-200", false, 2.0f);
    faces ("nova-painel-");
    shoot ("nova-avancado-200", false, 2.0f, advanced);
    shoot ("nova-ajuda-200", false, 2.0f, [] (ui::Panel& p) { p.showHelp (false); });
    shoot ("nova-relatar-200", false, 2.0f, written);
    shoot ("nova-boas-vindas-200", false, 2.0f, [] (ui::Panel& p) { p.welcomePage().open (ui::WelcomePage::View::Steps); });
    shoot ("nova-novidades-200", false, 2.0f, [] (ui::Panel& p) { p.welcomePage().open (ui::WelcomePage::View::Changes); });
    shoot ("nova-sobre-200", false, 2.0f, [] (ui::Panel& p) { p.commands().about(); });
    shoot ("nova-valor-200", false, 2.0f, [] (ui::Panel& p) { hold (p, { 243.0f, 162.0f }, { 260.0f, 150.0f }); });
    program ("programa-nova-asio-150", true, [] (standalone::AudioPage&, juce::AudioDeviceManager& m) { standalone::Choices (m).setType ("ASIO"); });
    settings->change ([] (V& v) { v.topBar = Settings::TopBar::Modern; });
    shoot ("nova-barra-moderna-200", true, 2.0f);
    settings->change ([] (V& v) { v.topBar = Settings::TopBar::Classic; v.skin = Settings::Skin::Dark; });
    settings->change ([] (V& v) { v.language = Settings::LanguageChoice::English; });
    shoot ("escura-welcome-200", false, 2.0f, [] (ui::Panel& p) { p.welcomePage().open (ui::WelcomePage::View::Steps); });
    shoot ("escura-novidades-200", false, 2.0f, [] (ui::Panel& p) { p.welcomePage().open (ui::WelcomePage::View::Changes); });
    shoot ("escura-advanced-200", false, 2.0f, advanced);
    shoot ("escura-report-200", false, 2.0f, written);
    shoot ("escura-help-200", false, 2.0f, [] (ui::Panel& p) { p.showHelp (false); });
    shoot ("escura-value-200", false, 2.0f, [] (ui::Panel& p) { hold (p, { 243.0f, 162.0f }, { 260.0f, 150.0f }); });
    program ("programa-escura-asio-150", true, [] (standalone::AudioPage&, juce::AudioDeviceManager& m) { standalone::Choices (m).setType ("ASIO"); });
    program ("programa-escura-sem-placa-150", true);
    settings->change ([] (V& v) { v.skin = Settings::Skin::Classic; });
    shoot ("advanced-200", false, 2.0f, advanced);
    settings->change ([] (V& v) { v.topBar = Settings::TopBar::Modern; });
    shoot ("modern-200", true, 2.0f);
    manual ("manual-en-");
    own.deleteRecursively();
    return ok ? 0 : 1;
}
