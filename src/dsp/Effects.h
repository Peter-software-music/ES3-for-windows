// Efeitos integrados do ES2 classico, depois da soma das vozes: Distortion e um efeito de modulacao
// (Chorus, Flanger ou Phaser). Nao ha outros efeitos, como no original.
#pragma once

#include <vector>

#include "MathUtils.h"
#include "../params/Parameters.h"

namespace es3
{

struct EffectSettings
{
    float distortion = 0.0f, tone = 1.0f;
    bool hard = false;
    ModFx type = ModFx::Chorus;
    float intensity = 0.0f, speed = 0.3f;

    static float speedHz (float s) { return 0.03f * std::pow (10.0f / 0.03f, clamp01 (s)); }     // 0,03 a 10 Hz
};

class Effects
{
public:
    void prepare (double sampleRate);           // aloca as linhas de atraso
    void reset();
    void setTargets (const EffectSettings&, int length);     // a cada passo de controle
    void process (float* left, float* right, int n);

private:
    struct Channel
    {
        std::vector<float> delay;
        float toneState = 0.0f, dcIn = 0.0f, dcOut = 0.0f, feedback = 0.0f;
        float allpass[6] {};
    };

    float distort (Channel&, float x) const;
    float modulate (Channel&, float x, float lfo);
    float readDelay (const Channel&, float samples) const;

    double fs = 44100.0;
    std::array<Channel, 2> ch;
    int writeIndex = 0, mask = 0;
    double lfoPhase = 0.0, lfoStep = 0.0;

    struct Values { float gain = 1, wetDist = 0, tone = 1, level = 1, wetMod = 0, depth = 0, hard = 0; };
    Values cur, goal, delta;
    bool distActive = false, modActive = false;
    ModFx type = ModFx::Chorus, wantedType = ModFx::Chorus;
    float gate = 1.0f, gateStep = 0.0f;         // desvanece o efeito ao trocar de tipo
    float dcCoef = 0.999f;
};

} // namespace es3
