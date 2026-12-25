// O que o ES3 sabe dizer sobre o computador em um relato de problema. So e lido quando o usuario pede, e nunca inclui o
// nome dele, o do computador nem numeros de serie.
#pragma once

#include <juce_core/juce_core.h>

namespace machine
{
struct Names { juce::String maker, family, product, version, boardMaker, board; };      // como a fabrica gravou no computador
juce::String describe (const Names&);                       // marca, linha e modelo; em um PC montado, a placa-mae; vazio se nada servir
juce::String edition (const juce::String& id);              // como o Windows chama a propria edicao: "Core" e a Home

juce::String model();                                       // "Dell Inspiron 15 3520"
juce::String system();                                      // "Windows 11 Home"
juce::String version();                                     // "24H2 (26100.2605)"
juce::String processor();                                   // "Intel Core i5-1235U, 16 GB"
}
