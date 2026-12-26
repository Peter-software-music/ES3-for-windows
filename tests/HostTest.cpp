// Um hospedeiro minimo: carrega o ES3.vst3 ja compilado pela interface VST3 e o usa como um programa de musica
// usaria (procurar, abrir, tocar por MIDI, automatizar, salvar e reabrir o projeto, mostrar a janela).
//
//   es3_host_test <caminho do ES3.vst3> [opcoes do Catch2]
//
// No Windows, confere na propria tela se a janela do plugin aparece desenhada. Com a variavel ES3_FOTOS apontando
// para uma pasta, tambem guarda a foto.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include <iostream>
#include <map>
#include <thread>

#include <juce_audio_processors/juce_audio_processors.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#endif

#include "TestTools.h"

using Catch::Approx;
using namespace es3::test;

namespace { juce::File pluginFile; }

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    if (argc < 2) { std::cerr << "uso: es3_host_test <caminho do ES3.vst3> [opcoes do Catch2]\n"; return 2; }
    pluginFile = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[1]));
    if (! pluginFile.exists()) { std::cerr << "nao encontrado: " << pluginFile.getFullPathName() << "\n"; return 2; }
    std::cout << "Plugin: " << pluginFile.getFullPathName() << "\nSistema: " << juce::SystemStats::getOperatingSystemName() << "\n";
    argv[1] = argv[0];
    return Catch::Session().run (argc - 1, argv + 1);
}

namespace
{
struct Clock final : juce::AudioPlayHead
{
    double bpm = 120.0, fs = 44100.0;
    juce::int64 samples = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (bpm);
        i.setIsPlaying (true);
        i.setTimeInSamples (samples);
        i.setTimeInSeconds ((double) samples / fs);
        i.setPpqPosition ((double) samples / fs * bpm / 60.0);
        i.setTimeSignature (juce::AudioPlayHead::TimeSignature { 4, 4 });
        return i;
    }
};

juce::PluginDescription describe()
{
    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> found;
    format.findAllTypesForFile (found, pluginFile.getFullPathName());
    REQUIRE (found.size() == 1);
    return *found[0];
}

struct Plugin
{
    juce::VST3PluginFormat format;
    std::unique_ptr<juce::AudioPluginInstance> p;
    juce::AudioBuffer<float> buffer;
    juce::MidiBuffer midi;
    Clock clock;
    int block;

    explicit Plugin (double fs = 44100.0, int size = 512) : block (size)
    {
        static const auto description = describe();
        juce::String error;
        p = format.createInstanceFromDescription (description, fs, size, error);
        INFO (error.toStdString());
        REQUIRE (p != nullptr);
        p->setPlayHead (&clock);
        prepare (fs, size);
    }
    ~Plugin() { if (p != nullptr) p->releaseResources(); }

    void prepare (double fs, int size)
    {
        block = size;
        clock.fs = fs;
        p->setRateAndBufferSizeDetails (fs, size);
        p->prepareToPlay (fs, size);
        buffer.setSize (juce::jmax (2, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), size);
    }
    std::vector<float> record (double seconds, int channel = 0)
    {
        std::vector<float> out;
        const int blocks = juce::jmax (1, (int) std::ceil (seconds * clock.fs / block));
        for (int i = 0; i < blocks; ++i)
        {
            buffer.clear();
            p->processBlock (buffer, midi);
            midi.clear();
            clock.samples += block;
            const auto* x = buffer.getReadPointer (channel);
            out.insert (out.end(), x, x + block);
        }
        return out;
    }
    void on (int note, float v = 0.8f) { midi.addEvent (juce::MidiMessage::noteOn (1, note, v), 0); }
    void off (int note)                { midi.addEvent (juce::MidiMessage::noteOff (1, note), 0); }
    void cc (int number, int value)    { midi.addEvent (juce::MidiMessage::controllerEvent (1, number, value), 0); }

    juce::AudioProcessorParameter& param (const juce::String& name)
    {
        for (auto* q : p->getParameters()) if (q->getName (200) == name) return *q;
        FAIL ("parametro ausente: " + name.toStdString());
        throw std::runtime_error ("ausente");
    }
    void set (const juce::String& name, const juce::String& text) { auto& q = param (name); q.setValueNotifyingHost (q.getValueForText (text)); }
};

double brightness (const std::vector<float>& x, double fs)       // centroide do espectro, em Hz
{
    const auto s = powerSpectrum (x, x.size() / 2 - 8192, 16384);
    double a = 0, b = 0;
    for (size_t i = 1; i < s.size(); ++i) { a += s[i] * (double) i * fs / 16384.0; b += s[i]; }
    return a / std::max (b, 1.0e-30);
}

void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
}

TEST_CASE ("Hospedeiro: o plugin e encontrado e identificado como instrumento", "[vst3]")
{
    const auto d = describe();
    CHECK (d.name == "ES3");
    CHECK (d.isInstrument);
    CHECK (d.manufacturerName == "ES3 Project");
    CHECK (d.category.contains ("Instrument"));
    CHECK (d.version.isNotEmpty());
    std::cout << "MEDIDA versao do plugin = " << d.version << "\n";
}

TEST_CASE ("Hospedeiro: notas MIDI soam afinadas em estereo e terminam em silencio", "[vst3][midi]")
{
    Plugin h;
    CHECK (h.p->getLatencySamples() == 0);
    CHECK (h.p->getTotalNumOutputChannels() >= 2);
    CHECK (peak (h.record (0.1)) == 0.0);
    h.on (69);
    const auto a = h.record (1.0);
    CHECK (allFinite (a));
    CHECK (peak (a) > 0.05);
    const double hz = measureFrequency (a, 44100.0, 440.0);
    CHECK (std::fabs (cents (hz, 440.0)) < 0.5);
    std::cout << "MEDIDA frequencia do la central no VST3 = " << juce::String (hz, 4) << " Hz (440 esperado)\n";
    h.off (69);
    h.record (0.3);
    CHECK (peak (h.record (0.1)) < 1.0e-5);

    h.on (60, 0.2f); const double soft = peak (h.record (0.4)); h.off (60); h.record (0.3);
    h.on (60, 1.0f); const double loud = peak (h.record (0.4)); h.off (60); h.record (0.3);
    CHECK (loud > soft * 1.3);                                                       // velocidade
}

TEST_CASE ("Hospedeiro: pitch bend, roda de modulacao e pedal de sustain", "[vst3][midi]")
{
    Plugin h;
    h.on (57);
    h.midi.addEvent (juce::MidiMessage::pitchWheel (1, 16383), 0);
    h.record (0.2);
    CHECK (std::fabs (cents (measureFrequency (h.record (0.6), 44100.0, 246.94), 246.94)) < 1.0);        // la 2 + 2 semitons = si 2
    h.midi.addEvent (juce::MidiMessage::pitchWheel (1, 8192), 0);
    h.record (0.2);
    CHECK (std::fabs (cents (measureFrequency (h.record (0.6), 44100.0, 220.0), 220.0)) < 1.0);

    h.cc (64, 127); h.record (0.05);
    h.off (57);
    h.record (0.3);
    CHECK (peak (h.record (0.1)) > 0.03);                                            // o pedal segura a nota
    h.cc (64, 0); h.record (0.3);
    CHECK (peak (h.record (0.1)) < 1.0e-5);

    auto spread = [&]                                                               // variacao de afinacao ao longo de um segundo
    {
        h.on (57); h.record (0.1);
        const auto x = h.record (1.0);
        double low = 1e9, high = 0;
        for (size_t at = 0; at + 7000 < x.size(); at += 1500) { const double f = measureFrequency (x, 44100.0, 220.0, at, 4096, 256); low = std::min (low, f); high = std::max (high, f); }
        h.off (57); h.record (0.3);
        return cents (high, low);
    };
    CHECK (spread() < 1.0);
    h.cc (1, 127); h.record (0.1);
    CHECK (spread() > 10.0);                                                        // a roda traz vibrato
}

TEST_CASE ("Hospedeiro: automacao de parametros altera o som", "[vst3][automacao]")
{
    Plugin h;
    std::cout << "MEDIDA parametros visiveis no hospedeiro = " << h.p->getParameters().size() << "\n";
    h.on (45);
    h.record (0.2);
    const double open = brightness (h.record (0.8), 44100.0);
    h.set ("Filter 2 Cutoff", "200 Hz");
    h.set ("Filter Blend", "1");
    h.record (0.2);
    const double closed = brightness (h.record (0.8), 44100.0);
    CHECK (closed < open * 0.6);
    CHECK (es3::cutoffHz (es3::cutFromKnob (h.param ("Filter 2 Cutoff").getValue())) == Approx (200.0).margin (1.0));      // o botao segue a curva do ES2

    for (int i = 0; i < 200; ++i)                                                    // automacao continua, bloco a bloco
    {
        h.param ("Filter 2 Cutoff").setValueNotifyingHost (0.5f + 0.5f * std::sin (0.1f * (float) i));
        h.param ("Osc 1 Wave").setValueNotifyingHost ((float) (i % 12) / 11.0f);
        REQUIRE (allFinite (h.record (0.01)));
    }
}

TEST_CASE ("Hospedeiro: o LFO 2 segue o andamento do projeto", "[vst3][andamento]")
{
    for (const double bpm : { 90.0, 150.0 })
    {
        Plugin h;
        h.clock.bpm = bpm;
        h.set ("Router 5 Target", "Amp"); h.set ("Router 5 Source", "LFO2"); h.set ("Router 5 Intensity", "0.9");
        h.set ("LFO 2 Rate", "1/4");
        h.on (69);
        const auto x = h.record (8.0);
        std::vector<float> level;                                                    // volume a cada 5 ms
        for (size_t at = 0; at + 220 < x.size(); at += 220) level.push_back ((float) rms (x, at, 220));
        double mean = 0; for (float v : level) mean += v; mean /= (double) level.size();
        for (auto& v : level) v -= (float) mean;
        double best = 0, bestHz = 0;
        for (double hz = 0.5; hz < 8.0; hz += 0.01) { const double a = toneAmplitude (level, 44100.0 / 220.0, hz); if (a > best) { best = a; bestHz = hz; } }
        CHECK (bestHz == Approx (bpm / 60.0).margin (0.03));                         // uma volta por seminima
    }
}

TEST_CASE ("Hospedeiro: projeto salvo e reaberto volta igual", "[vst3][estado]")
{
    juce::MemoryBlock state;
    std::vector<float> values;
    juce::StringArray texts;               // o hospedeiro guarda "0,92" mesmo quando o parametro so tem tres posicoes
    {
        Plugin h;
        juce::Random random (42);
        for (auto* q : h.p->getParameters())
            if (! q->getName (40).startsWith ("MIDI CC") && q->getName (40) != "Volume" && q->getName (40) != "Bypass") q->setValueNotifyingHost (random.nextFloat());
        h.record (0.1);
        h.p->getStateInformation (state);
        for (auto* q : h.p->getParameters()) { values.push_back (q->getValue()); texts.add (q->getText (q->getValue(), 100)); }
    }
    CHECK (state.getSize() > 1000);
    {
        Plugin h;
        h.p->setStateInformation (state.getData(), (int) state.getSize());
        h.record (0.1);
        const auto& list = h.p->getParameters();
        REQUIRE (list.size() == (int) values.size());
        for (int i = 0; i < list.size(); ++i) 
        {
            INFO (list[i]->getName (80).toStdString() << ": " << texts[i].toStdString() << " -> " << list[i]->getText (list[i]->getValue(), 100).toStdString());
            CHECK ((list[i]->getText (list[i]->getValue(), 100) == texts[i] || std::fabs (list[i]->getValue() - values[(size_t) i]) < 2.0e-3f));
        }
    }
}

TEST_CASE ("Hospedeiro: troca de taxa de amostragem e de buffer com o projeto aberto", "[vst3][audio]")
{
    Plugin h;
    for (const double fs : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        for (const int size : { 32, 441, 512, 2048 })
        {
            INFO (fs << " Hz, buffer de " << size);
            h.p->releaseResources();
            h.prepare (fs, size);
            h.on (69);
            const auto a = h.record (0.6);
            CHECK (allFinite (a));
            CHECK (std::fabs (cents (measureFrequency (a, fs, 440.0, (size_t) (0.05 * fs), (size_t) (0.35 * fs), 512), 440.0)) < 1.0);
            h.off (69);
            h.record (0.2);
        }
    h.p->setNonRealtime (true);                                                      // exportacao mais rapida que o tempo real
    h.on (60); CHECK (peak (h.record (0.2)) > 0.03);
}

#if JUCE_WINDOWS
// Copia o que esta visivel na tela, na area da janela. A captura do JUCE nao serve aqui: ela so devolve o que o
// proprio programa desenhou, e a janela do plugin, que pertence a outro arquivo, sairia sempre preta.
static juce::Image photograph (juce::Component& window)
{
    RECT r {};
    GetWindowRect ((HWND) window.getWindowHandle(), &r);
    const int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0) return {};
    BITMAPINFO info {};
    info.bmiHeader.biSize = sizeof (BITMAPINFOHEADER);
    info.bmiHeader.biWidth = w;
    info.bmiHeader.biHeight = -h;                          // linhas de cima para baixo
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC screen = GetDC (nullptr), memory = CreateCompatibleDC (screen);
    HBITMAP bitmap = CreateDIBSection (screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    juce::Image image;
    if (bitmap != nullptr && bits != nullptr)
    {
        const HGDIOBJ previous = SelectObject (memory, bitmap);
        if (BitBlt (memory, 0, 0, w, h, screen, r.left, r.top, SRCCOPY | CAPTUREBLT))
        {
            GdiFlush();
            image = juce::Image (juce::Image::RGB, w, h, true, juce::SoftwareImageType());
            juce::Image::BitmapData out (image, juce::Image::BitmapData::writeOnly);
            const auto* px = static_cast<const juce::uint8*> (bits);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x, px += 4) out.setPixelColour (x, y, juce::Colour (px[2], px[1], px[0]));
        }
        SelectObject (memory, previous);
        DeleteObject (bitmap);
    }
    DeleteDC (memory);
    ReleaseDC (nullptr, screen);
    return image;
}
#endif

TEST_CASE ("Hospedeiro: a janela abre, muda de tamanho e fecha enquanto o som toca", "[vst3][janela]")
{
    if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) SKIP ("sem tela neste computador");
    Plugin h;
    h.on (48); h.on (55); h.on (64);
    std::atomic<bool> stop { false }, bad { false };
    std::thread audio ([&] { while (! stop) { if (! allFinite (h.record (0.01))) bad = true; std::this_thread::sleep_for (std::chrono::milliseconds (8)); } });

    for (int round = 0; round < 3; ++round)
    {
        auto* editor = h.p->createEditorAndMakeActive();
        REQUIRE (editor != nullptr);
        struct Window final : juce::DocumentWindow
        {
            using DocumentWindow::DocumentWindow;
            void closeButtonPressed() override {}
        } window ("ES3 no hospedeiro de teste", juce::Colours::black, juce::DocumentWindow::closeButton);
        window.setUsingNativeTitleBar (true);
        window.setContentNonOwned (editor, true);
        window.setTopLeftPosition (10, 40);
        window.setAlwaysOnTop (true);                      // outra janela na frente estragaria a foto
        window.setVisible (true);
        window.toFront (true);
        pump (700);
        CHECK (editor->getWidth() >= 350);
        CHECK ((double) editor->getWidth() / editor->getHeight() == Approx (700.0 / 514.0).epsilon (0.01));     // proporcao original
        if (editor->isResizable())
        {
            editor->setSize (875, 643);
            pump (400);
            CHECK ((double) editor->getWidth() / editor->getHeight() == Approx (700.0 / 514.0).epsilon (0.01));
        }
       #if JUCE_WINDOWS
        // a janela precisa aparecer desenhada na tela: o painel tem milhares de cores; uma janela vazia, uma ou duas
        const auto image = photograph (window);
        REQUIRE (image.isValid());
        std::map<juce::uint32, int> colours;
        int samples = 0, mostCommon = 0;
        for (int y = image.getHeight() / 8; y < image.getHeight(); y += 3)
            for (int x = 0; x < image.getWidth(); x += 3, ++samples) mostCommon = juce::jmax (mostCommon, ++colours[image.getPixelAt (x, y).getARGB()]);
        if (round == 2) std::cout << "MEDIDA janela do VST3 vista na tela = " << colours.size() << " cores diferentes (uma janela vazia teria 1)\n";
        CHECK (colours.size() > 1000);
        CHECK (mostCommon < samples / 3);
        if (const auto folder = juce::SystemStats::getEnvironmentVariable ("ES3_FOTOS", {}); round == 2 && folder.isNotEmpty())
        {
            const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (folder).getChildFile ("vst3-no-hospedeiro.png");
            file.getParentDirectory().createDirectory();
            file.deleteFile();
            juce::FileOutputStream out (file);
            if (out.openedOk()) juce::PNGImageFormat().writeImageToStream (image, out);
        }
       #endif
        window.clearContentComponent();
        h.p->editorBeingDeleted (editor);
        delete editor;
        pump (100);
    }
    stop = true;
    audio.join();
    CHECK_FALSE (bad);
}

TEST_CASE ("Hospedeiro: varias copias ao mesmo tempo, abrir e fechar repetidas vezes", "[vst3][estabilidade]")
{
    std::vector<std::unique_ptr<Plugin>> many;
    for (int i = 0; i < 6; ++i) many.push_back (std::make_unique<Plugin>());
    many[2]->on (60);
    for (size_t i = 0; i < many.size(); ++i) CHECK ((peak (many[i]->record (0.2)) > 0.0) == (i == 2));       // nenhuma interfere na outra
    many.clear();
    for (int i = 0; i < 12; ++i) { Plugin h; h.on (60); CHECK (peak (h.record (0.05)) > 0.0); }
}

TEST_CASE ("Hospedeiro: sessao longa com notas e automacao ao acaso", "[vst3][estabilidade]")
{
    Plugin h (44100.0, 256);
    juce::Random random (7);
    std::vector<juce::AudioProcessorParameter*> list;
    for (auto* q : h.p->getParameters())
        if (const auto n = q->getName (80); ! n.startsWith ("MIDI CC") && n != "Bypass" && n != "Volume") list.push_back (q);

    const double seconds = 180.0;
    std::vector<int> held;
    double top = 0;
    const auto start = juce::Time::getMillisecondCounterHiRes();
    for (double t = 0; t < seconds; t += 0.1)
    {
        if (random.nextFloat() < 0.7f) { const int n = 30 + random.nextInt (70); h.on (n, 0.2f + 0.8f * random.nextFloat()); held.push_back (n); }
        if (held.size() > 9 || (! held.empty() && random.nextFloat() < 0.5f)) { h.off (held.front()); held.erase (held.begin()); }
        for (int k = 0; k < 3; ++k) list[(size_t) random.nextInt ((int) list.size())]->setValueNotifyingHost (random.nextFloat());
        const auto x = h.record (0.1);
        REQUIRE (allFinite (x));
        top = std::max (top, peak (x));
    }
    const double spent = 0.001 * (juce::Time::getMillisecondCounterHiRes() - start);
    CHECK (top < 8.0);
    for (int n : held) h.off (n);
    std::cout << "MEDIDA sessao longa = " << seconds << " s de audio em " << juce::String (spent, 1) << " s ("
              << juce::String (100.0 * spent / seconds, 1) << "% de um nucleo, com automacao)\n";
}
