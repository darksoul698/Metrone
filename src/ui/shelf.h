#pragma once
// Estante: geometria e foco das fileiras (logica portavel, sem GPU).
#include <vector>
#include "config/layout.h"
#include "core/geometry.h"
namespace metrone {
struct TilePlacement {
  Rect rect; int index=0; int span=1; float focusAnim=0; // 0..1
};
struct RowLayout {
  float baseY=0, tileW=0, tileH=0, stepX=0;
  std::vector<TilePlacement> tiles;
};
// Fileira horizontal a partir da margem; foco cresce da base/centro.
RowLayout layoutRow(const RowConfig& cfg,int itemCount,float baseY,
                    int focusIndex,const std::vector<float>& focusAnims,
                    bool mainRow);
// 2a fileira: grade de colunas com span (atalho=2, jogo=1).
std::vector<TilePlacement> layoutBlocks(const std::vector<int>& spans,
                                        int columns,float baseY,
                                        int focusIndex,
                                        const std::vector<float>& focusAnims);
float rowStepY(const RowConfig& cfg);      // reserva + altura do bloco
float rowTileH(const RowConfig& cfg,bool mainRow);
// Baseline do titulo: SEMPRE acima dos tiles da propria fileira.
float rowTitleBaseline(float baseY,float tileH);
// Fileira inteira (titulo+tiles) dentro do canvas? Fileira fora
// nao desenha nada: titulo orfao espiando embaixo era o defeito.
bool rowFullyVisible(float baseY,float tileH);
float scrollTargetForRow(int row,const std::vector<RowConfig>& rows);
} // namespace metrone
