// Envelopes: ENV 1 (ataque + decaimento ou soltura) e ENV 2/3 (ataque, decaimento, sustentacao com tempo, soltura).
#pragma once

#include "MathUtils.h"
#include "../params/Parameters.h"

namespace es3
{

// Trecho de forma exponencial que chega ao destino em um tempo finito.
// O tempo ajustado e o que o nivel leva para cair 20 dB, isto e, para percorrer nove decimos do caminho; o trecho
// termina no dobro dele:  nivel(t) = destino + (inicio - destino) * (0,1^(t/T) - 0,01) / 0,99
// (medicoes de terceiros sobre o ES2 apontam esse significado para o tempo; veja docs/ENVELOPES.md)
struct ExpSegment
{
    static constexpr float kShape = 4.605170f;          // ln 100
    static constexpr float kLength = 2.0f;              // duracao total em relacao ao tempo ajustado

    // Avanca ate "dt" segundos. Devolve o tempo que sobrou (0 = o trecho ainda nao terminou).
    static float advance (float& level, float target, float start, float seconds, float dt)
    {
        const float distance = level - target, full = start - target;
        seconds *= kLength;
        if (seconds < 1.0e-5f || std::fabs (distance) < 1.0e-6f) { level = target; return dt; }
        constexpr float tail = 0.01f / 0.99f;
        // o assintota fica um pouco alem do destino, para que ele seja de fato atingido
        const float asymptote = target - std::max (std::fabs (full), std::fabs (distance)) * tail * (distance > 0.0f ? 1.0f : -1.0f);
        const float remaining = seconds / kShape * std::log ((level - asymptote) / (target - asymptote));
        if (remaining <= dt) { level = target; return dt - remaining; }
        level = asymptote + (level - asymptote) * std::exp (-kShape * dt / seconds);
        return 0.0f;
    }
};

struct EnvTimes            // tempos ja modulados, em segundos
{
    float attack = 0.0f, decay = 0.0f, sustain = 1.0f, release = 0.0f;
    float sustainTime = 0.0f;       // -1..1; 0 = mantem o nivel enquanto a tecla estiver presa
    float sustainScale = 1.0f;      // multiplicador do tempo de sustentacao
};

// ENV 2 e ENV 3
class Envelope23
{
public:
    void reset()                { stage = Stage::Idle; level = 0.0f; }
    void trigger (bool fromZero) { stage = Stage::Attack; if (fromZero) level = 0.0f; }
    void release()              { if (stage != Stage::Idle) { stage = Stage::Release; start = level; } }
    bool idle() const           { return stage == Stage::Idle; }
    bool releasing() const      { return stage == Stage::Release; }
    float value() const         { return level; }

    void advance (const EnvTimes& t, float dt)
    {
        for (int guard = 0; dt > 0.0f && guard < 5; ++guard)
        {
            switch (stage)
            {
                case Stage::Idle: return;
                case Stage::Attack:
                {
                    const float need = (1.0f - level) * t.attack;
                    if (need > dt) { level += dt / t.attack; return; }
                    dt -= need; level = start = 1.0f; stage = Stage::Decay;
                    break;
                }
                case Stage::Decay:
                    dt = ExpSegment::advance (level, t.sustain, start, t.decay, dt);
                    if (level == t.sustain) { stage = Stage::Sustain; travelled = 0.0f; }
                    break;
                case Stage::Sustain:
                    if (std::fabs (t.sustainTime) < 0.01f) { level = clamp01 (t.sustain + travelled); return; }
                    else
                    {
                        // abaixo do centro cai ate zero; acima, sobe ate o maximo; mais longe do centro = mais rapido
                        const float seconds = std::max (0.001f, timeFromPosition (1.0f - std::fabs (t.sustainTime)) * 0.001f * t.sustainScale);
                        travelled += (t.sustainTime > 0.0f ? 1.0f : -1.0f) * dt / seconds;
                        travelled = std::min (std::max (travelled, -t.sustain), 1.0f - t.sustain);
                        level = t.sustain + travelled;
                        return;
                    }
                case Stage::Release:
                    dt = ExpSegment::advance (level, 0.0f, start, t.release, dt);
                    if (level <= 0.0f) { level = 0.0f; stage = Stage::Idle; return; }
                    break;
            }
        }
    }

private:
    enum class Stage { Idle, Attack, Decay, Sustain, Release };
    Stage stage = Stage::Idle;
    float level = 0.0f, start = 0.0f, travelled = 0.0f;
};

// ENV 1: no tipo "Decay" cai a zero mesmo com a tecla presa; no tipo "Release" espera a tecla ser solta.
class Envelope1
{
public:
    void reset()                 { stage = Stage::Idle; level = 0.0f; held = false; }
    void trigger (bool fromZero) { stage = Stage::Attack; held = true; if (fromZero) level = 0.0f; }
    void release()               { held = false; }
    float value() const          { return level; }

    void advance (float attack, float decay, bool releaseType, float dt)
    {
        for (int guard = 0; dt > 0.0f && guard < 4; ++guard)
        {
            switch (stage)
            {
                case Stage::Idle: return;
                case Stage::Attack:
                {
                    if (releaseType && ! held) { stage = Stage::Fall; start = level; break; }
                    const float need = (1.0f - level) * attack;
                    if (need > dt) { level += dt / attack; return; }
                    dt -= need; level = start = 1.0f; stage = Stage::Fall;
                    break;
                }
                case Stage::Fall:
                    if (releaseType && held) return;       // sustenta no maximo
                    dt = ExpSegment::advance (level, 0.0f, start, decay, dt);
                    if (level <= 0.0f) { level = 0.0f; stage = Stage::Idle; return; }
                    break;
            }
        }
    }

private:
    enum class Stage { Idle, Attack, Fall };
    Stage stage = Stage::Idle;
    float level = 0.0f, start = 1.0f;
    bool held = false;
};

} // namespace es3
