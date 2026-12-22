#include <catch2/catch_approx.hpp>
#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

#include "plugin/PluginProcessor.h"

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    return Catch::Session().run (argc, argv);
}

TEST_CASE ("O estado do plugin e salvo e restaurado", "[plugin][estado]")
{
    juce::Random rng (1234);
    ES3Processor a;
    for (int i = 0; i < es3::kNumParams; ++i) a.param (i).setValueNotifyingHost (rng.nextFloat());
    juce::MemoryBlock state;
    a.getStateInformation (state);

    ES3Processor b;
    b.setStateInformation (state.getData(), (int) state.getSize());
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        INFO (es3::spec (i).id);
        REQUIRE (b.param (i).get() == Catch::Approx (a.param (i).get()).margin (1e-4).epsilon (1e-4));
    }

    // dados invalidos nao podem derrubar nem alterar o plugin
    const char garbage[] = "isto nao e um estado do ES3";
    b.setStateInformation (garbage, sizeof garbage);
    REQUIRE (b.param (es3::P::Volume).get() == Catch::Approx (a.param (es3::P::Volume).get()).margin (1e-3));
}

TEST_CASE ("O plugin responde a notas MIDI", "[plugin][audio]")
{
    ES3Processor p;
    p.setPlayConfigDetails (0, 2, 44100.0, 512);
    p.prepareToPlay (44100.0, 512);
    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 100);
    buffer.clear();
    p.processBlock (buffer, midi);
    REQUIRE (buffer.getMagnitude (0, 0, 100) == 0.0f);
    REQUIRE (buffer.getMagnitude (0, 100, 412) > 0.0f);
}
