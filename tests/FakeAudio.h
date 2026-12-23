// Um computador de mentira, com os modos de audio do Windows: os mesmos nomes, tamanhos e limites que o JUCE mostra em uma placa comum.
#pragma once

#include "plugin/Text.h"
#include "standalone/AudioModes.h"

namespace es3::test
{

struct FakeCard
{
    juce::String type;
    juce::StringArray outputs;
    juce::Array<int> sizes;
    int usual = 480;
    juce::Array<double> rates;
    bool panel = false;
    const bool* refuses = nullptr;                          // verdadeiro: a placa nao abre
};

class FakeDevice final : public juce::AudioIODevice
{
public:
    FakeDevice (const FakeCard& c, const juce::String& name) : AudioIODevice (name, c.type), card (c) {}
    ~FakeDevice() override { stop(); }

    juce::StringArray getOutputChannelNames() override              { return { "1", "2" }; }
    juce::StringArray getInputChannelNames() override               { return {}; }
    juce::Array<double> getAvailableSampleRates() override          { return card.rates; }
    juce::Array<int> getAvailableBufferSizes() override             { return card.sizes; }
    int getDefaultBufferSize() override                             { return card.usual; }
    juce::String open (const juce::BigInteger&, const juce::BigInteger& outs, double r, int s) override
    {
        if (card.refuses != nullptr && *card.refuses) return "busy";
        channels = outs; rate = r; size = s; opened = true;
        return {};
    }
    void close() override                                           { stop(); opened = false; }
    bool isOpen() override                                          { return opened; }
    void start (juce::AudioIODeviceCallback* c) override            { if (c != nullptr) { c->audioDeviceAboutToStart (this); callback = c; } }
    void stop() override                                            { if (auto* c = std::exchange (callback, nullptr)) c->audioDeviceStopped(); }
    bool isPlaying() override                                       { return callback != nullptr; }
    juce::String getLastError() override                            { return {}; }
    int getCurrentBufferSizeSamples() override                      { return size; }
    double getCurrentSampleRate() override                          { return rate; }
    int getCurrentBitDepth() override                               { return 32; }
    juce::BigInteger getActiveOutputChannels() const override       { return channels; }
    juce::BigInteger getActiveInputChannels() const override        { return {}; }
    int getOutputLatencyInSamples() override                        { return 2 * size; }
    int getInputLatencyInSamples() override                         { return 0; }
    bool hasControlPanel() const override                           { return card.panel; }

    // A placa pede o proximo bloco, como faria sozinha.
    juce::AudioBuffer<float> pull()
    {
        juce::AudioBuffer<float> b (juce::jmax (1, channels.countNumberOfSetBits()), size);
        for (int c = 0; c < b.getNumChannels(); ++c) juce::FloatVectorOperations::fill (b.getWritePointer (c), 99.0f, size);
        if (callback != nullptr) callback->audioDeviceIOCallbackWithContext (nullptr, 0, b.getArrayOfWritePointers(), b.getNumChannels(), size, {});
        return b;
    }

private:
    const FakeCard card;
    juce::BigInteger channels;
    double rate = 0.0;
    int size = 0;
    bool opened = false;
    juce::AudioIODeviceCallback* callback = nullptr;
};

class FakeType final : public juce::AudioIODeviceType
{
public:
    explicit FakeType (const FakeCard& c) : AudioIODeviceType (c.type), card (c) {}
    void scanForDevices() override {}
    juce::StringArray getDeviceNames (bool input) const override                        { return input ? juce::StringArray() : card.outputs; }
    int getDefaultDeviceIndex (bool) const override                                     { return 0; }
    int getIndexOfDevice (juce::AudioIODevice* d, bool) const override                  { return card.outputs.indexOf (d->getName()); }
    bool hasSeparateInputsAndOutputs() const override                                   { return true; }
    juce::AudioIODevice* createDevice (const juce::String& output, const juce::String&) override { return card.outputs.contains (output) ? new FakeDevice (card, output) : nullptr; }
private:
    const FakeCard card;
};

class FakeDevices final : public standalone::Devices
{
public:
    explicit FakeDevices (bool withCards = true) : cards (withCards) {}
    bool exclusiveBusy = false;

    static juce::String speakers() { return "Alto-falantes (Realtek(R) Audio)"; }
    FakeDevice* card() { auto* d = getCurrentAudioDevice(); auto* r = dynamic_cast<standalone::RoomyDevice*> (d); return dynamic_cast<FakeDevice*> (r != nullptr ? &r->device() : d); }

protected:
    void addTypes (juce::OwnedArray<juce::AudioIODeviceType>& list) override
    {
        if (! cards) return;
        const juce::StringArray outputs { speakers(), "Fones de ouvido (USB Audio Device)" };
        juce::Array<int> low, exclusive, old;
        for (int n = 128; n <= 480; n += 32) low.add (n);
        exclusive.add (144);
        for (int i = 0, n = 64; i < 40; ++i) { if (n >= 144 && n <= 2048) exclusive.add (n); n += n < 512 ? 32 : (n < 1024 ? 64 : 128); }
        for (int i = 0, n = 64; i < 50; ++i) { old.add (n); n += n < 512 ? 32 : (n < 1024 ? 64 : (n < 2048 ? 128 : 256)); }
        list.add (new FakeType ({ standalone::kShared, outputs, { 480 }, 480, { 48000.0 } }));
        list.add (new FakeType ({ standalone::kExclusive, outputs, exclusive, 480, { 44100.0, 48000.0, 96000.0 }, false, &exclusiveBusy }));
        list.add (new FakeType ({ standalone::kLowLatency, outputs, low, 480, { 48000.0 } }));
        list.add (new FakeType ({ "DirectSound", { utf8 ("Driver de som primário"), speakers() }, old, 2560, { 44100.0, 48000.0, 88200.0, 96000.0 } }));
        list.add (new FakeType ({ "ASIO", { "USB ASIO Driver" }, { 64, 128, 256, 512, 1024 }, 256, { 44100.0, 48000.0, 96000.0, 192000.0 }, true }));
    }
private:
    const bool cards;
};

} // namespace es3::test
