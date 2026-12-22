#include "Engine.h"

namespace es3
{

void Engine::prepare (double sampleRate) { fs = sampleRate; reset(); }
void Engine::reset() { phase = 0.0; note = -1; gain = targetGain = 0.0f; }
void Engine::noteOn (int n, float velocity) { note = n; targetGain = 0.25f * velocity; }
void Engine::noteOff (int n) { if (n == note) targetGain = 0.0f; }
void Engine::allSoundOff() { targetGain = 0.0f; }

// Parte 1: voz de teste (uma senoide) apenas para validar o caminho MIDI -> audio -> host.
void Engine::render (float* left, float* right, int numSamples)
{
    const double inc = note >= 0 ? noteToHz (note + patch[P::Tune] * 0.01) / fs : 0.0;
    const float volume = patch[P::Volume] <= spec (P::Volume).min + 0.01f ? 0.0f : dbToGain (patch[P::Volume]);
    const float slew = 1.0f - std::exp (-1.0f / (0.005f * (float) fs));
    for (int i = 0; i < numSamples; ++i)
    {
        gain += (targetGain - gain) * slew;
        phase += inc;
        phase -= std::floor (phase);
        left[i] = right[i] = gain * volume * (float) std::sin (2.0 * kPi * phase);
    }
}

} // namespace es3
