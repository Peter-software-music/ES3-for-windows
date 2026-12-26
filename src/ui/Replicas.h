// As UIs classicas do RX1, RXM, RXP, RXE e RFM2: os controles nos mesmos lugares das imagens de referencia, tudo desenhado
// por codigo. Os controles que as referencias nao mostram ficam em uma faixa embaixo. Na skin escura, as cores mudam.
#pragma once

#include "Faces.h"

namespace ui::replicas
{

std::vector<FaceSpot> arrange (es3::Synth);
void paintStill (Graphics&, es3::Synth, const std::vector<FaceSpot>&);
void paintMoving (Graphics&, es3::Synth, const FaceSpot&, const es3::Patch&, float amount);        // amount: o tamanho do sorteio

} // namespace ui::replicas
