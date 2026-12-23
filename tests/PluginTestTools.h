// Ferramentas dos testes da camada do plugin: pasta do usuario temporaria, arquivos de exemplo e a fila de mensagens.
#pragma once

#include <juce_events/juce_events.h>

#include "PstBuilder.h"
#include "WaveBuilder.h"
#include "dsp/DigiwaveImport.h"
#include "plugin/PluginProcessor.h"
#include "plugin/Text.h"
#include "plugin/UpdateNotice.h"
#include "plugin/UserFolder.h"

// Um programa comum passa o tempo todo entregando mensagens; os testes fazem isso quando precisam.
namespace juce::detail { bool dispatchNextMessageOnSystemQueue (bool returnIfNoPendingMessages); }

namespace es3::test
{

inline void deliverMessages (int milliseconds = 0)
{
    const auto end = juce::Time::getMillisecondCounterHiRes() + milliseconds;
    do
    {
        for (int i = 0; i < 1000 && juce::detail::dispatchNextMessageOnSystemQueue (true); ++i) {}
        if (milliseconds > 0) juce::Thread::sleep (2);
    }
    while (juce::Time::getMillisecondCounterHiRes() < end);
}

inline juce::File put (const juce::File& f, const void* data, size_t size)
{
    f.getParentDirectory().createDirectory();
    f.replaceWithData (data, size);
    return f;
}
inline juce::File put (const juce::File& f, const std::vector<std::uint8_t>& bytes) { return put (f, bytes.data(), bytes.size()); }
inline juce::File put (const juce::File& f, const std::string& text)                { return put (f, text.data(), text.size()); }

// Documentos\ES3 de mentira, vazia no comeco e apagada no fim. "outside" e um lugar qualquer do computador.
struct OwnFolder
{
    const juce::File base = juce::File::createTempFile ("es3"), root = base.getChildFile ("ES3"), outside = base.getChildFile ("fora");
    const juce::File previous = userfolder::root();
    OwnFolder()  { root.createDirectory(); outside.createDirectory(); userfolder::setRoot (root); }
    ~OwnFolder() { userfolder::setRoot (previous); base.deleteRecursively(); }
};

// Troca as preferencias e devolve como estavam.
struct WithSettings
{
    juce::SharedResourcePointer<Settings> settings;
    const Settings::Values before = settings->get();
    explicit WithSettings (std::function<void (Settings::Values&)> change = {}) { if (change) settings->change (change); }
    ~WithSettings() { settings->set (before); }
};

// Uma onda de ciclo unico formada pelo harmonico indicado: o nivel de cada harmonico no som diz qual onda tocou.
inline std::vector<std::uint8_t> singleCycle (int harmonic, bool aiff = false)
{
    std::vector<float> x (337);                                     // do3 a 44,1 kHz, como as ondas do ES2
    for (size_t i = 0; i < x.size(); ++i) x[i] = 0.8f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * harmonic * (double) i / (double) x.size());
    return aiff ? aiffFile (x, 44100, 16, 1) : wavFile (x, 44100, 16, 1);
}

// Um conjunto com os nomes das Digiwaves do ES2 e conteudo inventado: a onda n tem o harmonico 1 + n % 40.
inline int harmonicOfWave (int n) { return 1 + n % 40; }
inline void putEs2Set (const juce::File& folder, int from = 0, int to = kNumDigiwaves)
{
    for (int n = from; n < to; ++n) put (folder.getChildFile (utf8 (es2DigiwaveNames()[(size_t) n]) + ".aif"), singleCycle (harmonicOfWave (n), true));
}

// Preset do ES2 com a Digiwave "number" (0 a 99) no oscilador 1.
inline std::vector<std::uint8_t> pstWithWave (int number, float volume = -6.0f, PstBuilder::Format format = PstBuilder::Format::Little)
{
    PstBuilder b;
    b[36] = volume; b[10] = 0; b[11] = (float) number;
    return b.build (format);
}

} // namespace es3::test
