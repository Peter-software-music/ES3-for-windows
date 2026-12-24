#include "Engine.h"

#include "../params/Macros.h"

namespace es3
{

Engine::Engine()
{
    for (int i = 0; i < kNumParams; ++i)
        if (spec (i).smooth) smoothed.push_back (i);
    keys.fill ({ 0, 0.0f, false });
}

void Engine::prepare (double sampleRate)
{
    fs = sampleRate > 1000.0 ? sampleRate : 44100.0;
    shared.sampleRate = fs;
    for (auto& b : shared.tables.digi) if (b == nullptr) b = &DigiwaveBank::native();      // constroi as tabelas aqui, fora do thread de audio
    BasicWaves::mipFor (1.0, 0.5f);
    shared.kernel.setAliasing (target[P::Aliasing]);
    effects.prepare (fs);
    paramTable();
    targetNames();
    reset();
}

void Engine::reset()
{
    rng = Random (0x2F6E2B1u);
    for (auto& v : voices) v.prepare (rng.next());
    lfo2.seed (rng.next());
    lfo2.restart();
    env1.reset();
    effects.reset();
    quality = wantedQuality;
    muteTicks = 0;
    changeQuality();
    numKeys = 0;
    pedal = false;
    tickPosition = 0;
    clock = 0;
    cc.fill (0.0f);
    ccSmooth.fill (0.0f);
    shared.polyTouch.fill (0.0f);
    bendTarget = bendNow = touchTarget = touchNow = 0.0f;
    sideLevel = sidePeak = 0.0f;
    hasLastPitch = false;
    snapParameters = true;
    updateShared();
    volume = volumeGoal;
    volumeStep = 0.0f;
    voicesPlaying.store (0, std::memory_order_relaxed);
}

// ==================================================================== parametros e fontes globais
void Engine::setPatch (const Patch& p)
{
    target = p;
    applyMacros (target);
    const auto mode = (KeyMode) target.i (P::KeyMode);
    const bool uni = target.on (P::Unison);
    if (mode != keyMode || uni != unison)
    {
        // mudar o modo com notas soando deixaria vozes orfas; elas sao soltas
        keyMode = mode;
        unison = uni;
        allNotesOff();
    }
    maxVoices = std::min (std::max (target.i (P::Voices), 1), kMaxVoices);
}

void Engine::changeQuality()
{
    shared.tick = quality == Quality::Draft ? kMaxTick : (quality == Quality::HQ ? kTick / 2 : kTick);
    shared.twice = quality == Quality::HQ;
    for (auto& v : voices) v.resetRate();
    for (auto& d : down) d.clear();
}

void Engine::setTempo (double newBpm) { if (newBpm > 1.0 && newBpm < 2000.0) bpm = newBpm; }

void Engine::globalTick()
{
    // ---- troca de qualidade: o volume desce ate zero em um passo, a taxa muda, e o volume volta dois passos depois
    if (muteTicks > 0) --muteTicks;
    if (quality != wantedQuality)
    {
        if (volumeGoal == 0.0f) { quality = wantedQuality; changeQuality(); }
        muteTicks = 2;
    }
    const float dt = (float) (shared.tick / fs);

    // ---- suavizacao dos controladores (degraus de 7 bits) e da alavanca de pitch
    const float slow = 1.0f - std::exp (-dt / 0.008f), fast = 1.0f - std::exp (-dt / 0.003f);
    for (size_t i = 0; i < cc.size(); ++i) ccSmooth[i] += (cc[i] - ccSmooth[i]) * slow;
    bendNow += (bendTarget - bendNow) * fast;
    touchNow += (touchTarget - touchNow) * slow;

    // ---- seguidor de envelope do side chain
    sideLevel += (sidePeak - sideLevel) * (sidePeak > sideLevel ? 1.0f - std::exp (-dt / 0.003f) : 1.0f - std::exp (-dt / 0.060f));
    sidePeak = 0.0f;

    // ---- LFO 2 (livre, parado ou sincronizado ao andamento)
    const float rate = target[P::Lfo2Rate];
    double hz = 0.0;
    if (rate > 0.001f) hz = lfoRateHz (rate);
    else if (rate < -0.001f) hz = (bpm / 60.0) / syncValue (syncIndexFromPosition (-rate)).quarters;
    lfo2.advance (hz * dt);
    shared.source[(size_t) Source::Lfo2] = std::fabs (rate) <= 0.001f ? 1.0f : lfo2.value ((LfoWave) target.i (P::Lfo2Wave));

    // ---- ENV 1 comum a todas as vozes
    const float attack = lerp (target[P::Env1AtkMax], target[P::Env1AtkMin], env1Velocity) * 0.001f;
    env1.advance (attack, target[P::Env1Dec] * 0.001f, target.on (P::Env1Release), dt);

    updateShared();
}

void Engine::updateShared()
{
    // ---- parametros: os continuos seguem o alvo em ~5 ms, os demais mudam na hora
    auto& p = shared.p;
    if (snapParameters) p = target.v;
    else
    {
        const float k = 1.0f - std::exp (-(float) shared.tick / (0.005f * (float) fs));
        std::array<float, (size_t) kNumParams> old = p;
        p = target.v;
        for (int i : smoothed)
        {
            const float from = old[(size_t) i], to = target[i];
            p[(size_t) i] = std::fabs (to - from) < 1.0e-5f ? to : from + (to - from) * k;
        }
    }
    snapParameters = false;

    // ---- fontes globais
    auto set = [this] (Source s, float v) { shared.source[(size_t) s] = v; };
    set (Source::Max, 1.0f);
    set (Source::Bender, bendNow);
    set (Source::ModWhl, ccSmooth[1]);
    set (Source::Touch, touchNow);
    for (int i = 0; i < kNumCtrlSlots; ++i)
        set ((Source) ((int) Source::CtrlA + i), ccSmooth[(size_t) std::min (std::max (target.i (P::CtrlA + i), 0), 127)]);
    set (Source::SideCh, std::min (1.0f, sideLevel));
    shared.globalEnv1 = target.i (P::Env1Mode) != (int) Env1Mode::Poly;
    if (shared.globalEnv1) set (Source::Env1, env1.value());

    const float upwards = target[P::BendUp], downwards = target[P::BendDown] < 0.0f ? upwards : target[P::BendDown];
    shared.bend = bendNow * (bendNow >= 0.0f ? upwards : downwards);
    shared.classic = target.i (P::Character) == (int) SoundCharacter::Classic;
    for (int f : { 0, 1 })
    {
        const float knob = p[(size_t) (f == 0 ? P::Flt1Cut : P::Flt2Cut)];
        shared.cut[f] = shared.classic ? classicCut (knob) : knob;
    }
    shared.lfo1Hz = lfoRateHz (p[(size_t) P::Lfo1Rate]);
    const float analog = p[(size_t) P::Analog];
    shared.analogCut = analog > 0.0f ? tuning::analogCutoff * std::cbrt (analog * analog) : 0.0f;

    // ---- osciladores
    // desligado, um oscilador tambem deixa de alimentar o FM e o Ring; so o relogio do sync continua
    for (int i = 0; i < kNumOscs; ++i)
        shared.waves[i] = target.on (P::osc (i, P::OOn)) ? OscillatorBank::waveFor (i, p[(size_t) P::osc (i, P::OWave)]) : OscillatorBank::Wave::Off;
    for (int l = 0; l < kNumLayers; ++l)
        if (p[(size_t) (P::LayerTriangle + l)] > 0.0f && target.on (P::Osc1On)) shared.waves[0] = OscillatorBank::Wave::Layers;
    const float a = p[(size_t) P::Aliasing];
    shared.kernel.setAliasing (a);
    // harmonico mais agudo das Digiwaves, em fracao da taxa: acima de 0,5 ele dobra para dentro da faixa audivel
    shared.digiLimit = a <= 0.3f ? lerp (0.50f, 0.60f, a / 0.3f) : (a <= 0.5f ? lerp (0.60f, 0.84f, (a - 0.3f) / 0.2f) : lerp (0.84f, 0.95f, (a - 0.5f) / 0.5f));

    // ---- envelope vetorial
    auto& v = shared.vector;
    v.count = std::min (std::max (target.i (P::VecCount), 3), kMaxVectorPoints);
    v.sustain = std::min (std::max (target.i (P::VecSustain) - 1, 0), v.count - 1);
    v.loop = std::min (std::max (target.i (P::VecLoop) - 1, 0), v.count - 1);
    v.finish = target.i (P::VecEnvMode) == 1;
    v.curve = target.i (P::VecCurve);
    v.loopMode = (VectorLoop) target.i (P::VecLoopMode);
    v.loopCount = target.i (P::VecLoopCount);
    v.timeScale = std::pow (10.0, (double) target[P::VecTimeScale]);
    const float lr = target[P::VecLoopRate];
    v.loopSeconds = 0.0;
    if (lr > 0.02f) v.loopSeconds = 1.0 / lfoRateHz (lr);
    else if (lr < -0.02f) v.loopSeconds = 60.0 / bpm * syncValue (syncIndexFromPosition (-lr)).quarters;
    // em "as set" o Loop Smooth e um tempo; em sync ou livre, uma porcentagem do ciclo (posicao do controle)
    v.smoothSeconds = target[P::VecLoopSmooth] * 0.001;
    for (int i = 0; i < v.count; ++i)
    {
        v.seconds[i] = i == 0 ? 0.0 : target[P::point (i, P::PtTime)] * 0.001;
        v.points[i] = { p[(size_t) P::point (i, P::PtMixX)], p[(size_t) P::point (i, P::PtMixY)],
                        p[(size_t) P::point (i, P::PtPadX)], p[(size_t) P::point (i, P::PtPadY)] };
    }
    const auto mode = (VectorMode) target.i (P::VecMode);
    shared.vectorMix = mode == VectorMode::Mix || mode == VectorMode::MixXY;
    shared.vectorXY = mode == VectorMode::XY || mode == VectorMode::MixXY;
    shared.solo = target.on (P::VecSolo) && mode != VectorMode::Off;
    shared.soloPoint = std::min (std::max (target.i (P::VecSelected) - 1, 0), v.count - 1);

    updateRoutes();

    EffectSettings fx;
    fx.distortion = p[(size_t) P::DistAmount];
    fx.hard = target.on (P::DistHard);
    fx.classic = shared.classic;
    fx.tone = p[(size_t) P::DistTone];
    fx.type = (ModFx) target.i (P::ModFxType);
    fx.intensity = p[(size_t) P::ModFxIntensity];
    fx.speed = p[(size_t) P::ModFxSpeed];
    effects.setTargets (fx, shared.tick, shared.twice ? 2 : 1);

    const float db = p[(size_t) P::Volume];
    volume = volumeGoal;
    volumeGoal = muteTicks > 0 || db <= spec (P::Volume).min + 0.01f ? 0.0f : dbToGain (db);
    volumeStep = (volumeGoal - volume) * (1.0f / (float) shared.tick);
}

void Engine::updateRoutes()
{
    const auto& p = shared.p;
    shared.numRoutes = 0;
    shared.oscScaleRouted = false;
    auto add = [this] (Target t, Source s, Source via, bool inverted, float lo, float hi)
    {
        if (t == Target::Off || s == Source::Off) return;
        if (via == Source::Off) hi = lo;
        if (t == Target::OscLScle) shared.oscScaleRouted = true;
        else if (lo == 0.0f && hi == 0.0f) return;
        if (isPitchTarget (t)) { lo = pitchModCents (lo); hi = pitchModCents (hi); }
        shared.routes[shared.numRoutes++] = { t, s, via, inverted, lo, hi };
    };
    for (int r = 0; r < kNumRouters; ++r)
    {
        if (target.on (P::router (r, P::RBypass))) continue;
        add ((Target) target.i (P::router (r, P::RTarget)), (Source) target.i (P::router (r, P::RSource)),
             (Source) target.i (P::router (r, P::RVia)), target.on (P::router (r, P::RInv)),
             p[(size_t) P::router (r, P::RInt)], p[(size_t) P::router (r, P::RViaInt)]);
    }
    // o quadrado XY tem dois alvos proprios, alem de poder ser usado como fonte no Router
    add ((Target) target.i (P::VecXTarget), Source::PadX, Source::Off, false, target[P::VecXInt], 0.0f);
    add ((Target) target.i (P::VecYTarget), Source::PadY, Source::Off, false, target[P::VecYInt], 0.0f);
    add (Target::OscWaves, Source::Max, Source::Off, false, p[(size_t) P::MacroWave], 0.0f);
}

// ==================================================================== notas
void Engine::pushKey (int note, float velocity)
{
    removeKey (note);
    if (numKeys < (int) keys.size()) keys[(size_t) numKeys++] = { note, velocity, true };
}

void Engine::removeKey (int note)
{
    int w = 0;
    for (int i = 0; i < numKeys; ++i)
        if (keys[(size_t) i].note != note) keys[(size_t) w++] = keys[(size_t) i];
    numKeys = w;
}

void Engine::noteOn (int note, float velocity)
{
    note = std::min (std::max (note, 0), 127);
    if (velocity <= 0.0f) { noteOff (note); return; }

    bool idle = true;
    for (const auto& v : voices) idle = idle && ! v.active();
    if (idle)          // sem som, nao ha o que suavizar: a nota ja comeca com os valores atuais
    {
        snapParameters = true;
        updateShared();
        volume = volumeGoal;
        volumeStep = 0.0f;
    }

    const bool first = numKeys == 0;
    const auto envMode = (Env1Mode) target.i (P::Env1Mode);
    if (envMode == Env1Mode::Retrig || (envMode == Env1Mode::Mono && first)) { env1Velocity = velocity; env1.trigger (false); }

    startNote (note, velocity);
}

void Engine::startNote (int note, float velocity)
{
    const bool overlapping = numKeys > 0;
    pushKey (note, velocity);

    if (monophonic())
    {
        const bool legato = keyMode == KeyMode::Legato;
        const bool glide = target[P::Glide] > 0.0f && hasLastPitch && (! legato || overlapping);

        const int stack = unison ? maxVoices : 1;
        int sounding = 0;
        for (auto& v : voices) sounding += v.active() && ! v.dying() ? 1 : 0;

        if (sounding == stack)      // a mesma voz (ou grupo do unison) muda de nota
        {
            for (auto& v : voices)
            {
                if (! v.active() || v.dying()) continue;
                if (overlapping && legato) v.slideTo (shared, note, glide);
                else v.retrigger (shared, note, velocity, glide);
            }
        }
        else
        {
            for (auto& v : voices) if (v.active()) v.kill (shared);
            startGroup (note, velocity, stack, glide, lastPitch);
        }
    }
    else
    {
        const bool glide = target[P::Glide] > 0.0f && hasLastPitch;
        startGroup (note, velocity, unison ? std::min (2, maxVoices) : 1, glide, lastPitch);
    }
    lastPitch = note;
    hasLastPitch = true;
}

void Engine::startGroup (int note, float velocity, int stack, bool glide, double from)
{
    makeRoom (stack);

    // leque do unison: afinacoes igualmente espacadas; o panorama usa outra ordem, para que as vozes
    // mais desafinadas nao fiquem todas do mesmo lado
    int hop = 1;
    if (stack > 2)
        for (hop = 2; hop < stack; ++hop)
        {
            int a = stack, b = hop;
            while (b) { const int t = a % b; a = b; b = t; }
            if (a == 1) break;
        }

    NoteStart n;
    n.note = note;
    n.velocity = velocity;
    n.glide = glide;
    n.glideFrom = from;
    n.random = rng.bi();
    n.randomCut = rng.bi();
    for (int i = 0; i < stack; ++i)
    {
        auto place = [stack] (int k) { return stack > 1 ? -1.0f + 2.0f * (float) k / (float) (stack - 1) : 0.0f; };
        n.detune = place (i);
        n.pan = place ((i * hop) % stack);
        auto& v = takeVoice();
        v.age = ++clock;
        v.start (shared, n);
        if (tickPosition != 0) v.control (shared, shared.tick - tickPosition);
    }
}

// Garante lugar para "needed" vozes dentro do limite de polifonia.
void Engine::makeRoom (int needed)
{
    for (;;)
    {
        int playing = 0;
        Voice* victim = nullptr;
        for (auto& v : voices)
        {
            if (! v.active() || v.dying()) continue;
            ++playing;
            // primeiro as notas ja soltas (a mais fraca); depois a mais antiga
            if (victim == nullptr) { victim = &v; continue; }
            if (v.released() != victim->released()) { if (v.released()) victim = &v; }
            else if (v.released() ? v.level() < victim->level() : v.age < victim->age) victim = &v;
        }
        if (playing + needed <= maxVoices || victim == nullptr) return;
        victim->kill (shared);
    }
}

Voice& Engine::takeVoice()
{
    Voice* oldest = nullptr;
    for (auto& v : voices)
    {
        if (! v.active()) return v;
        if (v.dying() && (oldest == nullptr || v.age < oldest->age)) oldest = &v;
    }
    if (oldest == nullptr) oldest = &voices[0];
    oldest->stop();
    return *oldest;
}

void Engine::releaseVoices (int note)
{
    for (auto& v : voices)
        if (v.active() && ! v.dying() && ! v.released() && (note < 0 || v.note() == note)) v.release();
}

void Engine::noteOff (int note)
{
    note = std::min (std::max (note, 0), 127);
    if (pedal)
    {
        for (int i = 0; i < numKeys; ++i)
            if (keys[(size_t) i].note == note) keys[(size_t) i].down = false;      // o pedal segura a nota
        return;
    }

    removeKey (note);
    if (monophonic())
    {
        if (numKeys == 0) releaseVoices (-1);
        else
        {
            // volta para a ultima tecla ainda presa, sem disparar os envelopes de novo
            const int top = keys[(size_t) numKeys - 1].note;
            for (auto& v : voices)
                if (v.active() && ! v.dying() && ! v.released() && v.note() != top)
                    v.slideTo (shared, top, target[P::Glide] > 0.0f);
            lastPitch = top;
        }
    }
    else releaseVoices (note);

    if (numKeys == 0) env1.release();
}

void Engine::controller (int number, int value)
{
    if (number < 0 || number > 127) return;
    cc[(size_t) number] = (float) value / 127.0f;
    if (number < 120 && number != 64) lastCc.store (number, std::memory_order_relaxed);

    if (number == 64)
    {
        const bool pressed = value >= 64;
        if (pedal && ! pressed)
        {
            pedal = false;
            for (int i = numKeys - 1; i >= 0; --i)
                if (i < numKeys && ! keys[(size_t) i].down) noteOff (keys[(size_t) i].note);
        }
        pedal = pressed;
    }
    else if (number == 120) allSoundOff();
    else if (number == 121)
    {
        // reset all controllers
        const bool wasDown = pedal;
        cc.fill (0.0f);
        bendTarget = touchTarget = 0.0f;
        shared.polyTouch.fill (0.0f);
        if (wasDown) controller (64, 0);
    }
    else if (number >= 123) allNotesOff();
}

void Engine::pitchBend (float value)      { bendTarget = std::min (std::max (value, -1.0f), 1.0f); }
void Engine::channelPressure (float v)    { touchTarget = clamp01 (v); }
void Engine::polyPressure (int note, float v) { if (note >= 0 && note < 128) shared.polyTouch[(size_t) note] = clamp01 (v); }

void Engine::allNotesOff()
{
    numKeys = 0;
    pedal = false;
    releaseVoices (-1);
    env1.release();
}

void Engine::allSoundOff()
{
    numKeys = 0;
    pedal = false;
    for (auto& v : voices) if (v.active()) v.kill (shared);
    env1.reset();
}

// ==================================================================== audio
void Engine::render (float* left, float* right, int n, const float* sideLeft, const float* sideRight)
{
    const NoDenormals noDenormals;
    for (int i = 0; i < n; ++i) left[i] = right[i] = 0.0f;

    // Trechos alinhados a uma grade absoluta de passos de controle: o resultado nao depende do bloco do host.
    for (int done = 0; done < n;)
    {
        if (tickPosition == 0)
        {
            globalTick();
            for (auto& v : voices) if (v.active()) v.control (shared, shared.tick);
        }

        Voice* playing[kPhysicalVoices];
        int count = 0;
        for (auto& v : voices) if (v.active()) playing[count++] = &v;

        const int length = std::min (n - done, shared.tick - tickPosition);
        float* l = left + done;
        float* r = right + done;
        if (shared.twice)
        {
            std::fill_n (busLeft.begin(), 2 * length, 0.0f);
            std::fill_n (busRight.begin(), 2 * length, 0.0f);
            Voice::render (shared, playing, count, busLeft.data(), busRight.data(), length);
            effects.distort (busLeft.data(), busRight.data(), 2 * length);
            down[0].process (busLeft.data(), l, length);
            down[1].process (busRight.data(), r, length);
        }
        else
        {
            Voice::render (shared, playing, count, l, r, length);
            effects.distort (l, r, length);
        }

        if (sideLeft != nullptr)
            for (int i = done; i < done + length; ++i)
                sidePeak = std::max (sidePeak, std::max (std::fabs (sideLeft[i]), std::fabs (sideRight != nullptr ? sideRight[i] : 0.0f)));

        effects.modulate (l, r, length);
        for (int i = 0; i < length; ++i)
        {
            volume += volumeStep;
            l[i] *= volume;
            r[i] *= volume;
        }

        tickPosition = (tickPosition + length) % shared.tick;
        done += length;
    }

    int playing = 0;
    for (const auto& v : voices) playing += v.active() ? 1 : 0;
    voicesPlaying.store (playing, std::memory_order_relaxed);
}

} // namespace es3
