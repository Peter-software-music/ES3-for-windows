#include "Oscillators.h"

namespace es3
{

// Niveis relativos medidos nas gravacoes de referencia (pico, com o dente de serra = 1).
static constexpr float kSineLevel = 0.77f;
static constexpr float kNoisePeak = 0.54f;      // ruido uniforme com valor eficaz de 0,31

float fastSine (double phase)
{
    constexpr int size = 2048;
    static const auto table = []
    {
        std::array<float, size + 1> t {};
        for (int i = 0; i <= size; ++i) t[(size_t) i] = (float) std::sin (2.0 * kPi * i / size);
        return t;
    }();
    const double x = (phase - std::floor (phase)) * size;
    const int i = std::min ((int) x, size - 1);
    const float f = (float) (x - i);
    return table[(size_t) i] + (table[(size_t) i + 1] - table[(size_t) i]) * f;
}

OscillatorBank::Wave OscillatorBank::waveFor (int osc, float v)
{
    if (osc == 0)
    {
        if (v >= kOsc1ContinuousStart - 0.5f) return Wave::Sine;
        switch ((Osc1Shape) (int) (v + 0.5f))
        {
            case Osc1Shape::Digi: return Wave::Digi;
            case Osc1Shape::Triangle: return Wave::Triangle;
            case Osc1Shape::Saw: return Wave::Saw;
            default: return Wave::Pulse;            // Square e Pulse diferem so na largura
        }
    }
    if (v >= kOsc23ContinuousStart - 0.5f) return Wave::Pulse;
    switch ((Osc23Shape) (int) (v + 0.5f))
    {
        case Osc23Shape::Digi: return Wave::Digi;
        case Osc23Shape::Special: return osc == 1 ? Wave::Ring : Wave::Noise;
        case Osc23Shape::SyncSaw: return Wave::SyncSaw;
        case Osc23Shape::SyncSquare: return Wave::SyncPulse;
        case Osc23Shape::Triangle: return Wave::Triangle;
        default: return Wave::Saw;
    }
}

void OscillatorBank::prepare (std::uint32_t seed)
{
    noiseRng = Random (seed);
    for (auto& o : osc_) { o.phase = 0.0; o.ring.clear(); o.out = 0.0f; }
    pureSine.clear();
    fmOffset = 0.0;
    noiseLow = 0.0f;
}

// Valor "ideal" da forma, usado para corrigir saltos de fase.
float OscillatorBank::valueAt (const Osc& o, int i, double p, const OscTargets& t)
{
    switch (o.wave)
    {
        case Wave::Saw: case Wave::SyncSaw: return (float) (1.0 - 2.0 * p);
        case Wave::Pulse: case Wave::SyncPulse: case Wave::Ring:
            return (p < t.width[i] ? 1.0f : -1.0f) - (2.0f * t.width[i] - 1.0f);      // sem nivel continuo
        case Wave::Triangle: return (float) (p < 0.25 ? 4.0 * p : (p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0));
        case Wave::Sine: return kSineLevel * fastSine (p);
        default: return 0.0f;
    }
}

double OscillatorBank::startPhase (OscStart mode, int i, const OscTargets& t, Random& rng) const
{
    const auto wave = osc_[(size_t) i].wave;

    // osciladores sincronizados acompanham a fase do oscilador 1 desde o inicio
    if (i > 0 && (wave == Wave::SyncSaw || wave == Wave::SyncPulse))
    {
        const double p = t.inc[0] > 0.0 ? osc_[0].phase * t.inc[i] / t.inc[0] : 0.0;
        return p - std::floor (p);
    }
    if (mode == OscStart::Free) return rng.uni();

    const bool hard = mode == OscStart::Hard;
    switch (wave)
    {
        case Wave::Saw: return hard ? 0.0 : 0.5;
        case Wave::Triangle: case Wave::Sine: return hard ? 0.25 : 0.0;
        case Wave::Digi: return hard ? DigiwaveBank::get().peakPhase ((int) (t.digi[i] + 0.5f)) : 0.0;
        default: return 0.0;      // pulsos: a borda de subida
    }
}

void OscillatorBank::start (OscStart mode, const OscTargets& t, Random& rng)
{
    for (int i = 0; i < kNumOscs; ++i)
    {
        auto& o = osc_[(size_t) i];
        o.phase = startPhase (mode, i, t, rng);
        o.high = o.phase < t.width[i];
        o.ring.clear();
        o.out = 0.0f;
    }
    pureSine.clear();
    fmOffset = 0.0;
}

void OscillatorBank::restart (OscStart mode, const OscTargets& t, Random& rng, const BlepKernel& kernel)
{
    if (mode == OscStart::Free) return;       // as fases seguem livres
    for (int i = 0; i < kNumOscs; ++i)
    {
        auto& o = osc_[(size_t) i];
        const double offset = i == 0 ? fmOffset : 0.0;
        const float before = valueAt (o, i, o.phase + offset - std::floor (o.phase + offset), t);
        o.phase = startPhase (mode, i, t, rng);
        o.high = o.phase < t.width[i];
        o.ring.stepNow (kernel, valueAt (o, i, o.phase, t) - before);
    }
    fmOffset = 0.0;
}

// t0..t1 e a parte da amostra percorrida (o sync divide a amostra em duas partes)
void OscillatorBank::advanceSaw (Osc& o, const BlepKernel& k, double inc, double t0, double t1)
{
    o.phase += inc * (t1 - t0);
    if (o.phase >= 1.0)
    {
        o.phase -= 1.0;
        o.ring.step (k, 2.0f, (float) (t1 - o.phase / inc));
    }
}

void OscillatorBank::advancePulse (Osc& o, const BlepKernel& k, double inc, double w, double t0, double t1)
{
    const double p = o.phase;
    double q = p + inc * (t1 - t0);
    if (p < w && q >= w) o.ring.step (k, -2.0f, (float) (t0 + (w - p) / inc));
    if (q >= 1.0)
    {
        q -= 1.0;
        o.ring.step (k, 2.0f, (float) (t1 - q / inc));
        if (q >= w) o.ring.step (k, -2.0f, (float) (t1 - (q - w) / inc));
    }
    o.phase = q;
}

void OscillatorBank::advanceTriangle (Osc& o, const BlepKernel& k, double inc)
{
    const double p = o.phase, q = p + inc;
    const float ds = (float) (8.0 * inc);
    if (p < 0.25 && q >= 0.25) o.ring.ramp (k, -ds, (float) ((0.25 - p) / inc));
    if (p < 0.75 && q >= 0.75) o.ring.ramp (k, ds, (float) ((0.75 - p) / inc));
    if (q >= 1.25) o.ring.ramp (k, -ds, (float) ((1.25 - p) / inc));
    o.phase = q >= 1.0 ? q - 1.0 : q;
}

void OscillatorBank::setTargets (const OscTargets& next, int length, float digiLimit, double sampleRate)
{
    cur = goal;
    goal = next;
    const float r = 1.0f / (float) length;
    for (int i = 0; i < kNumOscs; ++i)
    {
        delta.inc[i] = (goal.inc[i] - cur.inc[i]) * r;
        delta.width[i] = (goal.width[i] - cur.width[i]) * r;
        delta.level[i] = (goal.level[i] - cur.level[i]) * r;
        delta.digi[i] = (goal.digi[i] - cur.digi[i]) * r;
        mip[i] = DigiwaveBank::mipFor (goal.inc[i], digiLimit);
    }
    delta.fmDepth = (goal.fmDepth - cur.fmDepth) * r;

    // filtro de um polo que colore o ruido: 18 Hz .. 18 kHz nos dois sentidos
    coloured = std::fabs (goal.noiseColour) > 1.0e-3f;
    if (coloured)
    {
        const double c = clamp01 (std::fabs (goal.noiseColour));
        const double fc = goal.noiseColour < 0.0f ? 18000.0 * std::pow (0.001, c) : 18.0 * std::pow (1000.0, c);
        noiseCoef = (float) (1.0 - std::exp (-2.0 * kPi * std::min (fc, 0.49 * sampleRate) / sampleRate));
    }
}

void OscillatorBank::process (const BlepKernel& kernel, const DigiwaveBank& bank, int n, float* mix, float* sine)
{
    auto digiwave = [&] (int i, double phase)
    {
        const float pos = std::min (std::max (cur.digi[i], 0.0f), (float) (kNumDigiwaves - 1));
        const int a = (int) pos;
        float f = pos - (float) a;
        const float v = bank.sample (a, mip[i], phase);
        if (f <= 1.0e-4f || a + 1 >= kNumDigiwaves) return v;
        if (goal.morph[i] > 0.0f) f = clamp01 ((f - 0.5f) * (1.0f + 63.0f * clamp01 (goal.morph[i])) + 0.5f);
        return lerp (v, bank.sample (a + 1, mip[i], phase), f);
    };

    for (int s = 0; s < n; ++s)
    {
        for (int i = 0; i < kNumOscs; ++i)
        {
            cur.inc[i] += delta.inc[i];
            cur.width[i] += delta.width[i];
            cur.level[i] += delta.level[i];
            cur.digi[i] += delta.digi[i];
        }
        cur.fmDepth += delta.fmDepth;

        // ---------------------------------------------------------------- oscilador 1 (mestre do sync)
        auto& o1 = osc_[0];
        const double inc1 = cur.inc[0], masterPhase = o1.phase;
        const float pure = fastSine (masterPhase);
        pureSine.add (pure);
        switch (o1.wave)
        {
            case Wave::Sine:
                o1.ring.add (kSineLevel * (fmOffset == 0.0 ? pure : fastSine (masterPhase + fmOffset)));
                if (cur.fmDepth > 0.0f)
                {
                    fmOffset += inc1 * (double) (cur.fmDepth * osc_[1].out);   // atraso de uma amostra, inaudivel
                    fmOffset -= std::floor (fmOffset);
                }
                o1.phase += inc1;
                if (o1.phase >= 1.0) o1.phase -= 1.0;
                break;
            case Wave::Digi:
                o1.ring.add (digiwave (0, o1.phase));
                o1.phase += inc1;
                if (o1.phase >= 1.0) o1.phase -= 1.0;
                break;
            case Wave::Triangle:
                o1.ring.add (valueAt (o1, 0, o1.phase, cur));
                advanceTriangle (o1, kernel, inc1);
                break;
            case Wave::Pulse:
            {
                const bool high = o1.phase < cur.width[0];
                if (high != o1.high) o1.ring.stepNow (kernel, high ? 2.0f : -2.0f);
                o1.ring.add (valueAt (o1, 0, o1.phase, cur));
                advancePulse (o1, kernel, inc1, cur.width[0], 0.0, 1.0);
                o1.high = o1.phase < cur.width[0];
                break;
            }
            default:   // Saw (e Off: a fase continua correndo, para o sync)
                if (o1.wave == Wave::Saw) { o1.ring.add ((float) (1.0 - 2.0 * o1.phase)); advanceSaw (o1, kernel, inc1, 0.0, 1.0); }
                else { o1.phase += inc1; if (o1.phase >= 1.0) o1.phase -= 1.0; }
                break;
        }
        const bool masterWrapped = o1.phase < masterPhase;
        const double wrapTime = masterWrapped ? std::min (std::max (1.0 - o1.phase / inc1, 0.0), 1.0) : 0.0;
        o1.out = o1.ring.pop();

        // ---------------------------------------------------------------- osciladores 2 e 3
        for (int i = 1; i < kNumOscs; ++i)
        {
            auto& o = osc_[(size_t) i];
            const double inc = cur.inc[i];
            switch (o.wave)
            {
                case Wave::Off:
                    o.phase += inc;
                    if (o.phase >= 1.0) o.phase -= 1.0;
                    break;
                case Wave::Digi:
                    o.ring.add (digiwave (i, o.phase));
                    o.phase += inc;
                    if (o.phase >= 1.0) o.phase -= 1.0;
                    break;
                case Wave::Triangle:
                    o.ring.add (valueAt (o, i, o.phase, cur));
                    advanceTriangle (o, kernel, inc);
                    break;
                case Wave::Saw:
                    o.ring.add ((float) (1.0 - 2.0 * o.phase));
                    advanceSaw (o, kernel, inc, 0.0, 1.0);
                    break;
                case Wave::SyncSaw:
                    o.ring.add ((float) (1.0 - 2.0 * o.phase));
                    if (masterWrapped)
                    {
                        advanceSaw (o, kernel, inc, 0.0, wrapTime);
                        o.ring.step (kernel, (float) (2.0 * o.phase), (float) wrapTime);   // do valor atual para +1
                        o.phase = 0.0;
                        advanceSaw (o, kernel, inc, wrapTime, 1.0);
                    }
                    else advanceSaw (o, kernel, inc, 0.0, 1.0);
                    break;
                case Wave::Pulse:
                case Wave::Ring:
                case Wave::SyncPulse:
                {
                    const double w = cur.width[i];
                    const bool high = o.phase < w;
                    if (high != o.high) o.ring.stepNow (kernel, high ? 2.0f : -2.0f);   // a largura mudou
                    o.ring.add (valueAt (o, i, o.phase, cur));
                    if (o.wave == Wave::SyncPulse && masterWrapped)
                    {
                        advancePulse (o, kernel, inc, w, 0.0, wrapTime);
                        if (o.phase >= w) o.ring.step (kernel, 2.0f, (float) wrapTime);
                        o.phase = 0.0;
                        advancePulse (o, kernel, inc, w, wrapTime, 1.0);
                    }
                    else advancePulse (o, kernel, inc, w, 0.0, 1.0);
                    o.high = o.phase < w;
                    break;
                }
                case Wave::Noise:
                {
                    float x = kNoisePeak * noiseRng.bi();
                    if (coloured)
                    {
                        noiseLow += (x - noiseLow) * noiseCoef;
                        x = goal.noiseColour < 0.0f ? noiseLow : x - noiseLow;
                    }
                    o.ring.add (x);
                    break;
                }
                default: break;
            }
            o.out = o.ring.pop();
            if (o.wave == Wave::Ring) o.out *= o1.out;     // oscilador 1 x onda quadrada do oscilador 2
        }

        mix[s] = osc_[0].out * cur.level[0] + osc_[1].out * cur.level[1] + osc_[2].out * cur.level[2];
        sine[s] = pureSine.pop();
    }
}

} // namespace es3
