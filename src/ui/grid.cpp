#include "ui/grid.h"
#include "theme/theme.h"
namespace metrone {
float cardAspectValue(CardAspect a){
  switch(a){case CardAspect::Portrait:return theme::kPortraitAspect;
            case CardAspect::Square:return 1.0f;
            case CardAspect::Wide:return 0.5625f;} return 1.41f; }
GridLayout computeGrid(const GridConfig& cfg,float areaW,float areaH){
  GridLayout g; g.columns=cfg.columns<1?1:cfg.columns;
  float usable=areaW-theme::kMarginX*2;
  g.tileW=(usable-(g.columns-1)*cfg.gap)/g.columns;
  g.tileH=g.tileW*cardAspectValue(cfg.aspect);
  g.infoH=cfg.info.empty()?0.0f:22.0f*(float)cfg.info.size();
  g.stepX=g.tileW+cfg.gap;
  g.stepY=g.tileH+g.infoH+cfg.gap;
  g.rowsVisible=(int)((areaH+cfg.gap)/g.stepY);
  if(g.rowsVisible<1) g.rowsVisible=1;
  return g;
}
Rect gridCell(const GridLayout& g,float ox,float oy,int index){
  int col=index%g.columns, row=index/g.columns;
  return {ox+col*g.stepX, oy+row*g.stepY, g.tileW, g.tileH};
}
int gridMove(int index,int dx,int dy,int columns,int count){
  if(count<=0||columns<=0) return 0;
  int col=index%columns, row=index/columns;
  col+=dx; row+=dy;
  if(col<0)col=0; if(col>=columns)col=columns-1;
  if(row<0)row=0;
  int next=row*columns+col;
  if(next>=count) next=count-1;
  return next<0?0:next;
}
} // namespace metrone
