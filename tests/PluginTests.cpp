// O processador do plugin visto pelo host: estado, notas, automacao, formatos de audio e tempo real.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <new>

#include "PluginTestTools.h"
#include "plugin/Machine.h"

namespace P = es3::P;
using Catch::Approx;
using namespace es3::test;

// ---- conta alocacoes de memoria feitas enquanto "watching" estiver ligado neste thread
namespace { thread_local bool watching = false; thread_local int allocations = 0; }
void* operator new (std::size_t n)
{
    if (watching) ++allocations;
    if (void* p = std::malloc (n == 0 ? 1 : n)) return p;
    throw std::bad_alloc();
}
void* operator new[] (std::size_t n)                         { return ::operator new (n); }
void operator delete (void* p) noexcept                      { if (watching && p != nullptr) ++allocations; std::free (p); }
void operator delete[] (void* p) noexcept                    { ::operator delete (p); }
void operator delete (void* p, std::size_t) noexcept         { ::operator delete (p); }
void operator delete[] (void* p, std::size_t) noexcept       { ::operator delete (p); }

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    // preferencias e pasta do usuario proprias: os testes nao leem nem alteram as de quem os executa
    const auto own = juce::File::createTempFile ("es3-testes");
    Settings::setFile (own.getChildFile ("Preferencias.xml"));
    userfolder::setRoot (own.getChildFile ("ES3"));
    UpdateNotice::source() = [] { return juce::String(); };          // nenhum teste usa a internet
    int result = 0;
    {
        const WithSettings inPortuguese ([] (Settings::Values& v) { v.language = Settings::LanguageChoice::Portuguese; v.welcomed = Settings::installation(); });
        result = Catch::Session().run (argc, argv);
    }
    own.deleteRecursively();
    return result;
}

namespace
{
struct Host
{
    ES3Processor p;
    juce::AudioBuffer<float> buffer;
    juce::MidiBuffer midi;
    int block;

    explicit Host (double fs = 48000.0, int size = 256) : buffer (2, size), block (size)
    {
        p.setPlayConfigDetails (0, 2, fs, size);
        p.prepareToPlay (fs, size);
    }
    float run (int blocks = 1)               // maior valor absoluto
    {
        float peak = 0.0f;
        for (int i = 0; i < blocks; ++i)
        {
            for (int c = 0; c < buffer.getNumChannels(); ++c)
                juce::FloatVectorOperations::fill (buffer.getWritePointer (c), 99.0f, block);        // lixo que o plugin precisa sobrescrever
            p.processBlock (buffer, midi);
            midi.clear();
            peak = juce::jmax (peak, buffer.getMagnitude (0, block));
            for (int c = 0; c < 2; ++c)
                for (int k = 0; k < block; ++k) if (! std::isfinite (buffer.getSample (c, k))) return 1.0e9f;
        }
        return peak;
    }
    void on (int note, float v = 0.8f, int at = 0) { midi.addEvent (juce::MidiMessage::noteOn (1, note, v), at); }
    void off (int note, int at = 0)                { midi.addEvent (juce::MidiMessage::noteOff (1, note), at); }
};
}

TEST_CASE ("O nome do computador em um relato: marca, linha e modelo, sem repetir nem usar textos de exemplo", "[plugin][relato]")
{
    using machine::describe;
    CHECK (describe ({ "Dell Inc.", "Inspiron", "Inspiron 15 3520", "", "Dell Inc.", "0ABCDE" }) == "Dell Inc. Inspiron 15 3520");
    CHECK (describe ({ "LENOVO", "IdeaPad 3 15IML05", "81WB", "IdeaPad 3 15IML05", "LENOVO", "LNVNB161216" }) == "LENOVO IdeaPad 3 15IML05 (81WB)");
    CHECK (describe ({ "HP", "103C_5335KV HP Pavilion", "HP Pavilion Laptop 15-eg0xxx", "Type1ProductConfigId", "HP", "87CB" }) == "HP Pavilion Laptop 15-eg0xxx");
    CHECK (describe ({ "ASUSTeK COMPUTER INC.", "VivoBook", "VivoBook_ASUSLaptop X512FA", "1.0", "", "" }) == "ASUSTeK COMPUTER INC. VivoBook_ASUSLaptop X512FA");
    CHECK (describe ({ "Acer", "Aspire 5", "A515-54", "V1.10", "", "" }) == "Acer Aspire 5 A515-54");
    CHECK (describe ({ "System manufacturer", "To be filled by O.E.M.", "System Product Name", "System Version", "ASUSTeK COMPUTER INC.", "PRIME B450M-GAMING/BR" }).endsWith ("ASUSTeK COMPUTER INC. PRIME B450M-GAMING/BR"));
    CHECK (describe ({ "To Be Filled By O.E.M.", "Default string", "Default string", "Default string", "Default string", "Default string" }).isEmpty());
    CHECK (describe ({}).isEmpty());
    CHECK (machine::edition ("Core") == "Home");
    CHECK (machine::edition ("Professional") == "Pro");
    CHECK (machine::edition ("Outra") == "Outra");
    CHECK (machine::system().isNotEmpty());
    CHECK (machine::processor().contains ("GB"));
}

TEST_CASE ("O estado do plugin e salvo e restaurado", "[plugin][estado]")
{
    juce::Random rng (1234);
    ES3Processor a;
    for (int i = 0; i < es3::kNumParams; ++i) a.param (i).setValueNotifyingHost (rng.nextFloat());
    a.setPresetInfo ({ juce::String::fromUTF8 ("Baixo do João"), "Baixos", false, { { "futuro", "42" } } });
    juce::MemoryBlock state;
    a.getStateInformation (state);

    ES3Processor b;
    b.setStateInformation (state.getData(), (int) state.getSize());
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        INFO (es3::spec (i).id);
        REQUIRE (b.param (i).get() == Approx (a.param (i).get()).margin (1e-4).epsilon (1e-4));
    }
    CHECK (b.presetInfo().name == juce::String::fromUTF8 ("Baixo do João"));
    REQUIRE (b.presetInfo().unknown.size() == 1);                      // dados que esta versao nao conhece nao se perdem
    CHECK (b.presetInfo().unknown[0].second == "42");

    // dados invalidos nao podem derrubar nem alterar o plugin
    const char garbage[] = "isto nao e um estado do ES3";
    b.setStateInformation (garbage, sizeof garbage);
    b.setStateInformation (state.getData(), 20);
    b.setStateInformation (nullptr, 0);
    REQUIRE (b.param (P::Volume).get() == Approx (a.param (P::Volume).get()).margin (1e-3));
}

TEST_CASE ("Projeto salvo pela versao 1.0.0 abre inteiro, com o Aliasing na escala nova", "[plugin][estado][versoes]")
{
    // o que a 1.0.0 gravava: parametros, preset e tela; ainda sem Digiwaves importadas, qualidade nem Compare
    const OwnFolder folder;
    juce::Random rng (77);
    ES3Processor original;
    juce::XmlElement xml ("ES3");
    xml.setAttribute ("version", 1);
    auto* params = xml.createNewChildElement ("params");
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        original.param (i).setValueNotifyingHost (rng.nextFloat());
        params->setAttribute (juce::Identifier (juce::String (es3::spec (i).id)), juce::String (original.param (i).get(), 9));
    }
    params->setAttribute ("aliasing", 0.8);
    auto* preset = xml.createNewChildElement ("preset");
    preset->setAttribute ("name", "Baixo do projeto");
    preset->setAttribute ("category", "Baixos");
    preset->setAttribute ("factory", false);
    auto* view = xml.createNewChildElement ("ui");
    view->setAttribute ("scale", 1.5);
    view->setAttribute ("router", true);
    view->setAttribute ("rnd_group", 2);
    view->setAttribute ("rnd_amount", 0.25);
    juce::MemoryBlock state;
    juce::AudioProcessor::copyXmlToBinary (xml, state);

    ES3Processor p;
    p.setStateInformation (state.getData(), (int) state.getSize());
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        INFO (es3::spec (i).id);
        const bool cut = i == P::Flt1Cut || i == P::Flt2Cut;           // o botao muda de lugar para o corte ficar na mesma frequencia
        if (i != P::Aliasing) REQUIRE ((cut ? es3::cutFromKnob (p.param (i).get()) : p.param (i).get()) == Approx (original.param (i).get()).margin (1e-4).epsilon (1e-4));
    }
    CHECK (p.param (P::Aliasing).get() == Approx (0.5));               // 80% da escala antiga
    CHECK (p.presetInfo().name == "Baixo do projeto");
    CHECK (p.quality() == es3::Quality::Default);
    for (int o = 0; o < es3::kNumOscs; ++o) CHECK (p.digiwave (o).bank.empty());      // as ondas de antes: as nativas
    CHECK (p.uiState().scale == Approx (1.5));
    CHECK (p.uiState().routerPage);
    CHECK_FALSE (p.isEdited());
}

TEST_CASE ("Projetos com o som da 1.5.3 abrem com o corte na mesma frequencia, e o som antigo nao volta mais", "[plugin][estado][versoes]")
{
    const OwnFolder folder;
    const auto character = juce::String (es3::spec (P::RetiredCharacter).id);
    auto open = [&] (int version, std::optional<int> choice)                 // da 1.5.4 a 1.5.6 (versoes 4 e 5) o som antigo era uma opcao
    {
        juce::XmlElement xml ("ES3");
        xml.setAttribute ("version", version);
        auto fill = [&] (juce::XmlElement& e, double cut)
        {
            auto* params = e.createNewChildElement ("params");
            params->setAttribute ("flt1_cutoff", cut); params->setAttribute ("flt2_cutoff", 1.0);
            if (choice) params->setAttribute (juce::Identifier (character), *choice);
        };
        fill (xml, 0.608);
        auto* other = xml.createNewChildElement ("compare");
        other->setAttribute ("original", false);
        fill (*other, 0.5);
        juce::MemoryBlock state;
        juce::AudioProcessor::copyXmlToBinary (xml, state);
        auto p = std::make_unique<ES3Processor>();
        p->setStateInformation (state.getData(), (int) state.getSize());
        return p;
    };
    for (auto [version, choice, converted] : { std::tuple { 3, std::optional<int>(), true }, { 4, std::optional (1), true }, { 5, std::optional (1), true }, { 5, std::optional (0), false }, { 4, std::optional<int>(), false } })
    {
        INFO ("versao " << version << ", opcao " << choice.value_or (-1));
        auto p = open (version, choice);
        CHECK (p->param (P::Flt1Cut).get() == Approx (converted ? 0.4 : 0.608).margin (0.001));
        CHECK (p->param (P::Flt2Cut).get() == 1.0f);
        CHECK (p->param (P::RetiredCharacter).get() == 0.0f);
        p->compare();                                                         // o outro lado do Compare tambem
        CHECK (p->param (P::Flt1Cut).get() == Approx (converted ? es3::knobFromCut (0.5f) : 0.5f).margin (0.001));

        // salvo e aberto de novo, nada e convertido outra vez
        juce::MemoryBlock again;
        p->getStateInformation (again);
        ES3Processor q;
        q.setStateInformation (again.getData(), (int) again.getSize());
        CHECK (q.param (P::Flt1Cut).get() == Approx (p->param (P::Flt1Cut).get()).margin (1e-5));
    }

    // para o host, o parametro continua no mesmo lugar da lista, mas nao se move nem se automatiza
    ES3Processor p;
    auto& old = p.param (P::RetiredCharacter);
    CHECK_FALSE (old.isAutomatable());
    CHECK (p.param (P::VelVolume).isAutomatable());
    old.setValueNotifyingHost (1.0f);
    CHECK (old.get() == 0.0f);
    CHECK (old.getValue() == 0.0f);
}

TEST_CASE ("O mesmo projeto reaberto produz o mesmo som", "[plugin][estado]")
{
    Host a;
    a.p.param (P::Flt2Cut).setFromUi (0.41f);
    a.p.param (P::Osc2Fine).setFromUi (9.0f);
    a.p.param (P::Analog).setFromUi (0.0f);
    a.p.param (P::OscStart).setFromUi ((float) (int) es3::OscStart::Hard);
    juce::MemoryBlock state;
    a.p.getStateInformation (state);
    Host x, y;
    for (auto* h : { &x, &y }) { h->p.setStateInformation (state.getData(), (int) state.getSize()); h->p.prepareToPlay (48000.0, 256); h->on (50); }
    for (int i = 0; i < 100; ++i)
    {
        x.run(); y.run();
        for (int k = 0; k < 256; ++k) REQUIRE (x.buffer.getSample (0, k) == y.buffer.getSample (0, k));
    }
}

TEST_CASE ("O plugin responde a notas MIDI no instante certo", "[plugin][audio]")
{
    Host h (44100.0, 512);
    h.on (60, 0.8f, 100);
    h.run();
    REQUIRE (h.buffer.getMagnitude (0, 0, 100) == 0.0f);
    REQUIRE (h.buffer.getMagnitude (0, 100, 412) > 0.0f);
    h.off (60);
    h.run (200);
    REQUIRE (h.run() == 0.0f);                                         // silencio completo depois do release
}

TEST_CASE ("Taxas de amostragem e tamanhos de bloco do host", "[plugin][audio]")
{
    ES3Processor p;
    for (double fs : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        for (int block : { 1, 16, 63, 441, 1024, 4096 })
        {
            INFO (fs << " Hz, bloco " << block);
            p.setPlayConfigDetails (0, 2, fs, block);
            p.prepareToPlay (fs, block);
            juce::AudioBuffer<float> buffer (2, block);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.9f), 0);
            float peak = 0.0f;
            for (int done = 0; done < (int) (fs * 0.05) + 1; done += block)
            {
                p.processBlock (buffer, midi);
                midi.clear();
                peak = juce::jmax (peak, buffer.getMagnitude (0, block));
            }
            CHECK (peak > 0.01f);
            CHECK (peak < 4.0f);
            p.releaseResources();
        }

    // blocos menores e maiores que o anunciado, inclusive vazios
    p.setPlayConfigDetails (0, 2, 48000.0, 256);
    p.prepareToPlay (48000.0, 256);
    for (int size : { 0, 7, 256, 300, 2048, 0, 1 })
    {
        juce::AudioBuffer<float> b (2, size);
        juce::MidiBuffer m;
        if (size > 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), size - 1);
        p.processBlock (b, m);
        for (int i = 0; i < size; ++i) REQUIRE (std::isfinite (b.getSample (0, i)));
    }
}

TEST_CASE ("Entradas e saidas aceitas", "[plugin]")
{
    ES3Processor p;
    using Set = juce::AudioChannelSet;
    auto layout = [] (Set in, Set out) { juce::AudioProcessor::BusesLayout l; l.inputBuses.add (in); l.outputBuses.add (out); return l; };
    CHECK (p.checkBusesLayoutSupported (layout (Set::disabled(), Set::stereo())));
    CHECK (p.checkBusesLayoutSupported (layout (Set::stereo(), Set::stereo())));
    CHECK (p.checkBusesLayoutSupported (layout (Set::mono(), Set::stereo())));
    CHECK_FALSE (p.checkBusesLayoutSupported (layout (Set::disabled(), Set::create5point1())));
    CHECK (p.getTotalNumInputChannels() == 0);
    CHECK (p.getTotalNumOutputChannels() == 2);
    CHECK (p.acceptsMidi());
}

TEST_CASE ("Side chain: a entrada auxiliar modula o som e nunca vaza para a saida", "[plugin][audio]")
{
    ES3Processor p;
    juce::AudioProcessor::BusesLayout l;
    l.inputBuses.add (juce::AudioChannelSet::stereo());
    l.outputBuses.add (juce::AudioChannelSet::stereo());
    REQUIRE (p.setBusesLayout (l));
    p.setRateAndBufferSizeDetails (48000.0, 256);
    p.prepareToPlay (48000.0, 256);

    es3::Patch patch;
    for (int i = 0; i < es3::kNumRouters; ++i) patch[P::router (i, P::RTarget)] = 0;
    patch[P::router (0, P::RTarget)] = (float) (int) es3::Target::Amp;
    patch[P::router (0, P::RSource)] = (float) (int) es3::Source::SideCh;
    patch[P::router (0, P::RInt)] = 1.0f;
    p.setPatch (patch);

    auto level = [&] (float side, bool note)
    {
        p.reset();
        juce::AudioBuffer<float> b (2, 256);
        juce::MidiBuffer m;
        if (note) m.addEvent (juce::MidiMessage::noteOn (1, 57, 1.0f), 0);
        float rms = 0;
        for (int i = 0; i < 100; ++i)
        {
            for (int c = 0; c < 2; ++c)
                for (int k = 0; k < 256; ++k) b.setSample (c, k, side * std::sin (0.3f * (float) (i * 256 + k)));
            p.processBlock (b, m);
            m.clear();
            rms = b.getRMSLevel (0, 0, 256);
        }
        return rms;
    };
    const float quiet = level (0.0f, true), loud = level (0.9f, true);
    CHECK (level (0.9f, false) == 0.0f);
    CHECK (loud > quiet * 1.3f);
}

TEST_CASE ("Bypass silencia com transicao suave e continua acompanhando as notas", "[plugin][audio]")
{
    Host h;
    h.on (57);
    CHECK (h.run (40) > 0.01f);
    h.p.bypassParameter().setValueNotifyingHost (1.0f);
    h.run();
    float step = 0.0f;
    for (int i = 1; i < 256; ++i) step = juce::jmax (step, std::fabs (h.buffer.getSample (0, i) - h.buffer.getSample (0, i - 1)));
    CHECK (step < 0.6f);
    CHECK (h.run (4) == 0.0f);
    h.p.bypassParameter().setValueNotifyingHost (0.0f);
    CHECK (h.run (4) > 0.01f);
}

TEST_CASE ("Teclado da tela envia notas ao motor", "[plugin][midi]")
{
    Host h;
    CHECK (h.run (4) == 0.0f);
    h.p.queueMidi (0x90, 64, 100);
    CHECK (h.run (20) > 0.01f);
    CHECK (h.p.activeVoices() == 1);
    h.p.queueMidi (0x80, 64, 0);
    h.run (600);
    CHECK (h.p.activeVoices() == 0);
}

TEST_CASE ("Automacao durante a nota: sem cliques nem valores invalidos em nenhum parametro", "[plugin][automacao]")
{
    Host h (48000.0, 64);
    juce::Random rng (99);
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        INFO (es3::spec (i).id);
        h.p.setPatch (es3::Patch());
        h.on (45 + i % 24);
        h.run (4);
        for (int k = 0; k <= 20; ++k)
        {
            h.p.param (i).setValueNotifyingHost ((float) k / 20.0f);
            const float peak = h.run();
            REQUIRE (peak < 20.0f);
        }
        h.off (45 + i % 24);
        h.run (2);
    }
}

TEST_CASE ("Texto dos parametros: o que o host mostra pode ser digitado de volta", "[plugin][automacao]")
{
    ES3Processor p;
    juce::Random rng (5);
    for (int i = 0; i < es3::kNumParams; ++i)
        for (int k = 0; k < 6; ++k)
        {
            auto& q = p.param (i);
            q.setValueNotifyingHost (k == 0 ? 0.0f : (k == 1 ? 1.0f : rng.nextFloat()));
            const auto shown = q.getText (q.getValue(), 64);
            INFO (es3::spec (i).id << " = " << shown.toStdString());
            CHECK (shown.isNotEmpty());
            const float back = q.getValueForText (shown);
            CHECK (q.getText (back, 64) == shown);
        }
}

TEST_CASE ("Tempo real: o audio nao aloca nem libera memoria", "[plugin][tempo-real]")
{
    Host h (48000.0, 128);
    juce::Random rng (11);
    std::vector<juce::MidiBuffer> blocks (600);
    for (auto& m : blocks)
    {
        m.ensureSize (512);
        if (rng.nextInt (4) == 0) m.addEvent (juce::MidiMessage::noteOn (1, 30 + rng.nextInt (60), 0.2f + 0.8f * rng.nextFloat()), rng.nextInt (128));
        if (rng.nextInt (4) == 0) m.addEvent (juce::MidiMessage::noteOff (1, 30 + rng.nextInt (60)), rng.nextInt (128));
        if (rng.nextInt (6) == 0) m.addEvent (juce::MidiMessage::controllerEvent (1, rng.nextInt (120), rng.nextInt (128)), rng.nextInt (128));
        if (rng.nextInt (6) == 0) m.addEvent (juce::MidiMessage::pitchWheel (1, rng.nextInt (16384)), rng.nextInt (128));
    }
    int total = 0;
    for (int round = 0; round < 6; ++round)
    {
        if (round > 0) for (int i = 0; i < es3::kNumParams; ++i) if (i != P::Volume) h.p.param (i).setValueNotifyingHost (rng.nextFloat());
        for (int b = 0; b < 100; ++b)
        {
            auto& m = blocks[(size_t) (round * 100 + b)];
            allocations = 0;
            watching = true;
            h.p.processBlock (h.buffer, m);
            watching = false;
            total += allocations;
        }
    }
    CHECK (total == 0);
}

TEST_CASE ("Varias instancias ao mesmo tempo sao independentes", "[plugin][estabilidade]")
{
    std::vector<std::unique_ptr<Host>> hosts;
    for (int i = 0; i < 12; ++i) hosts.push_back (std::make_unique<Host> (i % 2 == 0 ? 44100.0 : 96000.0, 64 + 32 * i));
    hosts[3]->on (60);
    for (size_t i = 0; i < hosts.size(); ++i) CHECK ((hosts[i]->run (30) > 0.0f) == (i == 3));
    hosts.erase (hosts.begin() + 3);
    CHECK (hosts[3]->run (4) == 0.0f);
}

TEST_CASE ("Todos os presets de fabrica carregam e soam", "[plugin][presets]")
{
    OwnFolder own;                                                   // vazia: a lista mostra os de dentro do programa
    Host h (44100.0, 512);
    const auto& list = h.p.presets().entries();
    int factory = 0;
    for (int i = 0; i < (int) list.size(); ++i)
    {
        if (! list[(size_t) i].factory) continue;
        ++factory;
        INFO (list[(size_t) i].name.toStdString());
        REQUIRE (h.p.presets().load (i).wasOk());
        CHECK (h.p.presetInfo().name == list[(size_t) i].name);
        CHECK (h.p.presets().currentIndex() == i);
        h.p.reset();
        h.on (48); h.on (60);
        const float peak = h.run (90);
        CHECK (peak > 0.03f);
        CHECK (peak < 1.6f);
        h.off (48); h.off (60);
        h.run (4);
    }
    CHECK (factory >= 60);
}
