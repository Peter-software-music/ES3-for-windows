// Botao RND: altera ao acaso os parametros de um grupo, com intensidade ajustavel.
#pragma once

#include "../dsp/MathUtils.h"
#include "../params/Parameters.h"

namespace es3
{

const std::vector<std::string>& randomGroupNames();

// amount: 0 (alteracao minima) a 1 (totalmente aleatorio). Nunca mexe em volume, afinacao geral, modo de
// teclado, botoes liga/desliga dos osciladores e do filtro, controladores MIDI e ajustes avancados.
void randomise (Patch&, int group, float amount, Random&);

} // namespace es3
