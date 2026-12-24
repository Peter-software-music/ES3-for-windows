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
    bool hard = false, classic = true;
    ModFx type = ModFx::Chorus;
    float intensity = 0.0f, speed = 0.4f;
};

class Effects
{
public:
    void prepare (double sampleRate);           // aloca as linhas de atraso
    void reset();
    // A cada passo de controle. A distorcao trabalha na taxa das vozes: "times" vale 2 em HQ e 1 nas outras.
    void setTargets (const EffectSettings&, int length, int times);
    void distort (float* left, float* right, int n);         // n amostras na taxa das vozes
    void modulate (float* left, float* right, int n);        // n amostras na taxa normal

private:
    struct Channel
    {
        std::vector<float> delay;
        float toneState = 0.0f, dcIn = 0.0f, dcOut = 0.0f, feedback = 0.0f;
        float allpass[6] {};
    };

    float distortOne (Channel&, float x) const;
    float modulateOne (Channel&, float x, float lfo);
    float readDelay (const Channel&, float samples) const;

    double fs = 44100.0;
    std::array<Channel, 2> ch;
    int writeIndex = 0, mask = 0;
    double lfoPhase = 0.0, lfoStep = 0.0;

    struct Distortion { float gain = 1, wet = 0, tone = 1, level = 1, hard = 0, trim = 0.34f; };       // trim: volume do Hard classico
    bool classic = true;
    struct Modulation { float wet = 0, depth = 0; };
    Distortion dist, distGoal, distStep;
    Modulation mod, modGoal, modStep;
    bool distActive = false, modActive = false;
    ModFx type = ModFx::Chorus, wantedType = ModFx::Chorus;
    float gate = 1.0f, gateStep = 0.0f;         // desvanece o efeito ao trocar de tipo
    float dcCoef = 0.999f;
};

} // namespace es3
