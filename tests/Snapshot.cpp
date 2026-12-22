// Gera imagens da interface real, sem abrir janela: es3_snapshot <pasta de saida>
// O primeiro estado repete os ajustes visiveis na imagem de referencia, para comparacao lado a lado.
#include <juce_audio_utils/juce_audio_utils.h>

#include "plugin/PluginProcessor.h"
#include "ui/Editor.h"

namespace
{
es3::Patch referencePatch()
{
    namespace P = es3::P;
    es3::Patch p;
    p[P::Osc1Coarse] = 22; p[P::Osc1Wave] = 6.0f; p[P::Osc1Digi] = 1;
    p[P::Osc2Coarse] = 19; p[P::Osc2Wave] = 0.0f; p[P::Osc2Digi] = 18;
    p[P::Osc3Coarse] = 0;  p[P::Osc3Wave] = 8.5f; float digi = 0; es3::textToValue (P::Osc3Digi, "glas2", digi); p[P::Osc3Digi] = digi;
    p[P::Analog] = 0.0324f; p[P::KeyMode] = 1; p[P::Voices] = 4; p[P::Unison] = 1;
    p[P::Volume] = -9.2f; p[P::DistAmount] = 0.167f; p[P::ModFxSpeed] = 0.19f;
    p[P::FltBlend] = 1; p[P::Flt1Cut] = 0.48f; p[P::Flt1Res] = 0.09f; p[P::FltDrive] = 0.35f; p[P::Flt2Cut] = 0.78f; p[P::Flt2Res] = 0.77f;
    p[P::Lfo1Rate] = es3::lfoRatePosition (0.5f); p[P::Lfo1Wave] = 4;
    float bars = 0; es3::textToValue (P::Lfo2Rate, "8 bars", bars); p[P::Lfo2Rate] = bars;
    p[P::Env1Dec] = es3::timeFromPosition (0.34f);
    p[P::Env2Dec] = 10000; p[P::Env2Sus] = 1; p[P::Env2Rel] = es3::timeFromPosition (0.97f);
    p[P::Env3Dec] = es3::timeFromPosition (0.66f); p[P::Env3Rel] = es3::timeFromPosition (0.2f); p[P::Env3Vel] = 0.66f;
    p[P::VecMode] = 3; p[P::VecCount] = 12; p[P::VecSelected] = 9; p[P::VecSustain] = 9; p[P::VecLoop] = 8; p[P::VecEnvMode] = 1;
    float curve = 0; es3::textToValue (P::VecCurve, "convx3", curve); p[P::VecCurve] = curve;
    p[P::VecLoopMode] = 1; p[P::VecLoopSmooth] = 276.8f;
    float half = 0; es3::textToValue (P::VecLoopRate, "1/2", half); p[P::VecLoopRate] = half;
    p[P::VecXTarget] = (float) (int) es3::Target::Amp; p[P::VecXInt] = 1;
    p[P::VecYTarget] = (float) (int) es3::Target::Cut12; p[P::VecYInt] = 0.11f;
    const float times[] = { 0, 380, 0.5f, 190, 0, 190, 190, 0, 190, 0, 190, 0.1f };
    for (int i = 0; i < 12; ++i) p[P::point (i, P::PtTime)] = times[i];
    p[P::point (8, P::PtMixX)] = 0.37f; p[P::point (8, P::PtMixY)] = 0.51f; p[P::point (8, P::PtPadX)] = -0.3f; p[P::point (8, P::PtPadY)] = -0.38f;
    return p;
}

bool savePng (juce::Component& c, const juce::File& f, float scale)
{
    const auto image = c.createComponentSnapshot (c.getLocalBounds(), true, scale, juce::SoftwareImageType());
    f.deleteFile();
    juce::FileOutputStream out (f);
    return out.openedOk() && juce::PNGImageFormat().writeImageToStream (image, out);
}
}

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : ".");
    folder.createDirectory();

    ES3Processor processor;
    auto state = processor.uiState();
    state.scale = 1.0f;
    processor.setUiState (state);
    processor.prepareToPlay (48000.0, 512);

    bool ok = true;
    auto shoot = [&] (const char* name, bool router, bool advanced, float scale)
    {
        std::unique_ptr<juce::AudioProcessorEditor> base (processor.createEditor());
        auto& editor = dynamic_cast<ES3Editor&> (*base);
        editor.getPanel().setRouterPage (router);
        editor.getPanel().setAdvancedVisible (advanced);
        editor.getPanel().refreshNow();
        ok = savePng (editor, folder.getChildFile (juce::String (name) + ".png"), scale) && ok;
    };

    shoot ("inicial", true, false, 2.0f);
    processor.setPatch (referencePatch());
    shoot ("referencia-100", false, false, 1.0f);
    shoot ("referencia-200", false, false, 2.0f);
    shoot ("router-200", true, false, 2.0f);
    shoot ("avancado-200", false, true, 2.0f);
    return ok ? 0 : 1;
}
