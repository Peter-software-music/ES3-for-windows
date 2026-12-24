#include "Effects.h"

namespace es3
{

void Effects::prepare (double sampleRate)
{
    fs = sampleRate;
    int size = 1;
    while (size < (int) (0.030 * fs) + 8) size <<= 1;
    mask = size - 1;
    for (auto& c : ch) c.delay.assign ((size_t) size, 0.0f);
    gateStep = (float) (1.0 / (0.004 * fs));
    reset();
}

void Effects::reset()
{
    for (auto& c : ch)
    {
        std::fill (c.delay.begin(), c.delay.end(), 0.0f);
        c.toneState = c.dcIn = c.dcOut = c.feedback = 0.0f;
        for (auto& a : c.allpass) a = 0.0f;
    }
    writeIndex = 0;
    lfoPhase = 0.0;
    gate = 1.0f;
}

void Effects::setTargets (const EffectSettings& s, int length, int times)
{
    dist = distGoal;
    mod = modGoal;
    const float rate = (float) fs * (float) times;

    // ---- Distortion: 0 = desligada
    // O botao vai de 0 a 20 dB, como no ES2. O volume de saida cai com metade do ganho: foi o que deixou os presets
    // reais com distorcao tao fortes quanto os outros (veja docs/EFEITOS.md).
    distGoal.gain = dbToGain (kDistortionDb * clamp01 (s.distortion));
    classic = s.classic;
    distGoal.wet = clamp01 (s.distortion * 20.0f);
    distGoal.level = 1.0f / std::sqrt (distGoal.gain);
    distGoal.trim = 0.34f + 0.42f * clamp01 (s.distortion);
    distGoal.tone = 1.0f - std::exp (-2.0f * kPiF * std::min (toneHz (s.tone), 0.45f * (float) fs) / rate);
    const float step = (float) length / (0.005f * (float) fs);                // Soft <-> Hard em ~5 ms, sem estalo
    distGoal.hard = clamp01 (dist.hard + (s.hard ? step : -step));
    distActive = distGoal.wet > 0.0f || dist.wet > 0.0f;
    dcCoef = 1.0f - 2.0f * kPiF * 8.0f / rate;
    const float d = 1.0f / (float) (length * times);
    distStep = { (distGoal.gain - dist.gain) * d, (distGoal.wet - dist.wet) * d, (distGoal.tone - dist.tone) * d,
                 (distGoal.level - dist.level) * d, (distGoal.hard - dist.hard) * d, (distGoal.trim - dist.trim) * d };

    // ---- efeito de modulacao: Intensity 0 = desligado
    modGoal.wet = 0.5f * clamp01 (s.intensity * 4.0f);
    modGoal.depth = s.intensity;
    lfoStep = fxSpeedHz (s.speed) / fs;
    wantedType = s.type;
    modActive = modGoal.wet > 0.0f || mod.wet > 0.0f;
    const float r = 1.0f / (float) length;
    modStep = { (modGoal.wet - mod.wet) * r, (modGoal.depth - mod.depth) * r };
}

float Effects::distortOne (Channel& c, float x) const
{
    float y = 0.0f;
    if (dist.hard > 0.0f)
    {
        // "Hard": recorte abrupto, como um fuzz
        if (classic)
        {
            // recorte digital seguido de uma valvula empurrada: bordas retas, muitos harmonicos e um pouco de assimetria
            const float hot = dist.gain * std::sqrt (dist.gain) * 1.7f * x;
            const float clip = std::min (std::max (hot, -1.0f), 1.0f);
            constexpr float bias = 0.16f;
            y = dist.hard * dist.trim * (0.55f * clip + 0.62f * (fastTanh (1.9f * clip + 0.35f * std::min (std::max (hot, -2.0f), 2.0f) + bias) - fastTanh (bias)));
        }
        else
        {
            const float v = std::min (std::max (dist.gain * x, -1.0f), 1.0f);
            y = dist.hard * (v - 0.12f * v * v * v);
        }
    }
    if (dist.hard < 1.0f)
    {
        // "Soft": saturacao assimetrica, como uma valvula
        constexpr float bias = 0.22f;
        y += (1.0f - dist.hard) * 1.1f * (fastTanh (dist.gain * x + bias) - fastTanh (bias));
    }
    c.toneState += (y - c.toneState) * dist.tone;             // Tone: agudos do som distorcido
    c.dcOut = c.toneState - c.dcIn + dcCoef * c.dcOut;        // remove o nivel continuo da assimetria
    c.dcIn = c.toneState;
    return x + (c.dcOut * dist.level - x) * dist.wet;
}

float Effects::readDelay (const Channel& c, float samples) const
{
    const float pos = (float) writeIndex - samples;
    const int i = (int) std::floor (pos);
    const float f = pos - (float) i;
    const float a = c.delay[(size_t) ((i - 1) & mask)], b = c.delay[(size_t) (i & mask)],
                d = c.delay[(size_t) ((i + 1) & mask)], e = c.delay[(size_t) ((i + 2) & mask)];
    const float c1 = 0.5f * (d - a), c2 = a - 2.5f * b + 2.0f * d - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - d);
    return ((c3 * f + c2) * f + c1) * f + b;
}

float Effects::modulateOne (Channel& c, float x, float lfo)
{
    const float ms = (float) fs * 0.001f, wet = mod.wet * gate, depth = mod.depth;
    switch (type)
    {
        case ModFx::Chorus:
        {
            const float y = readDelay (c, (9.0f + 5.5f * depth * lfo) * ms);
            return x * (1.0f - 0.35f * wet) + y * wet * 1.3f;
        }
        case ModFx::Flanger:
        {
            const float y = readDelay (c, (0.45f + 5.0f * (0.15f + 0.85f * depth) * (0.5f + 0.5f * lfo)) * ms + 2.0f);
            c.delay[(size_t) writeIndex] += gate * (0.25f + 0.55f * depth) * fastTanh (y);
            return x * (1.0f - 0.35f * wet) + y * wet * 1.3f;
        }
        case ModFx::Phaser: default:
        {
            const float hz = 320.0f * fastExp2 (1.3f + 2.2f * (0.2f + 0.8f * depth) * lfo);
            const float t = fastTan (kPiF * std::min (hz / (float) fs, 0.45f)), a = (t - 1.0f) / (t + 1.0f);
            float v = x + (0.2f + 0.55f * depth) * fastTanh (c.feedback);
            for (auto& s : c.allpass)
            {
                const float y = a * v + s;
                s = v - a * y;
                v = y;
            }
            c.feedback = v;
            return x * (1.0f - 0.35f * wet) + v * wet * 1.3f;
        }
    }
}

void Effects::distort (float* left, float* right, int n)
{
    if (! distActive) return;
    for (int i = 0; i < n; ++i)
    {
        dist.gain += distStep.gain; dist.wet += distStep.wet; dist.tone += distStep.tone;
        dist.level += distStep.level; dist.hard += distStep.hard; dist.trim += distStep.trim;
        left[i] = distortOne (ch[0], left[i]);
        right[i] = distortOne (ch[1], right[i]);
    }
}

void Effects::modulate (float* left, float* right, int n)
{
    for (int i = 0; i < n; ++i)
    {
        mod.wet += modStep.wet; mod.depth += modStep.depth;

        if (type != wantedType)
        {
            gate -= gateStep;
            if (gate <= 0.0f)            // ja inaudivel: troca de efeito
            {
                type = wantedType;
                gate = 0.0f;
                for (auto& c : ch)
                {
                    c.feedback = 0.0f;
                    for (auto& a : c.allpass) a = 0.0f;
                }
            }
        }
        else if (gate < 1.0f) gate = std::min (1.0f, gate + gateStep);

        lfoPhase += lfoStep;
        if (lfoPhase >= 1.0) lfoPhase -= 1.0;

        // a linha de atraso e alimentada sempre: assim o efeito pode ser ligado no meio da nota sem estalo
        ch[0].delay[(size_t) writeIndex] = left[i];
        ch[1].delay[(size_t) writeIndex] = right[i];
        if (modActive)
        {
            // canais com o LFO defasado: abre o estereo a partir de um som central
            const double p = lfoPhase, q = p + (type == ModFx::Chorus ? 0.5 : 0.25), qq = q >= 1.0 ? q - 1.0 : q;
            auto triangle = [] (double x) { return (float) (x < 0.25 ? 4 * x : (x < 0.75 ? 2 - 4 * x : 4 * x - 4)); };
            auto rounded = [] (float t) { return t * (1.5f - 0.5f * t * t); };        // triangulo arredondado
            left[i] = modulateOne (ch[0], left[i], rounded (triangle (p)));
            right[i] = modulateOne (ch[1], right[i], rounded (triangle (qq)));
        }
        writeIndex = (writeIndex + 1) & mask;
    }
}

} // namespace es3
