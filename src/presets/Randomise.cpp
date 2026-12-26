#include "Randomise.h"

namespace es3
{

namespace
{
enum G { All, NoRouterPitch, NoVector, Waves, Digiwaves, Filters, Envs, Lfos, RouterOnly, Fx, VectorAll,
         VecMix, VecXY, VecX, VecY, VecTimes, VecStructure, VecShuffle, kCount };

bool neverChanges (int i)
{
    using namespace P;
    if (i == Volume || i == FltOn || i == Tune || i == Cbd || i == BendUp || i == BendDown || i == P::KeyMode || i == Voices || i == Unison) return true;
    if (i == Osc1On || i == Osc2On || i == Osc3On || i == Transpose || i == Aliasing || i == VecSelected || i == VecSolo) return true;
    if (i >= RetiredCharacter) return true;
    if ((i >= CtrlA && i <= CtrlF) || (i >= MacroDetune && i <= MacroRelease)) return true;
    return i == point (0, PtTime);
}

bool belongs (int i, int group)
{
    using namespace P;
    const auto g = spec (i).group;
    const bool isPoint = g == Group::VectorPoints, vector = isPoint || g == Group::Vector;
    const int field = isPoint ? (i - Point0) % kPointFields : -1;
    switch (group)
    {
        case All:           return true;
        case NoRouterPitch: return g != Group::Router && i != Osc1Coarse && i != Osc1Fine && i != Osc2Coarse && i != Osc2Fine && i != Osc3Coarse && i != Osc3Fine;
        case NoVector:      return ! vector;
        case Waves:         return i == Osc1Wave || i == Osc2Wave || i == Osc3Wave || i == Osc1Digi || i == Osc2Digi || i == Osc3Digi;
        case Digiwaves:     return i == Osc1Digi || i == Osc2Digi || i == Osc3Digi;
        case Filters:       return g == Group::Filter;
        case Envs:          return g == Group::Envelope;
        case Lfos:          return g == Group::Lfo;
        case RouterOnly:    return g == Group::Router;
        case Fx:            return g == Group::Effects;
        case VectorAll:     return vector;
        case VecMix:        return field == PtMixX || field == PtMixY;
        case VecXY:         return field == PtPadX || field == PtPadY;
        case VecX:          return field == PtPadX;
        case VecY:          return field == PtPadY;
        case VecTimes:      return field == PtTime;
        case VecStructure:  return i == VecCount || i == VecSustain || i == VecLoop || i == VecEnvMode || i == VecCurve
                                   || i == VecLoopMode || i == VecLoopRate || i == VecLoopCount || i == VecLoopSmooth;
        default:            return false;
    }
}
}

const std::vector<std::string>& randomGroupNames()
{
    static const std::vector<std::string> names {
        "All", "All except Router and Pitch", "All except Vector Env", "Waves", "Digiwaves", "Filters", "Envs", "LFOs",
        "Router", "FX", "Vector Envelope", "Vec Mix Pad", "Vec XY Pad", "Vec XY Pad X only", "Vec XY Pad Y only",
        "Vec Times", "Vec Structure", "Vec Shuffle Times"
    };
    return names;
}

void randomise (Patch& patch, int group, float amount, Random& rng)
{
    group = std::clamp (group, 0, (int) kCount - 1);
    const float depth = 0.01f + 0.99f * clamp01 (amount);

    if (group == VecShuffle)
    {
        const int count = patch.i (P::VecCount);
        for (int i = count - 1; i > 1; --i)
        {
            const int j = 1 + (int) (rng.uni() * (float) i);
            std::swap (patch[P::point (i, P::PtTime)], patch[P::point (std::min (j, i), P::PtTime)]);
        }
    }
    else
    {
        for (int i = 0; i < kNumParams; ++i)
        {
            if (neverChanges (i) || ! belongs (i, group)) continue;
            const auto& s = spec (i);
            const float r = rng.uni(), n = toNormalised (s, patch[i]);
            if (s.kind == ParamKind::Float)
                patch[i] = fromNormalised (s, lerp (n, r, depth));
            else if (rng.uni() < depth)
                patch[i] = constrain (s, s.kind == ParamKind::Int ? s.min + lerp (n, r, depth) * (s.max - s.min)
                                                                  : std::floor (s.min + r * (s.max - s.min + 0.999f)));
        }
    }

    if (group >= VectorAll || group == All || group == NoRouterPitch) patch[P::VecSolo] = 0.0f;
    const float count = patch[P::VecCount];
    patch[P::VecSustain] = std::min (patch[P::VecSustain], count);
    patch[P::VecLoop] = std::min (patch[P::VecLoop], count);
    patch[P::VecSelected] = std::min (patch[P::VecSelected], count);
}

} // namespace es3
