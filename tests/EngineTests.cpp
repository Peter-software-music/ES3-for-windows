#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "dsp/Engine.h"

using namespace es3;

TEST_CASE ("O motor gera som ao tocar uma nota e silencio ao soltar", "[motor]")
{
    Engine e;
    Patch p;
    p.useOldMix();                                      // um oscilador so: um cruzamento de zero por ciclo
    e.setPatch (p);
    e.prepare (48000.0);
    std::vector<float> l (48000), r (48000);
    e.render (l.data(), r.data(), 48000);
    for (float x : l) REQUIRE (x == 0.0f);

    e.noteOn (69, 1.0f);
    e.render (l.data(), r.data(), 48000);
    int crossings = 0;
    for (size_t i = 24001; i < l.size(); ++i) crossings += (l[i - 1] < 0.0f && l[i] >= 0.0f) ? 1 : 0;
    REQUIRE (crossings == Catch::Approx (220).margin (1));

    e.noteOff (69);
    e.render (l.data(), r.data(), 48000);
    REQUIRE (l.back() == 0.0f);
}
