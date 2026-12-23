#include "Macros.h"

#include <algorithm>
#include <cmath>

namespace es3
{

bool hasMacros (const Patch& p)
{
    for (int i = 0; i < kNumMacros; ++i) if (p[P::MacroDetune + i] != 0.0f) return true;
    return false;
}

void applyMacros (Patch& p)
{
    if (! hasMacros (p)) return;
    auto shift = [&p] (int i, float by)                 // anda "by" do curso do controle: o mesmo passo soa igual em tempos curtos e longos
    {
        const auto& s = spec (i);
        p[i] = fromNormalised (s, toNormalised (s, p[i]) + by);
    };
    auto pull = [&p] (int i, float m, float top)        // para cima vai ate "top"; para baixo, ate zero
    {
        p[i] = m > 0.0f ? p[i] + std::max (top - p[i], 0.0f) * m : p[i] * (1.0f + m);
    };

    if (const float m = p[P::MacroDetune]; m != 0.0f)
    {
        const float cents = 50.0f * m * std::fabs (m);
        p[P::Osc2Fine] = constrain (spec (P::Osc2Fine), p[P::Osc2Fine] + cents);
        p[P::Osc3Fine] = constrain (spec (P::Osc3Fine), p[P::Osc3Fine] - cents);
    }
    if (const float m = p[P::MacroCutoff]; m != 0.0f) for (int i : { (int) P::Flt1Cut, (int) P::Flt2Cut }) p[i] = std::clamp (p[i] + 0.6f * m, 0.0f, 1.0f);
    if (const float m = p[P::MacroReso]; m != 0.0f)   for (int i : { (int) P::Flt1Res, (int) P::Flt2Res }) pull (i, m, 0.95f);
    if (const float m = p[P::MacroMod]; m != 0.0f)
        for (int r = 0; r < kNumRouters; ++r)
            for (int field : { P::RInt, P::RViaInt }) { auto& v = p[P::router (r, field)]; v = std::clamp (v * (1.0f + m), -1.0f, 1.0f); }
    for (int e : { 2, 3 })
    {
        if (const float m = p[P::MacroAttack]; m != 0.0f) { shift (P::env23 (e, P::EAtkMin), 0.5f * m); shift (P::env23 (e, P::EAtkMax), 0.5f * m); }
        if (const float m = p[P::MacroDecay]; m != 0.0f) shift (P::env23 (e, P::EDec), 0.4f * m);
        if (const float m = p[P::MacroSustain]; m != 0.0f) pull (P::env23 (e, P::ESus), m, 1.0f);
        if (const float m = p[P::MacroRelease]; m != 0.0f) shift (P::env23 (e, P::ERel), 0.4f * m);
    }
}

} // namespace es3
