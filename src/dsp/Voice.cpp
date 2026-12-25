#include "Voice.h"

namespace es3
{

void Voice::prepare (std::uint32_t seed)
{
    rng = Random (seed);
    lfo1.seed (rng.next());
    oscs.prepare (rng.next());
    filters.reset();
    env1.reset(); env2.reset(); env3.reset();
    state = State::Free;
}

// ---------------------------------------------------------------------------------- eventos
void Voice::setPitchTarget (const Shared& s, int note, bool glide, bool newNote)
{
    currentNote = note;
    glideLeft = glide ? s[P::Glide] * 0.001 : 0.0;
    if (glideLeft <= 0.0) pitchNow = note;
    if (newNote) random1 = rng.bi();
    random2Target = rng.bi();
    if (glideLeft <= 0.0) random2 = random2Target;
}

float Voice::click (const Shared& s, bool newVoice)
{
    const auto mode = (OscStart) s.integer (P::OscStart);
    const float instant = clamp01 (1.0f - times (s, 3).attack / tuning::clickAttack);
    punch = mode == OscStart::Hard ? tuning::hardPunch * instant : 0.0f;
    if (punch > 0.0f) punchStep = std::exp (-1.0f / (tuning::punchSeconds * (float) (s.twice ? 2.0 * s.sampleRate : s.sampleRate)));
    if (! newVoice || mode == OscStart::Soft) return 0.0f;
    return instant * (mode == OscStart::Hard ? tuning::hardOpening : tuning::freeOpening);
}

void Voice::start (const Shared& s, const NoteStart& n)
{
    info = n;
    velocity = n.velocity;
    pitchNow = n.glideFrom;
    setPitchTarget (s, n.note, n.glide, true);

    state = State::Playing;
    isReleased = pedalHeld = false;
    fade = 1.0f; fadeStep = 0.0f;
    lfoAge = 0.0f;
    lfo1.restart();
    env1.reset(); env2.reset(); env3.reset();
    env1.trigger (true); env2.trigger (true); env3.trigger (true);
    vector.start (s.vector);

    // valores no instante zero, sem interpolar a partir da nota que ocupava esta voz
    m.fill (0.0f);
    evaluate (s);
    makeTargets (s);
    for (int i = 0; i < kNumOscs; ++i) oscs.setWave (i, s.waves[i]);
    oscs.start ((OscStart) s.integer (P::OscStart), oscTarget, rng, s.kernel, s.tables, s.twice);
    up.clear();

    // Flt Reset: todos os filtros partem do mesmo impulso, e a auto-oscilacao comeca igual em cada nota.
    // Sem ele, a oscilacao cresce a partir de um residuo aleatorio minusculo.
    filters.reset (s.on (P::FltReset) ? 0.25f : 1.0e-4f * rng.bi());
    filters.snapTo (filterTarget, (float) (s.twice ? 2.0 * s.sampleRate : s.sampleRate));
    amp = ampGoal = { 0.0f, 0.0f, ampTarget.sine };
    ampStep = {};
    opening = click (s, true);
    settling = opening > 0.0f;
}

void Voice::retrigger (const Shared& s, int note, float newVelocity, bool glide)
{
    velocity = newVelocity;
    setPitchTarget (s, note, glide, true);
    isReleased = pedalHeld = false;
    lfoAge = 0.0f;
    lfo1.restart();
    env1.trigger (false); env2.trigger (false); env3.trigger (false);      // partem do nivel atual, sem estalo
    vector.start (s.vector);
    oscs.restart ((OscStart) s.integer (P::OscStart), oscTarget, rng, s.kernel, s.tables);
    click (s, false);
}

void Voice::slideTo (const Shared& s, int note, bool glide) { setPitchTarget (s, note, glide, false); }

void Voice::release()
{
    if (isReleased) return;
    isReleased = true;
    pedalHeld = false;
    env1.release(); env2.release(); env3.release();
    vector.release();
}

void Voice::kill (const Shared& s)
{
    if (state != State::Playing) return;
    state = State::Dying;
    fadeStep = (float) (1.0 / (0.003 * s.sampleRate * (s.twice ? 2.0 : 1.0)));
}

// ---------------------------------------------------------------------------------- modulacao
EnvTimes Voice::times (const Shared& s, int which) const
{
    const int base = P::env23 (which, 0);
    const bool two = which == 2;
    const float all = scaledTargetFactor (mod (two ? Target::Env2Time : Target::Env3Time));
    EnvTimes t;
    // o ataque vai do tempo "velocidade minima" ao tempo "velocidade maxima"
    t.attack = lerp (s[base + P::EAtkMax], s[base + P::EAtkMin], velocity) * 0.001f * all
             * scaledTargetFactor (mod (two ? Target::Env2Atck : Target::Env3Atck));
    t.decay = s[base + P::EDec] * 0.001f * all * scaledTargetFactor (mod (two ? Target::Env2Dec : Target::Env3Dec));
    t.sustain = s[base + P::ESus];
    t.sustainTime = s[base + P::ESusTime];
    t.sustainScale = all;
    t.release = s[base + P::ERel] * 0.001f * all * scaledTargetFactor (mod (two ? Target::Env2Rel : Target::Env3Rel));
    return t;
}

void Voice::evaluate (const Shared& s)
{
    source = s.source;
    auto set = [this] (Source which, float v) { source[(size_t) which] = v; };

    // LFO 1: "EG" positivo = entra aos poucos; negativo = desaparece aos poucos
    float eg = 1.0f;
    const float egPos = s[P::Lfo1Eg];
    if (std::fabs (egPos) >= 0.01f)
    {
        const float t = lfoAge / std::max (0.001f, timeFromPosition (std::fabs (egPos)) * 0.001f);
        eg = egPos > 0.0f ? clamp01 (t) : clamp01 (1.0f - t);
    }
    const bool dc = s[P::Lfo1Rate] <= 0.001f;         // LFO parado: nivel constante
    set (Source::Lfo1, eg * (dc ? 1.0f : lfo1.value ((LfoWave) s.integer (P::Lfo1Wave), mod (Target::Lfo1Asym), mod (Target::Lfo1Curve))));

    if (! s.globalEnv1) set (Source::Env1, env1.value());
    set (Source::Env2, env2.value() * (1.0f - s[P::Env2Vel] * (1.0f - velocity)));
    set (Source::Env3, env3.value() * (1.0f - s[P::Env3Vel] * (1.0f - velocity)));

    const auto& pos = s.solo ? s.vector.points[s.soloPoint] : vector.value();
    const auto& fixed = s.vector.points[0];
    set (Source::PadX, s.vectorXY ? pos.padX : fixed.padX);
    set (Source::PadY, s.vectorXY ? pos.padY : fixed.padY);
    set (Source::Kybd, std::min (std::max ((float) (currentNote - 60) / 60.0f, -1.0f), 1.0f));
    set (Source::Velo, velocity);
    const float touch = std::max (source[(size_t) Source::Touch], s.polyTouch[(size_t) currentNote]);
    set (Source::Touch, touch);
    set (Source::WhlTouch, std::min (1.0f, source[(size_t) Source::ModWhl] + touch));
    set (Source::RndN01, random1);
    set (Source::RndN02, random2);

    m.fill (0.0f);
    for (int i = 0; i < s.numRoutes; ++i)
    {
        const auto& r = s.routes[i];
        float amount = r.lo;
        if (r.via != Source::Off)
        {
            float v = source[(size_t) r.via];
            if (r.viaInverted) v = isSourceBipolar (r.via) ? -v : 1.0f - v;
            amount += (r.hi - r.lo) * v;
        }
        m[(size_t) r.target] += amount * source[(size_t) r.source];
    }
}

void Voice::makeTargets (const Shared& s)
{
    // ------------------------------------------------------------------ afinacao
    // CBD: compensa a desafinacao para que os batimentos fiquem parecidos em todo o teclado (referencia: C3)
    const float cbd = s[P::Cbd] * 0.25f;
    const float beat = cbd > 0.0f ? fastExp2 (-cbd * (float) (pitchNow - 60.0) / 12.0f) : 1.0f;
    const float analog = s[P::Analog], spread = tuning::analogCents * analog;
    const double common = pitchNow + s.bend + s[P::Transpose]
                        + 0.01 * (double) (s[P::Tune] + mod (Target::Pitch123) + spread * (info.random + info.detune));
    const float detune = tuning::detuneCents * mod (Target::Detune) * beat;
    for (int i = 0; i < kNumOscs; ++i)
    {
        const float cents = s[P::osc (i, P::OFine)] * beat + mod ((Target) ((int) Target::Pitch1 + i))
                          + (i == 0 ? 0.0f : (i == 1 ? detune : -detune));
        const double note = common + s[P::osc (i, P::OCoarse)] + 0.01 * (double) cents;
        if (note != tuned[i].note) tuned[i] = { note, noteToHz (note) };
        oscTarget.inc[i] = std::min (std::max (tuned[i].hz / s.sampleRate, 1.0e-7), 0.49);
    }

    // ------------------------------------------------------------------ formas de onda
    for (int i = 0; i < kNumOscs; ++i)
    {
        const float wave = s[P::osc (i, P::OWave)];
        const float shift = mod (Target::OscWaves) + mod ((Target) ((int) Target::Osc1Wave + i));
        const float shiftB = mod (Target::OscWaveB) + mod ((Target) ((int) Target::Osc1WaveB + i));
        const auto last = (float) (s.tables.digi[(size_t) i]->count() - 1);        // a modulacao percorre o banco inteiro
        oscTarget.digi[i] = std::min (std::max (s[P::osc (i, P::ODigi)] - 1.0f + shift * last, 0.0f), last);
        oscTarget.morph[i] = shiftB;
        if (i == 0)
        {
            // quadrada = 50%, pulso = 33,3% (medido nas gravacoes)
            const float base = (int) (wave + 0.5f) == (int) Osc1Shape::Pulse ? 1.0f / 3.0f : 0.5f;
            oscTarget.width[0] = std::min (std::max (base - 0.49f * shift, 0.01f), 0.99f);
            const float f = clamp01 (clamp01 ((wave - kOsc1ContinuousStart) / (kWaveMax - kOsc1ContinuousStart)) + shift);
            oscTarget.fmDepth = s.waves[0] == OscillatorBank::Wave::Sine
                                    ? tuning::fmIndex * f * f * (1.0f + 7.0f * clamp01 (shiftB)) : 0.0f;
        }
        else
        {
            const float w = clamp01 ((wave - kOsc23ContinuousStart) / (kWaveMax - kOsc23ContinuousStart)) + shift;
            oscTarget.width[i] = std::min (std::max (0.5f - 0.49f * w, 0.01f), 0.99f);
        }
    }
    for (int l = 0; l < kNumLayers; ++l) oscTarget.layer[l] = s[P::LayerTriangle + l];
    oscTarget.bright = s.classic;
    oscTarget.noiseColour = std::min (std::max (mod (Target::OscWaves) + mod (Target::Osc3Wave), -1.0f), 1.0f);

    // ------------------------------------------------------------------ triangulo de mistura
    const auto& mix = s.solo ? s.vector.points[s.soloPoint] : (s.vectorMix ? vector.value() : s.vector.points[0]);
    const auto w = mixWeights (mix.mixX, mix.mixY);
    const float scale = s.oscScaleRouted ? 4.0f * clamp01 (mod (Target::OscLScle)) : 1.0f;     // 0 = mudo, 1 = +12 dB
    for (int i = 0; i < kNumOscs; ++i)
        oscTarget.level[i] = s.on (P::osc (i, P::OOn)) ? scale * clamp01 (w[(size_t) i] + mod ((Target) ((int) Target::Osc1Levl + i))) : 0.0f;

    // ------------------------------------------------------------------ filtros
    const float drift = s.analogCut * info.randomCut;
    auto& f = filterTarget;
    f.on = s.on (P::FltOn);
    f.series = s.on (P::FltSeries);
    f.fat = s.on (P::Flt2Fat);
    f.classic = s.classic;
    f.mode1 = (Filter1Mode) s.integer (P::Flt1Mode);
    f.slope2 = s.integer (P::Flt2Slope);
    f.blend = std::min (std::max (s[P::FltBlend] + mod (Target::FltBlend), -1.0f), 1.0f);
    f.drive = s[P::FltDrive];
    f.cut1 = s.cut[0] + drift + mod (Target::Cutoff1) + mod (Target::Cut12) + mod (Target::Cut1Inv2);
    f.cut2 = s.cut[1] + drift + mod (Target::Cutoff2) + mod (Target::Cut12) - mod (Target::Cut1Inv2);
    f.res1 = clamp01 (s[P::Flt1Res] + mod (Target::Reso1));
    f.res2 = clamp01 (s[P::Flt2Res] + mod (Target::Reso2));
    f.fm = clamp01 (s[P::Flt2Fm] + mod (Target::LpfFm));
    f.drift = drift;
    for (int i : { 0, 1 }) { f.knob[i] = s.cut[i]; f.band[i] = (ResonanceBand) s.integer (P::Flt1Band + i); }

    // ------------------------------------------------------------------ estagio dinamico
    ampTarget.sine = clamp01 (s[P::SineLevel] + mod (Target::SineLev1));
    const float gain = tuning::voiceGain * source[(size_t) Source::Env3] * std::min (std::max (1.0f + mod (Target::Amp), 0.0f), 4.0f)
                     * (1.0f - s[P::VelVolume] * (1.0f - velocity * velocity));
    const float pan = std::min (std::max (tuning::unisonPan * info.pan + mod (Target::Pan) + s[P::VelPan] * (2.0f * velocity - 1.0f), -1.0f), 1.0f);
    ampTarget.left = gain * std::min (1.0f, 1.0f - pan);
    ampTarget.right = gain * std::min (1.0f, 1.0f + pan);
}

// ---------------------------------------------------------------------------------- audio
void Voice::control (const Shared& s, int n)
{
    const float dt = (float) ((double) n / s.sampleRate);

    lfoAge += dt;
    lfo1.advance (s.lfo1Hz * scaledTargetFactor (mod (Target::Lfo1Rate)) * dt);
    const float attack1 = lerp (s[P::Env1AtkMax], s[P::Env1AtkMin], velocity) * 0.001f;
    env1.advance (attack1, s[P::Env1Dec] * 0.001f, s.on (P::Env1Release), dt);
    env2.advance (times (s, 2), dt);
    env3.advance (times (s, 3), dt);
    vector.advance (s.vector, dt);

    if (glideLeft > 0.0)
    {
        const double step = dt / scaledTargetFactor (mod (Target::Glide));
        const double part = std::min (step / glideLeft, 1.0);
        pitchNow += (currentNote - pitchNow) * part;
        random2 += (random2Target - random2) * (float) part;
        glideLeft -= step;
        if (glideLeft <= 1.0e-9) { glideLeft = 0.0; pitchNow = currentNote; random2 = random2Target; }
    }

    evaluate (s);
    makeTargets (s);
    for (int i = 0; i < kNumOscs; ++i) oscs.setWave (i, s.waves[i]);
    oscs.setTargets (oscTarget, n, s.digiLimit, s.sampleRate);
    const int inner = s.twice ? 2 * n : n;
    filters.setTargets (filterTarget, inner, (float) (s.twice ? 2.0 * s.sampleRate : s.sampleRate));

    amp = ampGoal;
    ampGoal = ampTarget;
    if (opening > 0.0f)
    {
        amp.left = ampGoal.left * opening;
        amp.right = ampGoal.right * opening;
        opening = 0.0f;
    }
    const float r = 1.0f / (float) inner;
    ampStep = { (ampGoal.left - amp.left) * r, (ampGoal.right - amp.right) * r, (ampGoal.sine - amp.sine) * r };

    // a nota so termina depois que a rampa final chegou a zero
    if (env3.idle() && amp.left == 0.0f && amp.right == 0.0f) state = State::Free;
}

void Voice::oscillate (const Shared& s, Scratch& t, int n)
{
    t.useSine = filters.usesSine() || amp.sine > 0.0f || ampGoal.sine > 0.0f;
    float* const sine = t.useSine ? t.sine : nullptr;
    if (! s.twice)
    {
        oscs.process (s.kernel, s.tables, n, { t.x, sine, nullptr });
        if (settling) filters.settle (t.x[0]);
        settling = false;
        return;
    }

    float mix[kMaxTick], first[2 * kMaxTick];
    oscs.process (s.kernel, s.tables, n, { mix, sine, first });
    // um filtro fechado nao pode apagar o clique: ele comeca como se ja viesse recebendo a primeira amostra
    if (settling) { up.settle (mix[0]); filters.settle (mix[0] + first[0]); settling = false; }
    up.process (mix, t.x, n);
    for (int i = 0; i < 2 * n; ++i) t.x[i] += first[i];
}

void Voice::amplify (const Scratch& t, float* left, float* right, int n)
{
    const bool sine = t.useSine, dying = state == State::Dying;
    for (int i = 0; i < n; ++i)
    {
        float x = t.x[i];
        if (sine) { amp.sine += ampStep.sine; x += t.sine[i] * amp.sine; }
        x *= 1.0f + punch;
        punch *= punchStep;
        if (dying) { fade = std::max (0.0f, fade - fadeStep); x *= fade; }
        amp.left += ampStep.left; amp.right += ampStep.right;
        left[i] += x * amp.left;
        right[i] += x * amp.right;
    }
    if (punch < 1.0e-4f) punch = 0.0f;
    if (dying && fade <= 0.0f) state = State::Free;
}

void Voice::render (const Shared& s, Voice* const* voices, int count, float* left, float* right, int n)
{
    Scratch scratch[4];
    for (int i = 0; i < count; i += 4)
    {
        const int group = std::min (4, count - i);
        FilterSection* filters[4];
        float* x[4];
        const float* sine[4];
        for (int v = 0; v < group; ++v)
        {
            voices[i + v]->oscillate (s, scratch[v], n);
            filters[v] = &voices[i + v]->filters;
            x[v] = scratch[v].x;
            sine[v] = scratch[v].sine;
        }
        const int length = s.twice ? 2 * n : n;
        FilterSection::process (filters, group, length, x, sine);
        for (int v = 0; v < group; ++v) voices[i + v]->amplify (scratch[v], left, right, length);
    }
}

} // namespace es3
