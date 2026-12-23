#include "AudioModes.h"

#include "plugin/Text.h"

namespace standalone
{

namespace
{
constexpr int kRates[] = { 22050, 32000, 44100, 48000, 88200, 96000, 176400, 192000 };
constexpr int kAhead[] = { 1024, 1536, 2048, 3072, 4096, 6144, 8192 };
constexpr int kUsual[] = { 16, 32, 48, 64, 96, 128, 160, 192, 256, 320, 384, 480, 512, 640, 768, 1024, 1536, 2048, 3072, 4096, 6144, 8192 };

template <typename Values, typename T>
bool contains (const Values& values, T wanted) { return std::find (std::begin (values), std::end (values), wanted) != std::end (values); }
}

std::function<juce::Array<juce::MidiDeviceInfo>()>& keyboardSource() { static std::function<juce::Array<juce::MidiDeviceInfo>()> f; return f; }
juce::Array<juce::MidiDeviceInfo> keyboards() { return keyboardSource() ? keyboardSource()() : juce::MidiInput::getAvailableDevices(); }

// ==================================================================== o som preparado com antecedencia
RoomyDevice::RoomyDevice (std::unique_ptr<juce::AudioIODevice> d)
    : AudioIODevice (d->getName(), d->getTypeName()), Thread ("ES3 audio"), inner (std::move (d))
{
    if (const auto own = inner->getAvailableSampleRates(); ! own.isEmpty()) natural = own.contains (48000.0) ? 48000.0 : own.getFirst();
}

juce::Array<double> RoomyDevice::getAvailableSampleRates()
{
    auto all = inner->getAvailableSampleRates();
    for (int r : kRates) if (! all.contains ((double) r)) all.add ((double) r);
    all.sort();
    return all;
}

juce::Array<int> RoomyDevice::getAvailableBufferSizes()
{
    auto all = inner->getAvailableBufferSizes();
    if (all.isEmpty()) return all;
    all.sort();
    const int largest = all.getLast(), smallest = all.getFirst();
    for (int s : kAhead) if (s > largest && s >= 2 * smallest) all.add (s);
    return all;
}

double RoomyDevice::getCurrentSampleRate()
{
    const auto now = inner->getCurrentSampleRate();
    return now > 0.0 ? now : natural;                       // antes de abrir: assim o padrao e a taxa do Windows, sem conversao
}

String RoomyDevice::open (const juce::BigInteger& ins, const juce::BigInteger& outs, double rate, int size)
{
    stop();
    auto own = inner->getAvailableBufferSizes();
    own.sort();
    ahead = ! own.isEmpty() && size > own.getLast() ? size : 0;
    return inner->open (ins, outs, rate, ahead > 0 ? inner->getDefaultBufferSize() : size);
}

void RoomyDevice::start (juce::AudioIODeviceCallback* callback)
{
    if (callback == nullptr) return;
    client = callback;
    inner->start (this);
}

void RoomyDevice::stop()
{
    inner->stop();
    stopThread (4000);
}

void RoomyDevice::audioDeviceAboutToStart (juce::AudioIODevice*)
{
    stopThread (4000);
    missed = 0;
    if (ahead > 0)
    {
        const int channels = juce::jmax (1, inner->getActiveOutputChannels().countNumberOfSetBits());
        block = juce::jlimit (1, ahead, inner->getCurrentBufferSizeSamples());
        ring.setSize (channels, ahead + 1);
        scratch.setSize (channels, block);
        fifo.setTotalSize (ahead + 1);
        primed = false;
    }
    client->audioDeviceAboutToStart (this);
    if (ahead > 0) startThread (Priority::highest);
}

void RoomyDevice::audioDeviceStopped()
{
    stopThread (4000);
    if (client != nullptr) client->audioDeviceStopped();
}

void RoomyDevice::run()
{
    const juce::AudioIODeviceCallbackContext context;
    while (! threadShouldExit())
    {
        for (int room = fifo.getFreeSpace(); room > 0 && ! threadShouldExit(); room = fifo.getFreeSpace())
        {
            const int n = juce::jmin (room, block);
            scratch.clear();
            client->audioDeviceIOCallbackWithContext (nullptr, 0, scratch.getArrayOfWritePointers(), scratch.getNumChannels(), n, context);
            const auto spot = fifo.write (n);
            for (int c = 0; c < ring.getNumChannels(); ++c)
            {
                ring.copyFrom (c, spot.startIndex1, scratch, c, 0, spot.blockSize1);
                ring.copyFrom (c, spot.startIndex2, scratch, c, spot.blockSize1, spot.blockSize2);
            }
        }
        primed = true;
        wait (100);                                         // a placa chama quando gastar um bloco
    }
}

void RoomyDevice::audioDeviceIOCallbackWithContext (const float* const* ins, int numIns, float* const* outs, int numOuts, int n, const juce::AudioIODeviceCallbackContext& context)
{
    if (ahead == 0) { client->audioDeviceIOCallbackWithContext (ins, numIns, outs, numOuts, n, context); return; }
    int done = 0;
    if (primed)
    {
        const auto spot = fifo.read (n);
        for (int c = 0; c < numOuts; ++c)
            if (outs[c] != nullptr && c < ring.getNumChannels())
            {
                juce::FloatVectorOperations::copy (outs[c], ring.getReadPointer (c, spot.startIndex1), spot.blockSize1);
                juce::FloatVectorOperations::copy (outs[c] + spot.blockSize1, ring.getReadPointer (c, spot.startIndex2), spot.blockSize2);
            }
        done = spot.blockSize1 + spot.blockSize2;
        if (done < n) ++missed;
    }
    for (int c = 0; c < numOuts; ++c)
        if (outs[c] != nullptr) juce::FloatVectorOperations::clear (outs[c] + (c < ring.getNumChannels() ? done : 0), n - (c < ring.getNumChannels() ? done : 0));
    notify();
}

// ====================================================================
RoomyType::RoomyType (std::unique_ptr<juce::AudioIODeviceType> t) : AudioIODeviceType (t->getTypeName()), inner (std::move (t)) { inner->addListener (this); }

int RoomyType::getIndexOfDevice (juce::AudioIODevice* d, bool input) const
{
    auto* roomy = dynamic_cast<RoomyDevice*> (d);
    return inner->getIndexOfDevice (roomy != nullptr ? &roomy->device() : d, input);
}

juce::AudioIODevice* RoomyType::createDevice (const String& output, const String& input)
{
    std::unique_ptr<juce::AudioIODevice> d (inner->createDevice (output, input));
    return d != nullptr ? new RoomyDevice (std::move (d)) : nullptr;
}

void Devices::createAudioDeviceTypes (juce::OwnedArray<juce::AudioIODeviceType>& list)
{
    addTypes (list);
    for (int i = 0; i < list.size(); ++i)
        if (list[i]->getTypeName() == kShared)
        {
            std::unique_ptr<juce::AudioIODeviceType> plain (list.removeAndReturn (i));
            list.insert (i, new RoomyType (std::move (plain)));
            break;
        }
}

// ==================================================================== escolhas
juce::AudioIODeviceType* Choices::find (const String& type)
{
    for (auto* t : manager.getAvailableDeviceTypes()) if (t->getTypeName() == type) return t;
    return nullptr;
}

juce::StringArray Choices::types()
{
    juce::StringArray all;
    for (auto* t : manager.getAvailableDeviceTypes()) all.add (t->getTypeName());
    return all;
}

juce::StringArray Choices::outputs()
{
    auto* t = find (manager.getCurrentAudioDeviceType());
    return t != nullptr ? t->getDeviceNames (false) : juce::StringArray();
}

// O que um modo que nao esta em uso oferece nesta mesma saida.
const Choices::Offer& Choices::offer (const String& type)
{
    const auto output = manager.getAudioDeviceSetup().outputDeviceName;
    for (const auto& o : known) if (o.type == type && o.output == output) return o;
    Offer fresh { type, output, {}, {} };
    if (auto* t = find (type); t != nullptr && output.isNotEmpty() && t->getDeviceNames (false).contains (output))
        if (const std::unique_ptr<juce::AudioIODevice> d (t->createDevice (output, {})); d != nullptr)
        {
            fresh.sizes = d->getAvailableBufferSizes();
            fresh.rates = d->getAvailableSampleRates();
        }
    known.push_back (std::move (fresh));
    return known.back();
}

std::vector<Choices::Size> Choices::sizes()
{
    std::vector<Size> all;
    auto* device = manager.getCurrentAudioDevice();
    if (device == nullptr) return all;
    const auto type = manager.getCurrentAudioDeviceType();
    const int now = device->getCurrentBufferSizeSamples();
    auto add = [&all, &type, now] (const juce::Array<int>& from, const String& owner)
    {
        auto sorted = from;
        sorted.sort();
        for (int s : sorted)                                // ha placas com dezenas de tamanhos: ficam os de costume, o menor e o atual
            if (((owner == type && (s == now || sorted.size() <= 12)) || s == sorted.getFirst() || contains (kUsual, s)) && std::none_of (all.begin(), all.end(), [s] (const Size& o) { return o.samples == s; }))
                all.push_back ({ s, owner });
    };
    add (device->getAvailableBufferSizes(), type);
    if (type.startsWith (kShared))                          // os tres modos do Windows Audio usam a mesma saida; ASIO e DirectSound, nao
        for (const char* other : { kShared, kLowLatency, kExclusive })
            if (type != other) add (offer (other).sizes, other);
    std::sort (all.begin(), all.end(), [] (const Size& a, const Size& b) { return a.samples < b.samples; });
    return all;
}

std::vector<Choices::Rate> Choices::rates()
{
    std::vector<Rate> all;
    auto* device = manager.getCurrentAudioDevice();
    if (device == nullptr) return all;
    const auto type = manager.getCurrentAudioDeviceType();
    const int now = juce::roundToInt (device->getCurrentSampleRate());
    auto add = [&all, now] (const juce::Array<double>& from, const String& owner)
    {
        for (double r : from)
            if (const int hz = juce::roundToInt (r); (hz == now || contains (kRates, hz)) && std::none_of (all.begin(), all.end(), [hz] (const Rate& o) { return o.hz == hz; }))
                all.push_back ({ hz, owner });
    };
    add (device->getAvailableSampleRates(), type);
    if (type.startsWith (kShared) && type != kShared) add (offer (kShared).rates, kShared);
    std::sort (all.begin(), all.end(), [] (const Rate& a, const Rate& b) { return a.hz < b.hz; });
    return all;
}

// ==================================================================== mudancas
String Choices::apply (const String& type, const std::function<void (Setup&)>& change)
{
    const auto before = manager.getAudioDeviceSetup();
    const auto typeBefore = manager.getCurrentAudioDeviceType();
    const bool worked = manager.getCurrentAudioDevice() != nullptr;
    auto use = [this] (const String& wanted)
    {
        if (manager.getCurrentAudioDeviceType() == wanted) return;
        const bool asio = wanted == "ASIO" || manager.getCurrentAudioDeviceType() == "ASIO";
        if (! asio) manager.closeAudioDevice();             // sem isto, o JUCE espera um segundo e meio: so o ASIO precisa
        manager.setCurrentAudioDeviceType (wanted, true);
    };
    use (type);
    auto s = manager.getAudioDeviceSetup();
    if (type != typeBefore)
    {
        if (auto* t = find (type); t != nullptr && t->getDeviceNames (false).contains (before.outputDeviceName)) s.outputDeviceName = before.outputDeviceName;
        if (before.sampleRate > 0.0) s.sampleRate = before.sampleRate;
    }
    if (change) change (s);
    const auto problem = manager.setAudioDeviceSetup (s, true);
    if (problem.isEmpty() && manager.getCurrentAudioDevice() != nullptr) return {};
    if (problem.isEmpty()) return say ("Nenhuma saída de som encontrada neste modo.", "No sound output found in this mode.");
    if (worked)
    {
        use (typeBefore);
        manager.setAudioDeviceSetup (before, true);
    }
    return type == kExclusive ? say ("O modo exclusivo não abriu: outro programa pode estar usando esta saída, ou o Windows não permite o uso exclusivo dela. Ficou como estava.",
                                     "The exclusive mode did not open: another program may be using this output, or Windows does not allow its exclusive use. Nothing was changed.")
                              : say ("Esta escolha não funcionou nesta saída de som. Ficou como estava.", "This choice did not work on this sound output. Nothing was changed.");
}

String Choices::setType (const String& type) { return apply (type, {}); }
String Choices::setOutput (const String& name) { return apply (manager.getCurrentAudioDeviceType(), [&] (Setup& s) { s.outputDeviceName = name; }); }
String Choices::setSize (const Size& size) { return apply (size.type, [&] (Setup& s) { s.bufferSize = size.samples; }); }
String Choices::setRate (const Rate& rate) { return apply (rate.type, [&] (Setup& s) { s.sampleRate = rate.hz; }); }

// ==================================================================== textos
String Choices::shown (const String& type)
{
    if (type == kLowLatency) return say ("Windows Audio, baixa latência", "Windows Audio, low latency");
    if (type == kExclusive) return say ("Windows Audio, exclusivo", "Windows Audio, exclusive");
    return type;
}

String Choices::about (const String& type)
{
    if (type == kShared)      return say ("O modo comum do Windows: funciona em qualquer computador, e os outros programas continuam com som.",
                                          "The common Windows mode: it works on any computer, and other programs keep their sound.");
    if (type == kLowLatency)  return say ("Responde mais rápido, e os outros programas continuam com som. Os tamanhos de buffer dependem da placa.",
                                          "Responds faster, and other programs keep their sound. The buffer sizes depend on the sound card.");
    if (type == kExclusive)   return say ("Responde mais rápido e usa a taxa real da placa. Enquanto o ES3 estiver aberto, os outros programas ficam sem som.",
                                          "Responds faster and uses the card's real rate. While ES3 is open, other programs have no sound.");
    if (type == "DirectSound") return say ("O sistema antigo do Windows. Use se os outros não funcionarem no seu computador.",
                                           "The old Windows system. Use it if the others do not work on your computer.");
    if (type == "ASIO")       return say ("O driver da sua placa de som, com a resposta mais rápida. Os tamanhos e as taxas são os que o driver oferece.",
                                          "Your sound card's own driver, with the fastest response. The sizes and rates are the ones the driver offers.");
    return {};
}

} // namespace standalone
