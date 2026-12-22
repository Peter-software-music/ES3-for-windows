// Envelope vetorial: percorre ate 16 pontos no tempo. Cada ponto guarda uma posicao no triangulo de
// mistura dos osciladores e uma posicao no quadrado XY.
#pragma once

#include "MathUtils.h"
#include "../params/Parameters.h"

namespace es3
{

struct VectorPosition
{
    float mixX = 1.0f, mixY = 1.0f, padX = 0.0f, padY = 0.0f;

    // a + (b - a) * t
    static VectorPosition blend (const VectorPosition& a, const VectorPosition& b, float t)
    {
        return { lerp (a.mixX, b.mixX, t), lerp (a.mixY, b.mixY, t), lerp (a.padX, b.padX, t), lerp (a.padY, b.padY, t) };
    }
};

struct VectorSettings
{
    int count = 3, sustain = 1, loop = 0;     // indices a partir de zero
    bool finish = false;                      // Env Mode "Finish": toca todos os pontos ate o fim
    int curve = 10;                           // 0 hold+step, 1-9 concavas, 10 linear, 11-19 convexas, 20 step+hold
    VectorLoop loopMode = VectorLoop::Off;
    double loopSeconds = 0.0;                 // duracao de um ciclo do loop; 0 = "as set" (tempos dos pontos)
    int loopCount = 11;                       // 11 = infinito
    double smoothSeconds = 0.0;               // Loop Smooth: tempo da volta entre as pontas do loop
    double timeScale = 1.0;
    double seconds[kMaxVectorPoints] {};      // tempo entre o ponto anterior e este
    VectorPosition points[kMaxVectorPoints];
};

class VectorEnvelope
{
public:
    void start (const VectorSettings& s)
    {
        *this = VectorEnvelope();
        position = from = s.points[0];
        to = 1;
    }

    void release() { released = true; }

    const VectorPosition& value() const { return position; }
    int targetPoint() const             { return to; }
    bool finished() const               { return state == State::Finished; }
    bool holding() const                { return state == State::Holding; }

    void advance (const VectorSettings& s, double dt)
    {
        last = s.count - 1;
        sustain = std::min (s.sustain, last);
        loopStart = std::min (s.loop, sustain);
        to = std::min (to, last);

        if (released && ! releaseSeen) { releaseSeen = true; onRelease (s); }

        for (int guard = 0; state == State::Moving && guard < 64; ++guard)
        {
            const double total = segmentSeconds (s), need = total * (1.0 - progress);
            if (need > dt) { progress += dt / total; break; }
            dt -= need;
            arrive (s);
        }

        switch (state)
        {
            case State::Moving:   position = VectorPosition::blend (from, s.points[to], shape ((float) progress, wrapping ? 10 : s.curve)); break;
            case State::Holding:  position = s.points[sustain]; break;     // acompanha o ponto se ele for arrastado
            case State::Finished: position = frozen ? from : s.points[last]; break;
        }
    }

    // Forma da transicao entre dois pontos (x de 0 a 1).
    static float shape (float x, int curve)
    {
        if (curve <= 0)  return x >= 1.0f ? 1.0f : 0.0f;       // hold+step: segura e salta no fim
        if (curve >= 20) return 1.0f;                          // step+hold: salta no inicio e segura
        if (curve == 10) return x;
        const float power = fastExp2 (std::fabs ((float) (curve - 10)) / 3.0f);
        return curve > 10 ? 1.0f - std::pow (1.0f - x, power) : std::pow (x, power);
    }

private:
    enum class State { Moving, Holding, Finished };
    enum class Section { BeforeSustain, Loop, AfterSustain };

    void go (const VectorPosition& origin, int target) { from = origin; to = target; progress = 0.0; state = State::Moving; }

    double segmentSeconds (const VectorSettings& s) const
    {
        const double own = wrapping ? s.smoothSeconds : s.seconds[std::min (section == Section::Loop && direction < 0 ? to + 1 : to, last)];
        double t = own * s.timeScale;
        // Loop Rate em sync ou livre: os trechos entre os pontos de loop e de sustentacao viram fracoes do ciclo
        // (o manual diz que passam a ser exibidos em porcentagem), inclusive na primeira passagem.
        const bool insideLoop = section == Section::Loop || (section == Section::BeforeSustain && to > loopStart && s.loopMode != VectorLoop::Off);
        if (insideLoop && s.loopSeconds > 0.0)
        {
            // o ciclo inclui o Loop Smooth: no painel de referencia, 40,7% (trecho) + 59,3% (Loop Smooth) = 100%
            double cycle = s.loopMode == VectorLoop::Alternate ? 0.0 : s.smoothSeconds;
            for (int i = loopStart + 1; i <= sustain; ++i) cycle += s.seconds[i];
            t = cycle > 1.0e-9 ? s.loopSeconds * own / cycle : (wrapping ? 0.0 : s.loopSeconds / std::max (1, sustain - loopStart));
        }
        return std::max (t, 1.0e-5);
    }

    void onRelease (const VectorSettings& s)
    {
        if (s.finish || section == Section::AfterSustain || state == State::Finished) return;
        // "Normal": parte de onde estiver para o ponto seguinte ao de sustentacao
        leaveSustain (position);
    }

    void leaveSustain (const VectorPosition& origin)
    {
        section = Section::AfterSustain;
        wrapping = false;
        if (sustain < last) go (origin, sustain + 1);
        else { from = origin; frozen = true; state = State::Finished; }
    }

    void arrive (const VectorSettings& s)
    {
        const auto& here = s.points[to];
        if (section == Section::AfterSustain)
        {
            if (to < last) go (here, to + 1);
            else state = State::Finished;
            return;
        }
        if (section == Section::BeforeSustain && to < sustain) { go (here, to + 1); return; }

        if (section == Section::Loop)       // ainda dentro de um ciclo do loop
        {
            if (wrapping) { wrapping = false; go (here, to + direction); return; }
            if (direction > 0 && to < sustain)   { go (here, to + 1); return; }
            if (direction < 0 && to > loopStart) { go (here, to - 1); return; }
        }

        // no ponto de sustentacao ou na ponta de um ciclo do loop
        const bool released_ = releaseSeen && ! s.finish;
        if (s.loopMode != VectorLoop::Off && loopStart < sustain && ! released_ && (s.loopCount > 10 || passes < s.loopCount))
        {
            const bool first = section != Section::Loop;
            section = Section::Loop;
            ++passes;
            if (s.loopMode == VectorLoop::Forward)
            {
                direction = 1;
                wrapping = true;
                go (here, loopStart);
            }
            else if (s.loopMode == VectorLoop::Backward)
            {
                direction = -1;
                wrapping = ! first;
                go (here, first ? sustain - 1 : sustain);
            }
            else
            {
                direction = (first || direction > 0) ? -1 : 1;
                go (here, direction < 0 ? sustain - 1 : loopStart + 1);
            }
            return;
        }

        // esgotadas as repeticoes do loop, o envelope segue do ponto de sustentacao em diante
        if (s.finish || releaseSeen || section == Section::Loop) leaveSustain (here);
        else state = State::Holding;
    }

    VectorPosition position, from;
    double progress = 0.0;
    int to = 1, direction = 1, passes = 0, last = 2, sustain = 1, loopStart = 0;
    State state = State::Moving;
    Section section = Section::BeforeSustain;
    bool wrapping = false, released = false, releaseSeen = false, frozen = false;
};

} // namespace es3
