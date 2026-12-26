#include "PluginProcessor.h"

#include "Text.h"
#include "ui/Editor.h"

namespace
{
const char* groupName (es3::Group g)
{
    using G = es3::Group;
    switch (g)
    {
        case G::Global: return "Global";            case G::Oscillators: return "Oscillators";
        case G::Mix: return "Mix";                  case G::Filter: return "Filter";
        case G::Amp: return "Amp";                  case G::Lfo: return "LFO";
        case G::Envelope: return "Envelopes";       case G::Router: return "Router";
        case G::Vector: return "Vector Envelope";   case G::VectorPoints: return "Vector Points";
        case G::Effects: return "Effects";          case G::Midi: return "MIDI Controllers";
        case G::Advanced: return "Advanced";        case G::Macros: return "Macros";
    }
    return "Other";
}

constexpr int kStateVersion = 5;       // 1 = versao 1.0.0: escala antiga do Aliasing, so Digiwaves nativas; 2 = ate a 1.5.0: outro padrao da mistura;
                                       // 3 = ate a 1.5.3: Volume em -3 dB e o carater de som daquela versao; 4 = ate a 1.5.4: Aliasing em 50%
}

ES3Processor::ES3Processor()
    : AudioProcessor (BusesProperties().withInput ("Side Chain", juce::AudioChannelSet::stereo(), false)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    // A ordem dos parametros segue a tabela; os grupos apenas organizam a lista exibida pelo host.
    std::map<es3::Group, std::unique_ptr<juce::AudioProcessorParameterGroup>> groups;
    std::vector<es3::Group> order;
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        auto p = std::make_unique<PluginParameter> (i);
        parameters.push_back (p.get());
        auto& group = groups[p->info.group];
        if (group == nullptr)
        {
            const juce::String name (groupName (p->info.group));
            group = std::make_unique<juce::AudioProcessorParameterGroup> (name.toLowerCase().replaceCharacter (' ', '_'), name, "|");
            order.push_back (p->info.group);
        }
        group->addChild (std::move (p));
    }
    for (auto g : order) addParameterGroup (std::move (groups[g]));

    auto b = std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false);
    bypass = b.get();
    addParameter (b.release());

    for (int o = 0; o < es3::kNumOscs; ++o)
    {
        auto& p = param (es3::P::osc (o, es3::P::ODigi));
        p.describe = [this, o] (float v) { return digiwaveName (o, juce::roundToInt (v)); };
        p.understand = [this, o] (const juce::String& typed, float& v)
        {
            for (int n = 1; n <= digiwaveCount (o); ++n)
                if (digiwaveName (o, n).equalsIgnoreCase (typed)) { v = (float) n; return true; }
            return false;
        };
    }
    chosenQuality = settings->get().quality;
    for (int i : { es3::P::VelVolume, es3::P::VelPan }) param (i).setFromUi (settings->get().defaultOf (i));
    banks.publish (library->basicWaves());
    presetManager = std::make_unique<PresetManager> (*this);
    library->addChangeListener (this);
}

ES3Processor::~ES3Processor() { library->removeChangeListener (this); }

// ==================================================================== audio
bool ES3Processor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto side = layout.getChannelSet (true, 0);
    return layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (side.isDisabled() || side == juce::AudioChannelSet::mono() || side == juce::AudioChannelSet::stereo());
}

// Ondas importadas e qualidade escolhidas na interface. "HQ ao exportar" so age quando o host avisa que nao esta em tempo real.
void ES3Processor::prepareEngine (const BankHandover::Block& block)
{
    for (int o = 0; o < es3::kNumOscs; ++o) engine.setBank (o, block.bank (o));
    engine.setBasicWaves (block.basic());
    engine.setQuality (isNonRealtime() && settings->hqOffline() ? es3::Quality::HQ : chosenQuality.load (std::memory_order_relaxed));
}

void ES3Processor::prepareToPlay (double sampleRate, int maximumBlockSize)
{
    const BankHandover::Block scope (banks);
    prepareEngine (scope);
    engine.setPatch (getPatch());
    engine.prepare (sampleRate);
    sideChain.setSize (2, juce::jmax (1, maximumBlockSize));
    fadeStep = (float) (1.0 / (0.005 * sampleRate));
    outputGain = bypass->get() ? 0.0f : 1.0f;
    load.store (0.0f, std::memory_order_relaxed);
}

void ES3Processor::reset()
{
    const BankHandover::Block scope (banks);
    prepareEngine (scope);
    engine.reset();
}

void ES3Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const auto started = juce::Time::getHighResolutionTicks();
    const BankHandover::Block scope (banks);
    prepareEngine (scope);

    if (! loadingPatch.load (std::memory_order_acquire))
        engine.setPatch (getPatch());

    if (auto* playHead = getPlayHead())
        if (const auto info = playHead->getPosition())
            if (const auto bpm = info->getBpm())
                engine.setTempo (*bpm);

    const int total = buffer.getNumSamples();

    // a entrada auxiliar ocupa os mesmos canais da saida: copia antes de escrever
    const float* side[2] { nullptr, nullptr };
    if (const auto input = getBusBuffer (buffer, true, 0); input.getNumChannels() > 0 && total <= sideChain.getNumSamples() && sideChainWanted())
        for (int c = 0; c < 2; ++c)
        {
            sideChain.copyFrom (c, 0, input, juce::jmin (c, input.getNumChannels() - 1), 0, total);
            side[c] = sideChain.getReadPointer (c);
        }

    uiMidiFifo.read (uiMidiFifo.getNumReady()).forEach ([this] (int i) { handleMidi (uiMidi[(size_t) i].data(), 3); });

    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0);
    int position = 0;
    auto renderTo = [&] (int end)
    {
        engine.render (left + position, right + position, end - position,
                       side[0] != nullptr ? side[0] + position : nullptr, side[1] != nullptr ? side[1] + position : nullptr);
        position = end;
    };
    for (const auto meta : midi)
    {
        renderTo (juce::jlimit (position, total, meta.samplePosition));
        handleMidi (meta.data, meta.numBytes);
    }
    renderTo (total);
    midi.clear();
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, total);

    const float goal = bypass->get() ? 0.0f : 1.0f;
    if (outputGain != goal || goal < 1.0f)
        for (int i = 0; i < total; ++i)
        {
            outputGain = goal > outputGain ? juce::jmin (goal, outputGain + fadeStep) : juce::jmax (goal, outputGain - fadeStep);
            left[i] *= outputGain;
            right[i] *= outputGain;
        }

    if (const double seconds = total / getSampleRate(); total > 0 && seconds > 0.0)          // media de cerca de meio segundo
    {
        const double used = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - started) / seconds;
        const float before = load.load (std::memory_order_relaxed);
        load.store (before + (float) (juce::jmin (1.0, 2.0 * seconds) * (juce::jmin (used, 9.99) - before)), std::memory_order_relaxed);
    }
}

void ES3Processor::queueMidi (juce::uint8 status, juce::uint8 data1, juce::uint8 data2)
{
    uiMidiFifo.write (1).forEach ([&] (int i) { uiMidi[(size_t) i] = { status, data1, data2 }; });
}

// Le os bytes diretamente: criar um juce::MidiMessage poderia alocar memoria para mensagens longas.
void ES3Processor::handleMidi (const juce::uint8* d, int size)
{
    if (size < 2) return;
    const int a = d[1] & 0x7f, b = size > 2 ? d[2] & 0x7f : 0;
    switch (d[0] & 0xf0)
    {
        case 0x80: engine.noteOff (a); break;
        case 0x90: if (b > 0) engine.noteOn (a, (float) b / 127.0f); else engine.noteOff (a); break;
        case 0xa0: engine.polyPressure (a, (float) b / 127.0f); break;
        case 0xb0: engine.controller (a, b); break;
        case 0xd0: engine.channelPressure ((float) a / 127.0f); break;
        case 0xe0:
        {
            const int value = (a | (b << 7)) - 8192;
            engine.pitchBend (value >= 0 ? (float) value / 8191.0f : (float) value / 8192.0f);
            break;
        }
        default: break;
    }
}

// ==================================================================== interface
juce::AudioProcessorEditor* ES3Processor::createEditor() { return new ES3Editor (*this); }

ES3Processor::PresetInfo ES3Processor::presetInfo() const      { const juce::ScopedLock l (infoLock); return currentPreset; }
void ES3Processor::setPresetInfo (PresetInfo p)
{
    const juce::ScopedLock l (infoLock);
    currentPreset = std::move (p);
}
ES3Processor::UiState ES3Processor::uiState() const            { const juce::ScopedLock l (infoLock); return ui; }
void ES3Processor::setUiState (UiState s)                      { const juce::ScopedLock l (infoLock); ui = s; }

es3::Synth ES3Processor::PresetInfo::face() const
{
    const auto s = es3::synthFromKey ((ui.isNotEmpty() ? ui : origin).toStdString());
    return es3::isFamily (s) ? s : es3::Synth::Es3;
}

es3::Synth ES3Processor::faceInUse() const
{
    const juce::ScopedLock l (infoLock);
    return ui.panel == PanelChoice::Own ? currentPreset.face() : ui.panel == PanelChoice::Chosen ? ui.face : es3::Synth::Es3;
}

void ES3Processor::setPanelChoice (PanelChoice c, es3::Synth face)
{
    const juce::ScopedLock l (infoLock);
    ui.panel = c;
    ui.face = face;
}

void ES3Processor::chooseFace (es3::Synth s) { setPanelChoice (es3::isFamily (s) ? PanelChoice::Chosen : PanelChoice::Es3, es3::isFamily (s) ? s : es3::Synth::Es3); }

// ==================================================================== parametros
es3::Patch ES3Processor::getPatch() const
{
    es3::Patch p;
    for (int i = 0; i < es3::kNumParams; ++i) p[i] = parameters[(size_t) i]->get();
    return p;
}

void ES3Processor::setPatch (const es3::Patch& p)
{
    loadingPatch.store (true, std::memory_order_release);
    for (int i = 0; i < es3::kNumParams; ++i) parameters[(size_t) i]->setFromUi (p[i]);
    loadingPatch.store (false, std::memory_order_release);
}

void ES3Processor::setSound (const es3::Patch& p, const Waves& waves)
{
    auto q = p;
    {
        const juce::ScopedLock l (waveLock);
        for (int o = 0; o < es3::kNumOscs; ++o)
            q[es3::P::osc (o, es3::P::ODigi)] = (float) assignDigiwave (o, waves[(size_t) o], p.i (es3::P::osc (o, es3::P::ODigi)));
    }
    setPatch (q);
}

void ES3Processor::setQuality (es3::Quality q)
{
    if (chosenQuality.exchange (q) == q) return;
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));      // o projeto tem algo novo a salvar
}

void ES3Processor::setSideChainWanted (bool b)
{
    if (listenToSideChain.exchange (b) != b) updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

// ==================================================================== Digiwaves
int ES3Processor::assignDigiwave (int osc, const es3::DigiwaveRef& ref, int number)
{
    auto& slot = slots[(size_t) osc];
    slot = { ref, juce::jlimit (1, es3::kNumDigiwaves, number), false };
    BankHandover::Bank tables;
    if (ref.bank.empty())
    {
        const auto& names = es3::digiwaveNames();
        for (int i = 0; i < es3::kNumDigiwaves; ++i) if (names[(size_t) i] == ref.wave) slot.number = i + 1;
        tables = library->nativeTables();
    }
    else if (auto found = library->find (ref); found.tables != nullptr)
    {
        tables = std::move (found.tables);
        slot.number = juce::jlimit (0, tables->count() - 1, found.index) + 1;
    }
    else
    {
        // ondas do ES2 tem uma substituta nativa; no lugar das outras toca uma senoide, a primeira onda nativa
        slot.missing = true;
        slot.number = ref.bank == es3::kEs2Bank ? es3::nativeForEs2 (es3::es2DigiwaveNumber (ref.wave)) + 1 : 1;
    }
    banks.publish (osc, std::move (tables));
    return slot.number;
}

// O nome acompanha o parametro: arrastar ou automatizar troca de onda dentro do banco em uso.
es3::DigiwaveRef ES3Processor::digiwaveNow (int osc) const
{
    const auto& slot = slots[(size_t) osc];
    const int number = juce::jmax (1, juce::roundToInt (param (es3::P::osc (osc, es3::P::ODigi)).get()));
    if (const auto& tables = banks.owner (osc); tables != nullptr) return { slot.ref.bank, tables->name (juce::jmin (number, tables->count()) - 1) };
    if (slot.missing && number == slot.number) return slot.ref;                  // ninguem mexeu: continua esperando a onda original
    return { {}, es3::digiwaveNames()[(size_t) juce::jmin (number, es3::kNumDigiwaves) - 1] };
}

es3::DigiwaveRef ES3Processor::digiwave (int osc) const { const juce::ScopedLock l (waveLock); return digiwaveNow (osc); }

bool ES3Processor::digiwaveMissing (int osc) const
{
    const juce::ScopedLock l (waveLock);
    const auto& slot = slots[(size_t) osc];
    return slot.missing && slot.number == juce::roundToInt (param (es3::P::osc (osc, es3::P::ODigi)).get());
}

int ES3Processor::digiwaveCount (int osc) const
{
    const juce::ScopedLock l (waveLock);
    const auto& tables = banks.owner (osc);
    return tables != nullptr ? tables->count() : es3::kNumDigiwaves;
}

juce::String ES3Processor::digiwaveName (int osc, int number) const
{
    const juce::ScopedLock l (waveLock);
    const auto& tables = banks.owner (osc);
    if (tables != nullptr) return utf8 (tables->name (juce::jlimit (1, tables->count(), number) - 1));
    if (const auto& slot = slots[(size_t) osc]; slot.missing && slot.number == number) return utf8 (slot.ref.wave);
    return utf8 (es3::digiwaveNames()[(size_t) juce::jlimit (1, es3::kNumDigiwaves, number) - 1]);
}

void ES3Processor::setDigiwave (int osc, const es3::DigiwaveRef& ref)
{
    auto& p = param (es3::P::osc (osc, es3::P::ODigi));
    int number = 1;
    {
        const juce::ScopedLock l (waveLock);
        number = assignDigiwave (osc, ref, juce::roundToInt (p.get()));
    }
    p.beginChangeGesture();
    p.setFromUi ((float) number);
    p.endChangeGesture();
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withParameterInfoChanged (true).withNonParameterStateChanged (true));
}

ES3Processor::Waves ES3Processor::withDefaultBank (const es3::Patch& p, Waves waves)
{
    if (library->hasEs2())
        for (int o = 0; o < es3::kNumOscs; ++o)
            if (auto& w = waves[(size_t) o]; p.i (es3::P::osc (o, es3::P::OWave)) != (int) es3::Osc23Shape::Digi && w.bank.empty() && p.i (es3::P::osc (o, es3::P::ODigi)) == 1)
                w = { es3::kEs2Bank, es3::es2DigiwaveNames()[0] };
    return waves;
}

void ES3Processor::updateDigiwaves()
{
    {
        const juce::ScopedLock l (waveLock);
        banks.publish (library->basicWaves());
    }
    const auto patch = getPatch();
    Waves waves;
    for (int o = 0; o < es3::kNumOscs; ++o) waves[(size_t) o] = digiwave (o);
    waves = withDefaultBank (patch, waves);
    for (int o = 0; o < es3::kNumOscs; ++o)
    {
        int number = 1;
        {
            const juce::ScopedLock l (waveLock);
            number = assignDigiwave (o, waves[(size_t) o], patch.i (es3::P::osc (o, es3::P::ODigi)));
            banks.collect();
        }
        param (es3::P::osc (o, es3::P::ODigi)).setFromUi ((float) number);
    }
    // o preset original passa pela mesma troca: importar ondas nao conta como edicao
    const juce::ScopedLock l (waveLock);
    loaded.waves = withDefaultBank (loaded.patch, loaded.waves);
    if (other != nullptr) other->waves = withDefaultBank (other->patch, other->waves);
}

// ==================================================================== Compare
ES3Processor::Sound ES3Processor::soundNow() const
{
    Sound s { getPatch(), {} };
    for (int o = 0; o < es3::kNumOscs; ++o) s.waves[(size_t) o] = digiwave (o);
    return s;
}

// O numero da Digiwave depende do que esta importado; o que identifica a onda e o nome.
bool ES3Processor::differ (const Sound& a, const Sound& b)
{
    for (int i = 0; i < es3::kNumParams; ++i)
        if (a.patch[i] != b.patch[i] && i != es3::P::Osc1Digi && i != es3::P::Osc2Digi && i != es3::P::Osc3Digi) return true;
    return a.waves != b.waves;
}

bool ES3Processor::isEdited() const { const juce::ScopedLock l (waveLock); return differ (soundNow(), loaded); }

void ES3Processor::markAsLoaded()
{
    const juce::ScopedLock l (waveLock);
    loaded = soundNow();
    other.reset();
    comparing = false;
}

void ES3Processor::compare()
{
    Sound next;
    {
        const juce::ScopedLock l (waveLock);
        const auto heard = soundNow();
        if (other == nullptr && ! differ (heard, loaded)) return;
        next = other != nullptr ? *other : loaded;
        const bool untouched = comparing && ! differ (heard, loaded);          // o original intacto nao precisa ser guardado de novo
        other = untouched ? nullptr : std::make_unique<Sound> (heard);
        comparing = ! comparing;
    }
    setSound (next.patch, next.waves);
}

// ==================================================================== desfazer e refazer
ES3Processor::Step ES3Processor::stepNow (const juce::String& what) const
{
    Step s;
    {
        const juce::ScopedLock l (waveLock);
        s.sound = soundNow();
        s.loaded = loaded;
        if (other != nullptr) s.other = std::make_shared<const Sound> (*other);
        s.comparing = comparing;
    }
    s.info = presetInfo();
    const auto view = uiState();
    s.panel = view.panel;
    s.face = view.face;
    s.what = what;
    return s;
}

void ES3Processor::restore (const Step& s)
{
    setSound (s.sound.patch, s.sound.waves);
    if (const auto now = presetInfo(); s.info.name != now.name || s.info.location != now.location) setPanelChoice (s.panel, s.face);
    setPresetInfo (s.info);
    const juce::ScopedLock l (waveLock);
    loaded = s.loaded;
    other = s.other != nullptr ? std::make_unique<Sound> (*s.other) : nullptr;
    comparing = s.comparing;
}

int ES3Processor::nextUndo() const
{
    const auto now = soundNow();
    const auto info = presetInfo();
    for (int i = (int) undoSteps.size(); --i >= 0;)
        if (const auto& s = undoSteps[(size_t) i]; differ (s.sound, now) || s.info.name != info.name || s.info.location != info.location) return i;
    return -1;
}

void ES3Processor::aboutToChange (const juce::String& what, int joinWith)
{
    if (groupDepth > 0) return;
    const auto time = juce::Time::getMillisecondCounter();
    const bool same = joinWith >= 0 && joinWith == joined && time - joinedAt < 900 && ! undoSteps.empty();
    joined = joinWith;
    joinedAt = time;
    if (same) return;
    undoSteps.resize ((size_t) (nextUndo() + 1));              // gestos que nao mudaram nada
    if (canRedo()) redoInDoubt = true; else redoSteps.clear();
    undoSteps.push_back (stepNow (what));
    if (undoSteps.size() > 200) undoSteps.erase (undoSteps.begin());
}

bool ES3Processor::canRedo() const
{
    return ! redoSteps.empty() && (! redoInDoubt || (! undoSteps.empty() && ! differ (undoSteps.back().sound, soundNow())));
}

juce::String ES3Processor::undoName() const { const int i = nextUndo(); return i >= 0 ? undoSteps[(size_t) i].what : juce::String(); }

void ES3Processor::undo()
{
    const int i = nextUndo();
    if (i < 0) return;
    if (! canRedo()) redoSteps.clear();
    const auto step = undoSteps[(size_t) i];
    undoSteps.resize ((size_t) i);
    redoSteps.push_back (stepNow (step.what));
    redoInDoubt = false;
    joined = -1;
    restore (step);
}

void ES3Processor::redo()
{
    if (! canRedo()) return;
    const auto step = redoSteps.back();
    redoSteps.pop_back();
    undoSteps.resize ((size_t) (nextUndo() + 1));
    undoSteps.push_back (stepNow (step.what));
    redoInDoubt = false;
    joined = -1;
    restore (step);
}

// ==================================================================== estado
void ES3Processor::write (juce::XmlElement& xml, const Sound& s)
{
    auto* params = xml.createNewChildElement ("params");
    for (int i = 0; i < es3::kNumParams; ++i) params->setAttribute (juce::Identifier (juce::String (es3::spec (i).id)), juce::String (s.patch[i], 9));
    for (int o = 0; o < es3::kNumOscs; ++o)
    {
        auto* e = xml.createNewChildElement ("digiwave");
        e->setAttribute ("osc", o + 1);
        e->setAttribute ("bank", utf8 (s.waves[(size_t) o].bank));
        e->setAttribute ("name", utf8 (s.waves[(size_t) o].wave));
    }
}

ES3Processor::Sound ES3Processor::read (const juce::XmlElement& xml, int version)
{
    Sound s;        // parametros ausentes no projeto salvo ficam no valor padrao (o da epoca dele)
    if (version < 3) s.patch.useOldMix();
    if (version < 4) s.patch.useOldVolume();
    if (version < 5) s.patch.useOldAliasing();
    if (const auto* params = xml.getChildByName ("params"))
        for (int i = 0; i < es3::kNumParams; ++i)
            if (params->hasAttribute (juce::String (es3::spec (i).id)))
                s.patch[i] = es3::constrain (es3::spec (i), (float) params->getDoubleAttribute (juce::String (es3::spec (i).id)));
    if (version < 2) s.patch[es3::P::Aliasing] = es3::aliasingFromVersion1 (s.patch[es3::P::Aliasing]);
    // o som da 1.5.3, que da 1.5.4 a 1.5.6 era uma opcao, tinha outra escala no botao Cut
    const auto* params = xml.getChildByName ("params");
    if (version < 4 || (params != nullptr && params->getDoubleAttribute (juce::String (es3::spec (es3::P::RetiredCharacter).id)) >= 0.5)) s.patch.convertOldCut();
    for (const auto* e : xml.getChildWithTagNameIterator ("digiwave"))
        if (const int o = e->getIntAttribute ("osc") - 1; juce::isPositiveAndBelow (o, es3::kNumOscs))
            s.waves[(size_t) o] = { e->getStringAttribute ("bank").toStdString(), e->getStringAttribute ("name").toStdString() };
    return s;
}

void ES3Processor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::XmlElement xml ("ES3");
    xml.setAttribute ("version", kStateVersion);
    xml.setAttribute ("quality", (int) quality());
    xml.setAttribute ("side_chain", sideChainWanted());
    {
        const juce::ScopedLock l (waveLock);
        write (xml, soundNow());
        if (other != nullptr)
        {
            auto* second = xml.createNewChildElement ("compare");
            second->setAttribute ("original", comparing);
            write (*second, *other);
        }
    }

    const auto preset = presetInfo();
    auto* p = xml.createNewChildElement ("preset");
    p->setAttribute ("name", preset.name);
    p->setAttribute ("category", preset.category);
    p->setAttribute ("factory", preset.factory);
    p->setAttribute ("author", preset.author);
    p->setAttribute ("comment", preset.comment);
    p->setAttribute ("location", preset.location);
    p->setAttribute ("origin", preset.origin);
    p->setAttribute ("ui", preset.ui);
    for (const auto& [key, value] : preset.unknown)
    {
        auto* e = p->createNewChildElement ("extra");
        e->setAttribute ("key", juce::String (key));
        e->setAttribute ("value", juce::String (value));
    }

    const auto view = uiState();
    auto* u = xml.createNewChildElement ("ui");
    u->setAttribute ("scale", view.scale);
    u->setAttribute ("router", view.routerPage);
    u->setAttribute ("rnd_group", view.rndGroup);
    u->setAttribute ("rnd_amount", view.rndAmount);
    u->setAttribute ("midi_strip", view.midiStrip);
    u->setAttribute ("macro_only", view.macroOnly);
    u->setAttribute ("panel", (int) view.panel);
    u->setAttribute ("face", es3::synthInfo (view.face).key);
    copyXmlToBinary (xml, dest);
}

void ES3Processor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("ES3")) return;
    const int version = xml->getIntAttribute ("version", 1);

    PresetInfo preset;
    if (const auto* e = xml->getChildByName ("preset"))
    {
        preset.name = e->getStringAttribute ("name");
        preset.category = e->getStringAttribute ("category");
        preset.factory = e->getBoolAttribute ("factory");
        preset.author = e->getStringAttribute ("author");
        preset.comment = e->getStringAttribute ("comment");
        preset.origin = e->getStringAttribute ("origin");
        preset.ui = e->getStringAttribute ("ui");
        preset.location = e->getStringAttribute ("location", preset.factory ? preset.name : juce::String());
        for (const auto* extra : e->getChildWithTagNameIterator ("extra"))
            preset.unknown.emplace_back (extra->getStringAttribute ("key").toStdString(), extra->getStringAttribute ("value").toStdString());
    }
    setPresetInfo (std::move (preset));
    const auto sound = read (*xml, version);
    setSound (sound.patch, sound.waves);
    forgetHistory();
    chosenQuality = (es3::Quality) juce::jlimit (0, 2, xml->getIntAttribute ("quality", (int) es3::Quality::Default));
    listenToSideChain = xml->getBoolAttribute ("side_chain", true);
    markAsLoaded();
    if (const auto* second = xml->getChildByName ("compare"))
    {
        const juce::ScopedLock l (waveLock);
        other = std::make_unique<Sound> (read (*second, version));
        comparing = second->getBoolAttribute ("original");
        if (! comparing) loaded = *other;
    }

    if (const auto* u = xml->getChildByName ("ui"))
    {
        const UiState d;
        const auto face = es3::synthFromKey (u->getStringAttribute ("face").toStdString());
        auto panel = (PanelChoice) juce::jlimit (0, 3, u->getIntAttribute ("panel"));
        if (panel == PanelChoice::Chosen && ! es3::isFamily (face)) panel = PanelChoice::Es3;
        // ate a 1.5.6, sem acompanhar os presets, a UI a mostra era a do ES3
        if (! u->hasAttribute ("face") && panel == PanelChoice::Own && ! settings->get().followSynth) panel = PanelChoice::Es3;
        setUiState ({ juce::jlimit (0.0f, 4.0f, (float) u->getDoubleAttribute ("scale", d.scale)), u->getBoolAttribute ("router", d.routerPage),
                      u->getIntAttribute ("rnd_group", d.rndGroup), juce::jlimit (0.0f, 1.0f, (float) u->getDoubleAttribute ("rnd_amount", d.rndAmount)),
                      u->getBoolAttribute ("midi_strip", d.midiStrip), u->getBoolAttribute ("macro_only", d.macroOnly),
                      panel, es3::isFamily (face) ? face : es3::Synth::Es3 });
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ES3Processor(); }
