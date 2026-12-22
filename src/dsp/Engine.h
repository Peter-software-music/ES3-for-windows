// Motor de audio do ES3. Independente do JUCE e da interface.
#pragma once

#include "../params/Parameters.h"
#include "MathUtils.h"

namespace es3
{

class Engine
{
public:
    void prepare (double sampleRate);
    void reset();

    // Chamadas pelo thread de audio, entre trechos de render().
    void setPatch (const Patch& p) { patch = p; }
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void allSoundOff();

    void render (float* left, float* right, int numSamples);

private:
    Patch patch;
    double fs = 44100.0, phase = 0.0;
    int note = -1;
    float gain = 0.0f, targetGain = 0.0f;
};

} // namespace es3
