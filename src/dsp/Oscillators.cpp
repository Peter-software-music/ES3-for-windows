#include "Oscillators.h"

namespace es3
{

// Niveis relativos medidos nas gravacoes de referencia (pico, com o dente de serra = 1).
static constexpr float kSineLevel = 0.77f;
static constexpr float kNoisePeak = 0.54f;      // ruido uniforme com valor eficaz de 0,31

static ES3_INLINE double wrap01 (double x)                 // parte fracionaria, tambem para valores negativos
{
    x -= (double) (std::int64_t) x;
    return x < 0.0 ? x + 1.0 : x;
}

// Pronta desde a abertura do programa: uma tabela criada no primeiro uso seria conferida a cada amostra.
static constexpr int kSineSize = 2048;
static const auto sineTable = []
{
    std::array<float, (size_t) kSineSize + 1> t {};
    for (int i = 0; i <= kSineSize; ++i) t[(size_t) i] = (float) std::sin (2.0 * kPi * i / kSineSize);
    return t;
}();

float fastSine (double phase)
{
    const double x = wrap01 (phase) * kSineSize;
    const int i = std::min ((int) x, kSineSize - 1);
    const float f = (float) (x - i);
    return sineTable[(size_t) i] + (sineTable[(size_t) i + 1] - sineTable[(size_t) i]) * f;
}

double sineSteps (double inc)
{
    double n = 64.0;
    while (n * inc < 0.36 && n < 4096.0) n *= 2.0;
    return n;
}

// Meio do degrau em que a fase cai quando a tabela tem so "steps" pontos e nenhuma interpolacao.
static ES3_INLINE double stepped (double phase, double steps) { return ((double) (std::int64_t) (wrap01 (phase) * steps) + 0.5) / steps; }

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
    for (auto& o : osc_) { o.phase = 0.0; o.ring.clear(); o.out = 0.0f; o.jumped = false; o.jumpLeft = 0; }
    fmOffset = 0.0;
    lastModulator = noiseLow = 0.0f;
}

// Valor "ideal" da forma, usado para corrigir saltos de fase.
float OscillatorBank::valueAt (const Osc& o, int i, double p, const OscTargets& t) const
{
    switch (o.wave)
    {
        case Wave::Saw: case Wave::SyncSaw: return (float) (1.0 - 2.0 * p) + imported (i, p);
        case Wave::Pulse: case Wave::SyncPulse: case Wave::Ring:
            return (p < t.width[i] ? 1.0f : -1.0f) - (2.0f * t.width[i] - 1.0f) + imported (i, p);      // sem nivel continuo
        case Wave::Triangle: return (float) (p < 0.25 ? 4.0 * p : (p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0)) + imported (i, p);
        default: return 0.0f;
    }
}

// Qual onda basica importada corresponde a forma atual. A do pulso so vale na largura em que foi gravada.
void OscillatorBank::findBasic (int i, const OscTargets& t)
{
    auto& o = osc_[(size_t) i];
    o.basic = -1;
    o.share = 1.0f;
    auto use = [&o] (BasicWave w) { o.basic = (int) w; };
    switch (o.wave)
    {
        case Wave::Sine: use (BasicWave::Sine); break;
        case Wave::Triangle: use (BasicWave::Triangle); break;
        case Wave::Saw: case Wave::SyncSaw: use (BasicWave::Saw); break;
        case Wave::Pulse: case Wave::SyncPulse:
        {
            const bool third = i == 0 && t.width[i] < 0.415f;
            use (third ? BasicWave::Pulse : BasicWave::Square);
            o.share = clamp01 (1.0f - 20.0f * std::fabs (t.width[i] - (third ? 1.0f / 3.0f : 0.5f)));
            break;
        }
        default: break;
    }
    if (tables.basic != nullptr && o.basic >= 0 && ! tables.basic->has ((BasicWave) o.basic)) o.basic = -1;
}

void OscillatorBank::setWave (int i, Wave w)
{
    auto& o = osc_[(size_t) i];
    if (w == o.wave) return;
    o.wave = w;
    o.jumped = true;
    if (! usesRing (w)) return;
    o.high = o.phase < cur.width[i];
    o.ring.clear();
    for (int ago = 1; ago <= BlepRing::kDelay; ++ago) o.ring.setPast (ago, valueAt (o, i, wrap01 (o.phase - ago * cur.inc[i]), cur));
}

double OscillatorBank::startPhase (OscStart mode, int i, const OscTargets& t, Random& rng, const WaveTables& waves) const
{
    const auto wave = osc_[(size_t) i].wave;

    // osciladores sincronizados acompanham a fase do oscilador 1 desde o inicio
    if (i > 0 && (wave == Wave::SyncSaw || wave == Wave::SyncPulse))
        return wrap01 (t.inc[0] > 0.0 ? osc_[0].phase * t.inc[i] / t.inc[0] : 0.0);
    if (mode == OscStart::Free) return rng.uni();

    const bool hard = mode == OscStart::Hard;
    switch (wave)
    {
        case Wave::Saw: return hard ? 0.0 : 0.5;
        case Wave::Triangle: case Wave::Sine: return hard ? 0.25 : 0.0;
        case Wave::Digi: return hard ? waves.digi[(size_t) i]->peakPhase ((int) (t.digi[i] + 0.5f)) : 0.0;
        default: return 0.0;      // pulsos: a borda de subida
    }
}

void OscillatorBank::start (OscStart mode, const OscTargets& t, Random& rng, const BlepKernel& kernel, const WaveTables& waves, bool twice)
{
    tables = waves;
    for (int i = 0; i < kNumOscs; ++i)
    {
        auto& o = osc_[(size_t) i];
        o.phase = startPhase (mode, i, t, rng, waves);
        findBasic (i, t);
        o.high = o.phase < t.width[i];
        o.ring.clear();
        o.out = 0.0f;
        o.jumped = false;
        o.jumpLeft = 0;
    }
    fmOffset = 0.0;
    lastModulator = 0.0f;
    cur = goal = t;
    delta = OscTargets();
    for (auto& w : delta.width) w = 0.0f;
    position = 0;
    lag = (double) BlepRing::kDelay + (twice ? HalfbandUp::kDelay : 0.0);
    setHighPass();

    // Enche as filas: a primeira amostra da nota ja sai na fase escolhida, sem atraso. O FM comeca depois.
    float unused[BlepRing::kDelay];
    process (kernel, waves, BlepRing::kDelay, { unused, nullptr, nullptr });
    fmOffset = 0.0;
    position = 0;
}

void OscillatorBank::restart (OscStart mode, const OscTargets& t, Random& rng, const BlepKernel& kernel, const WaveTables& waves)
{
    if (mode == OscStart::Free) return;       // as fases seguem livres
    tables = waves;
    for (int i = 0; i < kNumOscs; ++i)
    {
        auto& o = osc_[(size_t) i];
        const float before = valueAt (o, i, o.phase, t);
        o.phase = startPhase (mode, i, t, rng, waves);
        o.high = o.phase < t.width[i];
        if (usesRing (o.wave)) o.ring.stepNow (kernel, valueAt (o, i, o.phase, t) - before, 0);
        else o.jumped = o.wave != Wave::Noise;
    }
    fmOffset = 0.0;
}

// Avancam a fase durante a parte t0..t1 da amostra s (o sync divide a amostra em duas partes).
void OscillatorBank::advanceSaw (Osc& o, const BlepKernel& k, double inc, int s, double t0, double t1)
{
    o.phase += inc * (t1 - t0);
    if (o.phase >= 1.0)
    {
        o.phase -= 1.0;
        o.ring.step (k, 2.0f, s, (float) (t1 - o.phase / inc));
    }
}

void OscillatorBank::advancePulse (Osc& o, const BlepKernel& k, double inc, double w, int s, double t0, double t1)
{
    const double p = o.phase;
    double q = p + inc * (t1 - t0);
    if (p < w && q >= w) o.ring.step (k, -2.0f, s, (float) (t0 + (w - p) / inc));
    if (q >= 1.0)
    {
        q -= 1.0;
        o.ring.step (k, 2.0f, s, (float) (t1 - q / inc));
        if (q >= w) o.ring.step (k, -2.0f, s, (float) (t1 - (q - w) / inc));
    }
    o.phase = q;
}

void OscillatorBank::advanceTriangle (Osc& o, const BlepKernel& k, double inc, int s)
{
    const double p = o.phase, q = p + inc;
    const float ds = (float) (8.0 * inc);
    if (p < 0.25 && q >= 0.25) o.ring.ramp (k, -ds, s, (float) ((0.25 - p) / inc));
    if (p < 0.75 && q >= 0.75) o.ring.ramp (k, ds, s, (float) ((0.75 - p) / inc));
    if (q >= 1.25) o.ring.ramp (k, -ds, s, (float) ((1.25 - p) / inc));
    o.phase = q >= 1.0 ? q - 1.0 : q;
}

void OscillatorBank::setHighPass()
{
    for (int i = 0; i < kNumOscs; ++i)
    {
        auto& o = osc_[(size_t) i];
        const bool sync = o.wave == Wave::SyncSaw || o.wave == Wave::SyncPulse;      // a nota e a do oscilador 1
        o.highPass = BlepRing::highPassFor ((float) goal.inc[sync ? 0 : i]);
    }
}

void OscillatorBank::setTargets (const OscTargets& next, int length, float digiLimit, double sampleRate)
{
    cur = goal;
    goal = next;
    position = 0;
    const float r = 1.0f / (float) length;
    for (int i = 0; i < kNumOscs; ++i)
    {
        delta.inc[i] = (goal.inc[i] - cur.inc[i]) * r;
        delta.width[i] = (goal.width[i] - cur.width[i]) * r;
        delta.level[i] = (goal.level[i] - cur.level[i]) * r;
        delta.digi[i] = (goal.digi[i] - cur.digi[i]) * r;
        osc_[(size_t) i].ring.rest();
        mip[i] = DigiwaveBank::mipFor (goal.inc[i], digiLimit);
        basicMip[i] = BasicWaves::mipFor (goal.inc[i], digiLimit);
        steps[i] = sineSteps (goal.inc[i]);
        findBasic (i, goal);
    }
    delta.fmDepth = (goal.fmDepth - cur.fmDepth) * r;
    setHighPass();

    // filtro de um polo que colore o ruido: 18 Hz .. 18 kHz nos dois sentidos
    coloured = std::fabs (goal.noiseColour) > 1.0e-3f;
    if (coloured)
    {
        const double c = clamp01 (std::fabs (goal.noiseColour));
        const double fc = goal.noiseColour < 0.0f ? 18000.0 * std::pow (0.001, c) : 18.0 * std::pow (1000.0, c);
        noiseCoef = (float) (1.0 - std::exp (-2.0 * kPi * std::min (fc, 0.49 * sampleRate) / sampleRate));
    }
}

float OscillatorBank::digiwave (int i, double phase, float where, float digital) const
{
    const auto& bank = *tables.digi[(size_t) i];
    auto read = [&] (int wave)
    {
        const float v = bank.sample (wave, mip[i], phase);
        return digital > 0.0f && bank.isSine (wave) ? lerp (v, bank.sample (wave, mip[i], stepped (phase, steps[i])), digital) : v;
    };
    const int last = bank.count() - 1;
    const float pos = std::min (std::max (where, 0.0f), (float) last);
    const int a = (int) pos;
    float f = pos - (float) a;
    const float v = read (a);
    if (f <= 1.0e-4f || a >= last) return v;
    if (goal.morph[i] > 0.0f) f = clamp01 ((f - 0.5f) * (1.0f + 63.0f * clamp01 (goal.morph[i])) + 0.5f);
    return lerp (v, read (a + 1), f);
}

// Depois de uma mudanca brusca, a diferenca para a ultima amostra desaparece em kDelay amostras.
void OscillatorBank::smoothJump (Osc& o, float* out, int n)
{
    if (o.jumped)
    {
        o.jumped = false;
        o.jump = o.out - out[0];
        o.jumpLeft = BlepRing::kDelay;
    }
    for (int s = 0; s < n && o.jumpLeft > 0; ++s, --o.jumpLeft)
    {
        const float t = (float) o.jumpLeft / (float) BlepRing::kDelay;
        out[s] += o.jump * t * t * (3.0f - 2.0f * t);
    }
}

// Oscilador 1: gera a forma, as fases ja descontadas do atraso e os instantes em que o ciclo recomeca (sync).
void OscillatorBank::runMaster (const BlepKernel& kernel, int n, float* out, double* heard, double* wrapAt)
{
    auto& o = osc_[0];
    for (int s = 0; s < n; ++s)
    {
        const double inc = now (cur.inc[0], delta.inc[0], s), before = o.phase;
        heard[s] = before - lag * inc;
        switch (o.wave)
        {
            case Wave::Triangle:
                o.ring.add (s, valueAt (o, 0, before, cur));
                advanceTriangle (o, kernel, inc, s);
                break;
            case Wave::Pulse:
                pulse (o, 0, kernel, inc, s, -1.0);
                break;
            case Wave::Saw:
                o.ring.add (s, (float) (1.0 - 2.0 * before) + imported (0, before));
                advanceSaw (o, kernel, inc, s, 0.0, 1.0);
                break;
            default:        // senoide, Digiwave e desligado: so a fase corre
                out[s] = o.wave == Wave::Digi ? digiwave (0, wrap01 (heard[s]), now (cur.digi[0], delta.digi[0], s), kernel.digital()) : 0.0f;
                o.phase += inc;
                if (o.phase >= 1.0) o.phase -= 1.0;
                break;
        }
        wrapAt[s] = o.phase < before ? std::min (std::max (1.0 - o.phase / inc, 0.0), 1.0) : -1.0;
    }
    if (usesRing (o.wave)) o.ring.read (out, n, o.highPass);
}

// Uma amostra de pulso; restart >= 0 e o instante em que o sync recomeca o ciclo.
void OscillatorBank::pulse (Osc& o, int i, const BlepKernel& kernel, double inc, int s, double restart)
{
    const float w = now (cur.width[i], delta.width[i], s);
    const bool high = o.phase < w;
    if (high != o.high) o.ring.stepNow (kernel, high ? 2.0f : -2.0f, s);          // a largura mudou
    o.ring.add (s, (high ? 1.0f : -1.0f) - (2.0f * w - 1.0f) + imported (i, o.phase));
    if (restart >= 0.0)
    {
        advancePulse (o, kernel, inc, w, s, 0.0, restart);
        const float height = (o.phase >= w ? 2.0f : 0.0f) + imported (i, 0.0) - imported (i, o.phase);
        if (height != 0.0f) o.ring.step (kernel, height, s, (float) restart);
        o.phase = 0.0;
        advancePulse (o, kernel, inc, w, s, restart, 1.0);
    }
    else advancePulse (o, kernel, inc, w, s, 0.0, 1.0);
    o.high = o.phase < w;
}

void OscillatorBank::runSlave (int i, const BlepKernel& kernel, int n, float* out, const double* wrapAt)
{
    auto& o = osc_[(size_t) i];
    for (int s = 0; s < n; ++s)
    {
        const double inc = now (cur.inc[i], delta.inc[i], s);
        switch (o.wave)
        {
            case Wave::Triangle:
                o.ring.add (s, valueAt (o, i, o.phase, cur));
                advanceTriangle (o, kernel, inc, s);
                break;
            case Wave::Saw:
            case Wave::SyncSaw:
                o.ring.add (s, (float) (1.0 - 2.0 * o.phase) + imported (i, o.phase));
                if (o.wave == Wave::SyncSaw && wrapAt[s] >= 0.0)
                {
                    advanceSaw (o, kernel, inc, s, 0.0, wrapAt[s]);
                    o.ring.step (kernel, (float) (2.0 * o.phase) + imported (i, 0.0) - imported (i, o.phase), s, (float) wrapAt[s]);      // do valor atual para o do inicio
                    o.phase = 0.0;
                    advanceSaw (o, kernel, inc, s, wrapAt[s], 1.0);
                }
                else advanceSaw (o, kernel, inc, s, 0.0, 1.0);
                break;
            case Wave::Pulse:
            case Wave::Ring:
                pulse (o, i, kernel, inc, s, -1.0);
                break;
            case Wave::SyncPulse:
                pulse (o, i, kernel, inc, s, wrapAt[s]);
                break;
            case Wave::Noise:
            {
                float x = kNoisePeak * noiseRng.bi();
                if (coloured)
                {
                    noiseLow += (x - noiseLow) * noiseCoef;
                    x = goal.noiseColour < 0.0f ? noiseLow : x - noiseLow;
                }
                out[s] = x;
                break;
            }
            default:        // Digiwave e desligado
                out[s] = o.wave == Wave::Digi ? digiwave (i, wrap01 (o.phase - lag * inc), now (cur.digi[i], delta.digi[i], s), kernel.digital()) : 0.0f;
                o.phase += inc;
                if (o.phase >= 1.0) o.phase -= 1.0;
                break;
        }
    }
    if (usesRing (o.wave)) o.ring.read (out, n, o.highPass);
}

// Oscilador 1 em senoide, com FM pelo oscilador 2. Se o oscilador 2 esta em Ring, ele e multiplicado aqui, amostra
// por amostra, porque um depende do outro. O modulador age com uma amostra de atraso, inaudivel. O aliasing da senoide e a
// diferenca para a leitura em degraus, sempre na taxa normal; em HQ ele vai separado ("rough"), para nao dobrar de menos.
void OscillatorBank::runSine (const BlepKernel& kernel, int n, const double* heard, float* carrier, float* modulator, float* twice, float* rough)
{
    const bool ring = osc_[1].wave == Wave::Ring, fm = cur.fmDepth > 0.0f || goal.fmDepth > 0.0f;
    const bool other = tables.basic != nullptr && osc_[0].basic >= 0;                 // senoide importada
    const float digital = kSineLevel * kernel.digital();
    auto sine = [this, other] (double phase) { return kSineLevel * (other ? fastSine (phase) + imported (0, wrap01 (phase)) : fastSine (phase)); };
    if (! fm) fmOffset = wrap01 (fmOffset);
    for (int s = 0; s < n; ++s)
    {
        const double inc = now (cur.inc[0], delta.inc[0], s), phase = heard[s] + fmOffset;
        const float v = sine (phase), extra = digital > 0.0f ? digital * (fastSine (stepped (phase, steps[0])) - fastSine (phase)) : 0.0f;
        carrier[s] = v + (twice == nullptr ? extra : 0.0f);
        rough[s] = extra;
        if (ring) modulator[s] *= v + extra;
        const float m = modulator[s];
        const double depth = fm ? inc * (double) now (cur.fmDepth, delta.fmDepth, s) : 0.0;
        if (twice != nullptr)
        {
            // entre duas amostras, o modulador e uma reta: a fase do meio sai da integral exata
            twice[2 * s] = v;
            twice[2 * s + 1] = sine (phase + 0.5 * inc + depth * (0.375 * lastModulator + 0.125 * m));
            fmOffset += depth * 0.5 * (lastModulator + m);
        }
        else fmOffset += depth * m;
        lastModulator = m;
        if (fm) fmOffset = wrap01 (fmOffset);
    }
}

void OscillatorBank::process (const BlepKernel& kernel, const WaveTables& waves, int n, const Output& to)
{
    tables = waves;
    float out[kNumOscs][kMaxTick], rough[kMaxTick];
    double heard[kMaxTick], wrapAt[kMaxTick];

    runMaster (kernel, n, out[0], heard, wrapAt);
    for (int i = 1; i < kNumOscs; ++i)
    {
        runSlave (i, kernel, n, out[i], wrapAt);
        smoothJump (osc_[(size_t) i], out[i], n);
    }

    auto& o1 = osc_[0];
    if (to.sine != nullptr)
    {
        if (to.twice == nullptr) for (int s = 0; s < n; ++s) to.sine[s] = fastSine (heard[s]);
        else for (int s = 0; s < n; ++s)
        {
            to.sine[2 * s] = fastSine (heard[s]);
            to.sine[2 * s + 1] = fastSine (heard[s] + 0.5 * now (cur.inc[0], delta.inc[0], s));
        }
    }
    if (o1.wave == Wave::Sine) runSine (kernel, n, heard, out[0], out[1], to.twice, rough);
    else if (osc_[1].wave == Wave::Ring) for (int s = 0; s < n; ++s) out[1][s] *= out[0][s];      // oscilador 1 x quadrada do 2

    if (to.twice != nullptr)
    {
        if (o1.wave == Wave::Sine)
        {
            // o salto (se houver) e corrigido na taxa normal e repetido nas amostras do meio
            float fix[kMaxTick] {};
            for (int s = 0; s < n; ++s) fix[s] = out[0][s];
            smoothJump (o1, fix, n);
            for (int s = 0; s < n; ++s)
            {
                const float level = now (cur.level[0], delta.level[0], s), d = fix[s] - out[0][s];
                to.twice[2 * s] = (to.twice[2 * s] + d) * level;
                to.twice[2 * s + 1] = (to.twice[2 * s + 1] + d) * (level + 0.5f * delta.level[0]);
                out[0][s] = rough[s];
                if (s == n - 1) o1.out = fix[s];
            }
        }
        else
        {
            for (int s = 0; s < 2 * n; ++s) to.twice[s] = 0.0f;
            smoothJump (o1, out[0], n);
            o1.out = out[0][n - 1];
        }
    }
    else
    {
        smoothJump (o1, out[0], n);
        o1.out = out[0][n - 1];
    }
    osc_[1].out = out[1][n - 1];
    osc_[2].out = out[2][n - 1];

    for (int s = 0; s < n; ++s)
        to.mix[s] = out[0][s] * now (cur.level[0], delta.level[0], s) + out[1][s] * now (cur.level[1], delta.level[1], s)
                  + out[2][s] * now (cur.level[2], delta.level[2], s);
    position += n;
}

} // namespace es3
