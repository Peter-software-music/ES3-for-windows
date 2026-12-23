// As opcoes de som do programa independente: mais taxas e tamanhos de buffer do que cada modo de audio do Windows lista sozinho.
#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

namespace standalone
{

using juce::String;

// O modo comum do Windows, com mais opcoes. O Windows converte qualquer taxa, mas o JUCE so lista a que esta configurada nele;
// e o unico tamanho de buffer e o do proprio Windows. Os tamanhos maiores sao feitos aqui: outra thread prepara o som com essa
// antecedencia, e uma demora do processador menor que ela nao chega a ser ouvida.
class RoomyDevice final : public juce::AudioIODevice,
                          private juce::AudioIODeviceCallback,
                          private juce::Thread
{
public:
    explicit RoomyDevice (std::unique_ptr<juce::AudioIODevice>);
    ~RoomyDevice() override { close(); }

    juce::StringArray getOutputChannelNames() override                          { return inner->getOutputChannelNames(); }
    juce::StringArray getInputChannelNames() override                           { return inner->getInputChannelNames(); }
    std::optional<juce::BigInteger> getDefaultOutputChannels() const override   { return inner->getDefaultOutputChannels(); }
    std::optional<juce::BigInteger> getDefaultInputChannels() const override    { return inner->getDefaultInputChannels(); }
    juce::Array<double> getAvailableSampleRates() override;
    juce::Array<int> getAvailableBufferSizes() override;
    int getDefaultBufferSize() override                                         { return inner->getDefaultBufferSize(); }

    String open (const juce::BigInteger& ins, const juce::BigInteger& outs, double rate, int size) override;
    void close() override                                                       { stop(); inner->close(); }
    bool isOpen() override                                                      { return inner->isOpen(); }
    void start (juce::AudioIODeviceCallback*) override;
    void stop() override;
    bool isPlaying() override                                                   { return inner->isPlaying(); }
    String getLastError() override                                              { return inner->getLastError(); }

    int getCurrentBufferSizeSamples() override                                  { return ahead > 0 ? ahead : inner->getCurrentBufferSizeSamples(); }
    double getCurrentSampleRate() override;
    int getCurrentBitDepth() override                                           { return inner->getCurrentBitDepth(); }
    juce::BigInteger getActiveOutputChannels() const override                   { return inner->getActiveOutputChannels(); }
    juce::BigInteger getActiveInputChannels() const override                    { return inner->getActiveInputChannels(); }
    int getOutputLatencyInSamples() override                                    { return inner->getOutputLatencyInSamples() + ahead; }
    int getInputLatencyInSamples() override                                     { return inner->getInputLatencyInSamples(); }
    juce::AudioWorkgroup getWorkgroup() const override                          { return inner->getWorkgroup(); }
    bool hasControlPanel() const override                                       { return inner->hasControlPanel(); }
    bool showControlPanel() override                                            { return inner->showControlPanel(); }
    bool setAudioPreprocessingEnabled (bool b) override                         { return inner->setAudioPreprocessingEnabled (b); }
    int getXRunCount() const noexcept override                                  { return ahead > 0 ? missed.load() : inner->getXRunCount(); }

    juce::AudioIODevice& device() { return *inner; }

private:
    void audioDeviceIOCallbackWithContext (const float* const*, int, float* const*, int, int, const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void audioDeviceStopped() override;
    void audioDeviceError (const String& m) override                            { if (client != nullptr) client->audioDeviceError (m); }
    void run() override;

    std::unique_ptr<juce::AudioIODevice> inner;
    juce::AudioIODeviceCallback* client = nullptr;
    double natural = 0.0;                                   // a taxa configurada no Windows
    int ahead = 0, block = 0;                               // amostras preparadas antes; 0 = direto na placa
    juce::AbstractFifo fifo { 1 };
    juce::AudioBuffer<float> ring, scratch;
    std::atomic<bool> primed { false };
    std::atomic<int> missed { 0 };
};

class RoomyType final : public juce::AudioIODeviceType,
                        private juce::AudioIODeviceType::Listener
{
public:
    explicit RoomyType (std::unique_ptr<juce::AudioIODeviceType>);
    ~RoomyType() override { inner->removeListener (this); }

    void scanForDevices() override                                  { inner->scanForDevices(); }
    juce::StringArray getDeviceNames (bool input) const override    { return inner->getDeviceNames (input); }
    int getDefaultDeviceIndex (bool input) const override           { return inner->getDefaultDeviceIndex (input); }
    int getIndexOfDevice (juce::AudioIODevice*, bool input) const override;
    bool hasSeparateInputsAndOutputs() const override               { return inner->hasSeparateInputsAndOutputs(); }
    juce::AudioIODevice* createDevice (const String& output, const String& input) override;

private:
    void audioDeviceListChanged() override                          { callDeviceChangeListeners(); }
    std::unique_ptr<juce::AudioIODeviceType> inner;
};

// O gerenciador de audio do programa: os modos do JUCE, com o comum do Windows ampliado.
class Devices : public juce::AudioDeviceManager
{
public:
    void createAudioDeviceTypes (juce::OwnedArray<juce::AudioIODeviceType>&) override;
protected:
    virtual void addTypes (juce::OwnedArray<juce::AudioIODeviceType>& list) { AudioDeviceManager::createAudioDeviceTypes (list); }
};

// O que a pagina Audio e MIDI oferece. Os tamanhos e as taxas de todos os modos do Windows aparecem em uma lista so: escolher um
// que o modo em uso nao tem troca de modo.
class Choices
{
public:
    explicit Choices (juce::AudioDeviceManager& m) : manager (m) {}

    struct Size { int samples; String type; bool operator== (const Size&) const = default; };
    struct Rate { int hz; String type; bool operator== (const Rate&) const = default; };

    juce::StringArray types();
    juce::StringArray outputs();
    std::vector<Size> sizes();                              // na primeira vez, pergunta aos outros modos: pode levar um instante
    std::vector<Rate> rates();
    void forget() { known.clear(); }                        // uma placa foi ligada ou desligada

    // Cada mudanca devolve o motivo de nao ter dado certo (vazio = deu). Nesse caso, volta tudo ao que era.
    String setType (const String&);
    String setOutput (const String&);
    String setSize (const Size&);
    String setRate (const Rate&);

    static String shown (const String& type);               // o nome do modo, no idioma em uso
    static String about (const String& type);               // para que ele serve

private:
    using Setup = juce::AudioDeviceManager::AudioDeviceSetup;
    String apply (const String& type, const std::function<void (Setup&)>&);
    juce::AudioIODeviceType* find (const String& type);
    struct Offer { String type, output; juce::Array<int> sizes; juce::Array<double> rates; };
    const Offer& offer (const String& type);

    juce::AudioDeviceManager& manager;
    std::vector<Offer> known;
};

// Os teclados MIDI ligados ao computador. Os testes automaticos poem outra lista no lugar.
juce::Array<juce::MidiDeviceInfo> keyboards();
std::function<juce::Array<juce::MidiDeviceInfo>()>& keyboardSource();

inline const char* const kShared = "Windows Audio";
inline const char* const kLowLatency = "Windows Audio (Low Latency Mode)";
inline const char* const kExclusive = "Windows Audio (Exclusive Mode)";

} // namespace standalone
