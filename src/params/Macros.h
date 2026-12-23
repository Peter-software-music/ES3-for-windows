// Macros: nove controles na base do painel que mudam varios parametros de uma vez. No centro (zero) nao mudam nada, e os
// parametros que eles alcancam continuam onde estao: o motor soma os macros a uma copia do som.
#pragma once

#include "Parameters.h"

namespace es3
{

constexpr int kNumMacros = P::MacroRelease - P::MacroDetune + 1;

bool hasMacros (const Patch&);

// Soma os macros aos parametros que eles alcancam, sem sair das faixas:
//   Detune   osciladores 2 e 3 em sentidos opostos, ate 50 cents;
//   Cutoff   os dois cortes, ate seis oitavas;              Reso     as duas ressonancias;
//   Mod      todas as intensidades do Router, de zero ao dobro;
//   Atk, Dec, Rel   tempos das ENV 2 e ENV 3;               Sus      sustentacao das ENV 2 e ENV 3.
// O Wave age como uma linha a mais do Router (OscWaves <- Max), montada por quem chama: no motor e na gravacao em .pst.
void applyMacros (Patch&);

} // namespace es3
