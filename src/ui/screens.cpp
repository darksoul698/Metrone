#include "ui/screens.h"
#include <algorithm>
#include <cmath>
#include "theme/theme.h"
#include "ui/grid.h"
#include "system/settings_menu.h"
namespace metrone {
float scrollTargetForNavRow(int row){
  // Bases: 440 + 220*fileira - scroll. Da 3a fileira em diante rola
  // um passo por fileira, p/ a focada cair na posicao da 2a (660).
  float step=theme::kRowLabelReserve+theme::kRowTileH;
  return row<2?0.0f:(row-1)*step;
}
// Direcao efetiva do frame: borda, ou repeat segurando (D-pad e
// analogico chegam ja mapeados em PadState pela platform).
static PadState effectivePad(NavState& n,const PadState& raw){
  PadState p;
  bool dir=raw.up||raw.down||raw.left||raw.right;
  bool sameDir=raw.up==n.prevPad.up&&raw.down==n.prevPad.down&&
               raw.left==n.prevPad.left&&raw.right==n.prevPad.right;
  n.holdFrames=(dir&&sameDir)?n.holdFrames+1:0;
  bool repeat=dir&&n.holdFrames>=24&&(n.holdFrames-24)%6==0;
  p.up=(raw.up&&!n.prevPad.up)||(repeat&&raw.up);
  p.down=(raw.down&&!n.prevPad.down)||(repeat&&raw.down);
  p.left=(raw.left&&!n.prevPad.left)||(repeat&&raw.left);
  p.right=(raw.right&&!n.prevPad.right)||(repeat&&raw.right);
  p.a=raw.a&&!n.prevPad.a; p.b=raw.b&&!n.prevPad.b;
  p.x=raw.x&&!n.prevPad.x; p.y=raw.y&&!n.prevPad.y;
  p.back=raw.back&&!n.prevPad.back;
  p.start=raw.start&&!n.prevPad.start;
  p.lb=raw.lb&&!n.prevPad.lb; p.rb=raw.rb&&!n.prevPad.rb;
  p.stickX=raw.stickX; p.stickY=raw.stickY;
  n.prevPad=raw;
  return p;
}
NavResult navigate(NavState& n,const PadState& rawPad,
                   const std::vector<int>& rows,int libCount,
                   const std::vector<int>& retroRows){
  NavResult r;
  PadState p=effectivePad(n,rawPad);
  if(p.back&&n.screen==Screen::Home){ r.quit=true; return r; }
  if(p.b&&n.screen!=Screen::Home){ n.screen=Screen::Home; return r; }
  switch(n.screen){
    case Screen::Home: {
      if(!rows.empty()){
        n.row=std::max(0,std::min(n.row,(int)rows.size()-1));
        // Vertical: troca de fileira mantendo a coluna desejada.
        if(p.down&&n.row+1<(int)rows.size()) n.row++;
        if(p.up&&n.row>0) n.row--;
        int size=rows[n.row];
        n.col=size>0?std::min(n.desiredCol,size-1):0;
        if(p.right&&n.col+1<size) n.col++;
        if(p.left&&n.col>0) n.col--;
        if(p.left||p.right) n.desiredCol=n.col;
      }
      if(p.rb) n.screen=Screen::RetroTab;  // aba Retro integrada
      if(p.y) n.screen=Screen::Library;
      if(p.start) n.screen=Screen::Settings;
      if(p.a){ r.launch=true; r.launchIndex=n.col; }
      break; }
    case Screen::RetroTab: {
      if(!retroRows.empty()){
        n.retroRow=std::max(0,std::min(n.retroRow,
                                       (int)retroRows.size()-1));
        if(p.down&&n.retroRow+1<(int)retroRows.size()) n.retroRow++;
        if(p.up&&n.retroRow>0) n.retroRow--;
        int size=retroRows[n.retroRow];
        n.retroCol=size>0?std::min(n.retroDesiredCol,size-1):0;
        if(p.right&&n.retroCol+1<size) n.retroCol++;
        if(p.left&&n.retroCol>0) n.retroCol--;
        if(p.left||p.right) n.retroDesiredCol=n.retroCol;
        if(p.a&&size>0) r.retroLaunch=true;
        if(p.x&&size>0) r.retroGenerate=true;
      }
      break; }
    case Screen::Library: {
      int dx=(p.right?1:0)-(p.left?1:0), dy=(p.down?1:0)-(p.up?1:0);
      n.libraryIndex=gridMove(n.libraryIndex,dx,dy,8,libCount);
      if(p.a){ r.launch=true; r.launchIndex=n.libraryIndex; }
      break; }
    case Screen::Settings: {
      int count=(int)settingsItems().size();
      if(p.down&&n.settingsIndex+1<count) n.settingsIndex++;
      if(p.up&&n.settingsIndex>0) n.settingsIndex--;
      if(p.a&&n.settingsIndex==3) n.screen=Screen::Network;
      else if(p.a) r.settingsActivate=n.settingsIndex;
      break; }
    default: break;
  }
  // Aba Retro: rolagem e foco animado iguais aos da estante.
  if(n.screen==Screen::RetroTab){
    float rt=scrollTargetForNavRow(n.retroRow);
    n.retroScroll+=(rt-n.retroScroll)*theme::kScrollLerp;
    if(std::fabs(rt-n.retroScroll)<0.5f) n.retroScroll=rt;
    int size=retroRows.empty()?0
        :retroRows[std::min(n.retroRow,(int)retroRows.size()-1)];
    if((int)n.focusAnims.size()!=size) n.focusAnims.assign(size,0.0f);
    for(int i=0;i<size;i++){
      float tg=(i==n.retroCol)?1.0f:0.0f;
      n.focusAnims[i]+=(tg-n.focusAnims[i])*theme::kFocusLerp;
    }
    return r;
  }
  // Rolagem vertical acompanha a fileira focada (lerp do Series360).
  float target=scrollTargetForNavRow(n.row);
  n.scroll+=(target-n.scroll)*theme::kScrollLerp;
  if(std::fabs(target-n.scroll)<0.5f) n.scroll=target;
  // anima foco da fileira atual rumo a 1 no item focado, 0 nos demais
  int size=rows.empty()?0:rows[std::min(n.row,(int)rows.size()-1)];
  if((int)n.focusAnims.size()!=size) n.focusAnims.assign(size,0.0f);
  for(int i=0;i<size;i++){
    float t=(i==n.col)?1.0f:0.0f;
    n.focusAnims[i]+=(t-n.focusAnims[i])*theme::kFocusLerp;
  }
  return r;
}
} // namespace metrone
