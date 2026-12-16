#include "ui/screens.h"
#include "theme/theme.h"
#include "ui/grid.h"
#include "system/settings_menu.h"
namespace metrone {
NavResult navigate(NavState& n,const PadState& p,
                   const std::vector<int>& rows,int libCount){
  NavResult r;
  if(p.back&&n.screen==Screen::Home){ r.quit=true; return r; }
  if(p.b&&n.screen!=Screen::Home){ n.screen=Screen::Home; return r; }
  switch(n.screen){
    case Screen::Home: {
      if(p.down&&n.row+1<(int)rows.size()) n.row++;
      if(p.up&&n.row>0) n.row--;
      int size=rows.empty()?0:rows[n.row];
      if(p.right&&n.col+1<size) n.col++;
      if(p.left&&n.col>0) n.col--;
      if(n.col>=size) n.col=size>0?size-1:0;
      if(p.y) n.screen=Screen::Library;
      if(p.start) n.screen=Screen::Settings;
      if(p.a){ r.launch=true; r.launchIndex=n.col; }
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
  // anima foco da fileira atual rumo a 1 no item focado, 0 nos demais
  int size=rows.empty()?0:rows[n.row];
  if((int)n.focusAnims.size()!=size) n.focusAnims.assign(size,0.0f);
  for(int i=0;i<size;i++){
    float target=(i==n.col)?1.0f:0.0f;
    n.focusAnims[i]+=(target-n.focusAnims[i])*theme::kFocusLerp;
  }
  return r;
}
} // namespace metrone
