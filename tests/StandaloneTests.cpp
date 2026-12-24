// O programa independente: opcoes de som, som preparado com antecedencia, a janela e a pagina "Audio e MIDI".
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "FakeAudio.h"
#include "PluginTestTools.h"
#include "standalone/Window.h"

using namespace es3::test;
using namespace standalone;
using juce::String;

namespace
{
// Escreve uma contagem sem fim: qualquer amostra perdida ou repetida aparece.
struct Counter final : juce::AudioIODeviceCallback
{
    void audioDeviceIOCallbackWithContext (const float* const*, int, float* const* outs, int channels, int n, const juce::AudioIODeviceCallbackContext&) override
    {
        if (const int ms = pause.exchange (0); ms > 0) juce::Thread::sleep (ms);
        for (int i = 0; i < n; ++i, ++next)
            for (int c = 0; c < channels; ++c) outs[c][i] = (float) next + 0.25f * (float) c;
        largest = juce::jmax (largest.load(), n);
    }
    void audioDeviceAboutToStart (juce::AudioIODevice* d) override { ++starts; size = d->getCurrentBufferSizeSamples(); }
    void audioDeviceStopped() override { ++stops; }
    int next = 1, starts = 0, stops = 0, size = 0;
    std::atomic<int> pause { 0 }, largest { 0 };
};

struct Program
{
    OwnFolder folder;
    WithSettings settings { [] (Settings::Values& v) { v = {}; v.language = Settings::LanguageChoice::Portuguese; v.scale = 1.0f; v.welcomed = Settings::installation(); } };
    juce::PropertiesFile::Options options = [] { juce::PropertiesFile::Options o; o.millisecondsBeforeSaving = -1; return o; }();
    juce::PropertiesFile file { folder.outside.getChildFile ("ES3.settings"), options };
    FakeDevices* devices = nullptr;
    std::unique_ptr<Host> host;
    std::unique_ptr<Window> window;

    explicit Program (bool withCards = true) { start (withCards); }
    ~Program() { stop(); keyboardSource() = {}; }

    void start (bool withCards = true)
    {
        auto d = std::make_unique<FakeDevices> (withCards);
        devices = d.get();
        host = std::make_unique<Host> (&file, std::move (d));
        window = std::make_unique<Window> (*host);
        window->editor().getPanel().onMenu = [this] (const juce::PopupMenu& m, std::function<void (int)> chosen) { menu = m; answer = std::move (chosen); };
    }
    void stop() { window.reset(); host.reset(); devices = nullptr; }

    // Abre o menu de um campo da pagina e escolhe a linha que comeca com "text".
    void pick (AudioPage::Button b, const String& text)
    {
        window->audioPage().click (b);
        for (juce::PopupMenu::MenuItemIterator i (menu); i.next();)
            if (i.getItem().text.startsWith (text)) { answer (i.getItem().itemID); return; }
        FAIL_CHECK ("item ausente: " << text);
    }
    juce::StringArray rows (AudioPage::Button b)
    {
        window->audioPage().click (b);
        juce::StringArray all;
        for (juce::PopupMenu::MenuItemIterator i (menu); i.next();) all.add (i.getItem().text + (i.getItem().shortcutKeyDescription.isEmpty() ? String() : " | " + i.getItem().shortcutKeyDescription) + (i.getItem().isTicked ? " *" : ""));
        return all;
    }

    juce::PopupMenu menu;
    std::function<void (int)> answer;
};
}

TEST_CASE ("Som preparado com antecedencia: nenhuma amostra perdida, e folga para demoras", "[programa]")
{
    FakeCard card { kShared, { "x" }, { 480 }, 480, { 48000.0 } };
    juce::BigInteger outs;
    outs.setRange (0, 2, true);
    RoomyDevice device (std::make_unique<FakeDevice> (card, "x"));
    auto& inner = dynamic_cast<FakeDevice&> (device.device());

    CHECK (device.getAvailableBufferSizes() == juce::Array<int> { 480, 1024, 1536, 2048, 3072, 4096, 6144, 8192 });
    CHECK (device.getAvailableSampleRates() == juce::Array<double> { 22050.0, 32000.0, 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 });
    CHECK (device.getCurrentSampleRate() == 48000.0);                                   // antes de abrir: a taxa do Windows
    CHECK (device.getDefaultBufferSize() == 480);

    auto check = [&] (juce::AudioBuffer<float> b, int& expected, int& silent)           // depois do silencio inicial, a contagem segue sem saltos
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float v = b.getSample (0, i);
            if (v == 0.0f) { ++silent; REQUIRE (b.getSample (1, i) == 0.0f); continue; }
            REQUIRE (v == (float) expected);
            REQUIRE (b.getSample (1, i) == (float) expected + 0.25f);
            ++expected;
        }
    };

    // ---- o tamanho da propria placa vai direto, sem outra thread
    {
        Counter source;
        REQUIRE (device.open ({}, outs, 96000.0, 480).isEmpty());
        CHECK (inner.getCurrentSampleRate() == 96000.0);
        CHECK (device.getCurrentBufferSizeSamples() == 480);
        device.start (&source);
        int expected = 1, silent = 0;
        for (int i = 0; i < 5; ++i) check (inner.pull(), expected, silent);
        CHECK (silent == 0);
        CHECK (device.getXRunCount() == -1);
        device.stop();
        CHECK (source.starts == 1); CHECK (source.stops == 1);
    }
    // ---- maior que o da placa
    for (int ahead : { 1024, 8192 })
    {
        Counter source;
        REQUIRE (device.open ({}, outs, 48000.0, ahead).isEmpty());
        CHECK (inner.getCurrentBufferSizeSamples() == 480);
        CHECK (device.getCurrentBufferSizeSamples() == ahead);
        CHECK (device.getOutputLatencyInSamples() == ahead + inner.getOutputLatencyInSamples());
        device.start (&source);
        CHECK (source.size == ahead);
        juce::Thread::sleep (60);                                                       // enche antes de tocar
        int expected = 1, silent = 0;
        for (int i = 0; i < 60; ++i)
        {
            if (i == 20) { source.pause = 8; }                                          // uma demora menor que a folga nao se ouve
            check (inner.pull(), expected, silent);
            juce::Thread::sleep (i > 20 && i < 23 ? 10 : 3);
        }
        CHECK (silent == 0);
        CHECK (device.getXRunCount() == 0);
        CHECK (source.largest <= 480);

        // uma demora maior que a folga falha, e contada, e o som volta sem perder nada
        source.pause = 150;
        for (int i = 0; i < 3 * ahead / 480; ++i) check (inner.pull(), expected, silent);
        CHECK (silent > 0);
        CHECK (device.getXRunCount() > 0);
        juce::Thread::sleep (250);
        const int gap = silent;
        for (int i = 0; i < 10; ++i) { check (inner.pull(), expected, silent); juce::Thread::sleep (3); }
        CHECK (silent == gap);
        device.close();
        CHECK (source.stops == 1);
        CHECK_FALSE (device.isOpen());
    }
}

TEST_CASE ("Opcoes de som: tamanhos e taxas de todos os modos do Windows em uma lista so", "[programa]")
{
    FakeDevices devices;
    devices.initialise (0, 2, nullptr, true);
    Choices choices (devices);
    auto now = [&] { auto* d = devices.getCurrentAudioDevice(); return d != nullptr ? devices.getCurrentAudioDeviceType() + " " + String (d->getCurrentBufferSizeSamples()) + " " + String ((int) d->getCurrentSampleRate()) + " " + devices.getAudioDeviceSetup().outputDeviceName : String ("nada"); };
    const auto speakers = FakeDevices::speakers();
    CHECK (now() == "Windows Audio 480 48000 " + speakers);
    CHECK (choices.types().size() == 5);

    const auto sizes = choices.sizes();
    REQUIRE (sizes.size() > 12);
    CHECK (std::is_sorted (sizes.begin(), sizes.end(), [] (auto& a, auto& b) { return a.samples < b.samples; }));
    CHECK (sizes.front() == Choices::Size { 128, kLowLatency });
    CHECK (sizes.back() == Choices::Size { 8192, kShared });
    for (const auto& s : { Choices::Size { 144, kExclusive }, { 256, kLowLatency }, { 480, kShared }, { 512, kExclusive }, { 1024, kShared }, { 4096, kShared } })
    {
        INFO (s.samples);
        CHECK (std::count (sizes.begin(), sizes.end(), s) == 1);
    }
    const auto rates = choices.rates();
    REQUIRE (rates.size() == 8);
    CHECK (rates.front() == Choices::Rate { 22050, kShared });
    CHECK (rates.back() == Choices::Rate { 192000, kShared });

    // ---- cada escolha usa o modo que a tem, na mesma saida e na mesma taxa
    CHECK (choices.setSize ({ 256, kLowLatency }).isEmpty());
    CHECK (now() == String (kLowLatency) + " 256 48000 " + speakers);
    CHECK (choices.sizes().size() == sizes.size() + 5);                                 // no modo em uso aparecem todos os 12 tamanhos dele
    CHECK (choices.setSize ({ 4096, kShared }).isEmpty());
    CHECK (now() == "Windows Audio 4096 48000 " + speakers);
    CHECK (devices.card()->getCurrentBufferSizeSamples() == 480);
    CHECK (choices.setRate ({ 96000, kShared }).isEmpty());
    CHECK (now() == "Windows Audio 4096 96000 " + speakers);
    CHECK (choices.setSize ({ 144, kExclusive }).isEmpty());
    CHECK (now() == String (kExclusive) + " 144 96000 " + speakers);
    CHECK (choices.setOutput ("Fones de ouvido (USB Audio Device)").isEmpty());
    CHECK (now() == String (kExclusive) + " 144 96000 Fones de ouvido (USB Audio Device)");
    CHECK (choices.setType ("DirectSound").isEmpty());                                  // este nao tem os fones: usa a saida padrao
    CHECK (devices.getAudioDeviceSetup().outputDeviceName == utf8 ("Driver de som primário"));
    for (const auto& s : choices.sizes()) CHECK (s.type == "DirectSound");
    CHECK (choices.setType ("ASIO").isEmpty());
    CHECK (choices.sizes().size() == 5);
    for (const auto& r : choices.rates()) CHECK (r.type == "ASIO");

    // ---- o que nao abre volta ao que era, com a explicacao
    CHECK (choices.setType (kShared).isEmpty());
    CHECK (choices.setOutput (speakers).isEmpty());
    const auto before = now();
    devices.exclusiveBusy = true;
    CHECK (choices.setSize ({ 144, kExclusive }).contains ("exclusiv"));
    CHECK (now() == before);
    CHECK (choices.setType (kExclusive).isNotEmpty());
    CHECK (now() == before);

    // ---- sem placa nenhuma
    FakeDevices none (false);
    none.initialise (0, 2, nullptr, true);
    Choices empty (none);
    CHECK (empty.sizes().empty());
    CHECK (empty.rates().empty());
    CHECK (empty.outputs().isEmpty());
}

TEST_CASE ("Programa independente: a janela, a pagina de som e o que fica guardado", "[programa]")
{
    using B = AudioPage::Button;
    juce::Array<juce::MidiDeviceInfo> plugged;
    keyboardSource() = [&] { return plugged; };
    plugged.add ({ "Teclado USB", "id-1" });
    Program p;
    keyboardSource() = [&] { return plugged; };
    auto& panel = p.window->editor().getPanel();
    auto& page = p.window->audioPage();
    CHECK (p.window->getName() == "ES3");
    CHECK (p.window->editor().getHeight() == ui::kHeight + 52);                          // com o teclado
    CHECK (p.window->audioButton().getButtonText() == utf8 ("Áudio e MIDI"));
    CHECK_FALSE (page.isVisible());
    p.window->audioButton().onClick();
    CHECK (page.isVisible());
    CHECK (page.getBounds() == panel.getLocalBounds());
    CHECK (page.keyboards().size() == 1);

    // ---- os campos mostram o que esta em uso, e os menus, tudo o que existe
    CHECK (page.valueOf (B::Type) == "Windows Audio");
    CHECK (page.valueOf (B::Output) == FakeDevices::speakers());
    CHECK (page.valueOf (B::Rate) == "48000 Hz");
    CHECK (page.valueOf (B::Size) == "480 amostras  (10.0 ms)");
    CHECK (p.rows (B::Type).joinIntoString ("; ") == utf8 ("Windows Audio *; Windows Audio, exclusivo; Windows Audio, baixa latência; DirectSound; ASIO"));
    CHECK (p.rows (B::Rate).size() == 8);
    CHECK (p.rows (B::Rate).contains ("48000 Hz *"));
    CHECK (p.rows (B::Size).contains (utf8 ("128 amostras  (2.7 ms) | Windows Audio, baixa latência")));
    CHECK (p.rows (B::Size).contains ("8192 amostras  (170.7 ms)"));
    CHECK (page.areaOf (B::Driver).isEmpty());
    p.pick (B::Size, "2048 ");
    CHECK (page.valueOf (B::Size) == "2048 amostras  (42.7 ms)");
    p.pick (B::Rate, "96000 ");
    CHECK (page.valueOf (B::Rate) == "96000 Hz");
    CHECK (p.host->processor().getSampleRate() == 96000.0);
    p.devices->exclusiveBusy = true;
    p.pick (B::Type, "Windows Audio, exclusivo");
    CHECK (page.notice().contains ("exclusivo"));
    CHECK (page.valueOf (B::Type) == "Windows Audio");
    page.click (B::Test);                                                               // o som de teste sai pela placa
    juce::Thread::sleep (100);
    float loudest = 0.0f;
    for (int i = 0; i < 40; ++i) { loudest = juce::jmax (loudest, p.devices->card()->pull().getMagnitude (0, 480)); juce::Thread::sleep (2); }
    CHECK (loudest > 0.05f);

    // ---- o som do ES3 sai pela mesma placa: silencio, uma nota, silencio
    auto level = [&] (int blocks) { float m = 0.0f; for (int i = 0; i < blocks; ++i) { m = p.devices->card()->pull().getMagnitude (0, 480); juce::Thread::sleep (1); } return m; };
    CHECK (level (300) < 1.0e-4f);
    p.host->processor().queueMidi (0x90, 60, 100);
    CHECK (level (40) > 0.01f);
    p.host->processor().queueMidi (0x80, 60, 0);
    CHECK (level (300) < 1.0e-3f);
    page.click (B::Close);
    CHECK_FALSE (page.isVisible());

    // ---- Esc fecha; com os macros sozinhos, o painel abre espaco para a pagina
    p.window->openAudio();
    CHECK (page.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)));
    CHECK_FALSE (page.isVisible());
    auto state = p.host->processor().uiState();
    state.macroOnly = true;
    p.host->processor().setUiState (state);
    panel.stripChanged();
    CHECK (panel.isCompact());
    CHECK (p.window->editor().getHeight() == panel.getHeight() + 52);
    p.window->openAudio();
    panel.tick (1.0e6);
    CHECK_FALSE (panel.isCompact());
    page.close();
    panel.tick (1.0e6 + 1.0);
    CHECK (panel.isCompact());

    // ---- Ctrl + Z e Ctrl + Y
    auto& volume = p.host->processor().param (es3::P::Volume);
    p.host->processor().aboutToChange ("Volume");
    volume.setFromUi (-20.0f);
    CHECK (p.window->keyPressed (juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)));
    CHECK (volume.get() != -20.0f);
    CHECK (p.window->keyPressed (juce::KeyPress ('y', juce::ModifierKeys::commandModifier, 0)));
    CHECK (volume.get() == Catch::Approx (-20.0f));

    // ---- na proxima vez, tudo como ficou
    p.host->saveSound();
    p.stop();
    CHECK (p.file.getValue ("midiSeen").contains ("id-1"));
    CHECK (p.file.containsKey ("windowX"));
    p.start();
    CHECK (p.host->processor().param (es3::P::Volume).get() == Catch::Approx (-20.0f));
    CHECK (p.window->audioPage().valueOf (B::Size) == "2048 amostras  (21.3 ms)");
    CHECK (p.window->audioPage().valueOf (B::Rate) == "96000 Hz");

    // ---- o driver ASIO tem o proprio painel, e o idioma muda a janela toda
    p.pick (B::Type, "ASIO");
    CHECK_FALSE (p.window->audioPage().areaOf (B::Driver).isEmpty());
    p.settings.settings->change ([] (Settings::Values& v) { v.language = Settings::LanguageChoice::English; });
    deliverMessages (400);
    CHECK (p.window->audioButton().getButtonText() == "Audio & MIDI");
    CHECK (p.window->audioPage().valueOf (B::Size).contains ("samples"));
}

TEST_CASE ("Programa independente sem placa de som: abre, avisa e nao toca nada", "[programa]")
{
    Program p (false);
    auto& page = p.window->audioPage();
    p.window->openAudio();
    CHECK (page.valueOf (AudioPage::Output) == utf8 ("Nenhuma saída de som"));
    for (auto b : { AudioPage::Type, AudioPage::Output, AudioPage::Rate, AudioPage::Size, AudioPage::Test, AudioPage::Driver }) page.click (b);
    CHECK (page.keyboards().isEmpty());
    page.click (AudioPage::Close);
    CHECK_FALSE (page.isVisible());
}
