#pragma once
// Grade da biblioteca totalmente configuravel (logica portavel).
#include <vector>
#include "config/layout.h"
#include "core/geometry.h"
namespace metrone {
struct GridLayout {
  float tileW=0,tileH=0,stepX=0,stepY=0,infoH=0;
  int columns=0,rowsVisible=0;
};
GridLayout computeGrid(const GridConfig& cfg,float areaW,float areaH);
Rect gridCell(const GridLayout& g,float originX,float originY,int index);
int gridMove(int index,int dx,int dy,int columns,int count); // navegacao
float cardAspectValue(CardAspect a);
} // namespace metrone
