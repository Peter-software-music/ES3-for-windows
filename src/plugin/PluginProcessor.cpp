#include "PluginProcessor.h"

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
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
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
}

// ==================================================================== audio
bool ES3Processor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    return layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ES3Processor::prepareToPlay (double sampleRate, int)
{
    engine.setPatch (getPatch());
    engine.prepare (sampleRate);
}

void ES3Processor::reset() { engine.reset(); }

void ES3Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    if (! loadingPatch.load (std::memory_order_acquire))
        engine.setPatch (getPatch());

    const int total = buffer.getNumSamples();
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0);

    int position = 0;
    for (const auto meta : midi)
    {
        const int offset = juce::jlimit (position, total, meta.samplePosition);
        engine.render (left + position, right + position, offset - position);
        position = offset;

        const auto m = meta.getMessage();
        if (m.isNoteOn())            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())      engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allSoundOff();
    }
    engine.render (left + position, right + position, total - position);
    midi.clear();
}

// ==================================================================== interface
juce::AudioProcessorEditor* ES3Processor::createEditor() { return new juce::GenericAudioProcessorEditor (*this); }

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
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ES3Processor(); }
