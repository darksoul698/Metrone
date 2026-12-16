#include "ui/shelf.h"
#include "theme/theme.h"
namespace metrone {
namespace th=theme;
static float tileH(const RowConfig& c){
  return th::kRowTileH*c.tileScale; }
RowLayout layoutRow(const RowConfig& cfg,int count,float baseY,int focus,
                    const std::vector<float>& anims,bool mainRow){
  RowLayout L; L.baseY=baseY;
  L.tileW=th::kTileW*cfg.tileScale;
  L.tileH=mainRow? L.tileW*th::kPortraitAspect : tileH(cfg);
  L.stepX=(th::kTileW+th::kTileGap*cfg.gapScale)*cfg.tileScale;
  float maxScale=mainRow?th::kFocusScaleMain:th::kFocusScale;
  for(int i=0;i<count;i++){
    float a=(i<(int)anims.size())?clampf(anims[i],0,1):(i==focus?1.0f:0.0f);
    float s=1.0f+(maxScale-1.0f)*a;
    float w=L.tileW*s, h=L.tileH*s;
    float x=th::kMarginX+i*L.stepX-(w-L.tileW)*0.5f; // cresce do centro
    // Foco ampliado nunca estoura as margens do canvas.
    x=clampf(x,th::kMarginX,th::kCanvasW-th::kMarginX-w);
    float y=baseY-h;                                  // e da base
    L.tiles.push_back({{x,y,w,h},i,1,a});
  }
  return L;
}
std::vector<TilePlacement> layoutBlocks(const std::vector<int>& spans,
    int columns,float baseY,int focus,const std::vector<float>& anims){
  std::vector<TilePlacement> out; int col=0;
  for(size_t i=0;i<spans.size();i++){
    int span=spans[i]<1?1:spans[i];
    if(col+span>columns) break;                 // nao cabe: para (sem overflow)
    float a=(i<anims.size())?clampf(anims[i],0,1):((int)i==focus?1.0f:0.0f);
    float s=1.0f+(th::kFocusScale-1.0f)*a;
    float w=(span*th::kTileW+(span-1)*th::kTileGap)*s;
    float h=th::kRowTileH*s;
    float x=th::kMarginX+col*th::kTileStepX-(w-(span*th::kTileW+(span-1)*th::kTileGap))*0.5f;
    out.push_back({{x,baseY-h,w,h},(int)i,span,a});
    col+=span;
  }
  return out;
}
float rowStepY(const RowConfig& cfg){
  return th::kRowLabelReserve+tileH(cfg); }
float rowTileH(const RowConfig& cfg,bool mainRow){
  return mainRow? th::kTileW*cfg.tileScale*th::kPortraitAspect
                : tileH(cfg); }
float rowTitleBaseline(float baseY,float tileH){
  return baseY-tileH-th::kRowTitleGap; }
bool rowFullyVisible(float baseY,float tileH){
  return rowTitleBaseline(baseY,tileH)>=24.0f&&
         baseY<=th::kCanvasH-24.0f; }
float scrollTargetForRow(int row,const std::vector<RowConfig>& rows){
  if(row<2) return 0.0f;
  float y=735.0f-300.0f;   // constantes extraidas da rolagem vertical
  for(int i=2;i<row&&i<(int)rows.size();i++) y+=rowStepY(rows[i]);
  return y;
}
} // namespace metrone
