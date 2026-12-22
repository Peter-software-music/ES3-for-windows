#include "PluginProcessor.h"

#include "ES3Assets.h"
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
        case G::Advanced: return "Advanced";
    }
    return "Other";
}

constexpr int kStateVersion = 1;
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

    presetManager = std::make_unique<PresetManager> (*this);

    if (juce::JUCEApplicationBase::isStandaloneApp())       // janela de audio e MIDI do programa independente em portugues
        juce::LocalisedStrings::setCurrentMappings (new juce::LocalisedStrings (juce::String::fromUTF8 (ES3Assets::portugues_txt, ES3Assets::portugues_txtSize), false));
}

// ==================================================================== audio
bool ES3Processor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto side = layout.getChannelSet (true, 0);
    return layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (side.isDisabled() || side == juce::AudioChannelSet::mono() || side == juce::AudioChannelSet::stereo());
}

void ES3Processor::prepareToPlay (double sampleRate, int maximumBlockSize)
{
    engine.setPatch (getPatch());
    engine.prepare (sampleRate);
    sideChain.setSize (2, juce::jmax (1, maximumBlockSize));
    fadeStep = (float) (1.0 / (0.005 * sampleRate));
    outputGain = bypass->get() ? 0.0f : 1.0f;
}

void ES3Processor::reset() { engine.reset(); }

void ES3Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    if (! loadingPatch.load (std::memory_order_acquire))
        engine.setPatch (getPatch());

    if (auto* playHead = getPlayHead())
        if (const auto info = playHead->getPosition())
            if (const auto bpm = info->getBpm())
                engine.setTempo (*bpm);

    const int total = buffer.getNumSamples();

    // a entrada auxiliar ocupa os mesmos canais da saida: copia antes de escrever
    const float* side[2] { nullptr, nullptr };
    if (const auto input = getBusBuffer (buffer, true, 0); input.getNumChannels() > 0 && total <= sideChain.getNumSamples())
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
void ES3Processor::setPresetInfo (PresetInfo p)                { const juce::ScopedLock l (infoLock); currentPreset = std::move (p); }
ES3Processor::UiState ES3Processor::uiState() const            { const juce::ScopedLock l (infoLock); return ui; }
void ES3Processor::setUiState (UiState s)                      { const juce::ScopedLock l (infoLock); ui = s; }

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

// ==================================================================== estado
void ES3Processor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::XmlElement xml ("ES3");
    xml.setAttribute ("version", kStateVersion);
    auto* params = xml.createNewChildElement ("params");
    for (auto* p : parameters)
        params->setAttribute (juce::Identifier (juce::String (p->info.id)), juce::String (p->get(), 9));

    const auto preset = presetInfo();
    auto* p = xml.createNewChildElement ("preset");
    p->setAttribute ("name", preset.name);
    p->setAttribute ("category", preset.category);
    p->setAttribute ("factory", preset.factory);
    p->setAttribute ("author", preset.author);
    p->setAttribute ("comment", preset.comment);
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
    copyXmlToBinary (xml, dest);
}

void ES3Processor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("ES3")) return;

    es3::Patch p;   // parametros ausentes no projeto salvo ficam no valor padrao
    if (const auto* params = xml->getChildByName ("params"))
        for (int i = 0; i < es3::kNumParams; ++i)
            if (params->hasAttribute (juce::String (es3::spec (i).id)))
                p[i] = es3::constrain (es3::spec (i), (float) params->getDoubleAttribute (juce::String (es3::spec (i).id)));
    setPatch (p);

    PresetInfo preset;
    if (const auto* e = xml->getChildByName ("preset"))
    {
        preset.name = e->getStringAttribute ("name");
        preset.category = e->getStringAttribute ("category");
        preset.factory = e->getBoolAttribute ("factory");
        preset.author = e->getStringAttribute ("author");
        preset.comment = e->getStringAttribute ("comment");
        for (const auto* extra : e->getChildWithTagNameIterator ("extra"))
            preset.unknown.emplace_back (extra->getStringAttribute ("key").toStdString(), extra->getStringAttribute ("value").toStdString());
    }
    setPresetInfo (std::move (preset));

    if (const auto* u = xml->getChildByName ("ui"))
    {
        const UiState d;
        setUiState ({ juce::jlimit (0.0f, 4.0f, (float) u->getDoubleAttribute ("scale", d.scale)), u->getBoolAttribute ("router", d.routerPage),
                      u->getIntAttribute ("rnd_group", d.rndGroup), juce::jlimit (0.0f, 1.0f, (float) u->getDoubleAttribute ("rnd_amount", d.rndAmount)) });
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ES3Processor(); }
