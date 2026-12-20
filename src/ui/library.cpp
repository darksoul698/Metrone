#include "ui/library.h"
#include "ui/icons.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
namespace metrone {
static std::string lower(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
static std::string platformLabel(Platform p){
  switch(p){
    case Platform::Xbox360: return "Xbox 360";
    case Platform::Xbla: return "Arcade";
    case Platform::XboxOriginal: return "Xbox Original";
    case Platform::Homebrew: return "Homebrew";
    case Platform::App: return "Aplicativos";
    case Platform::Indie: return "Arcade";
    case Platform::Retro: return "Emuladores";
  }
  return "";
}
bool isSegaSystem(const std::string& id){
  static const char* sega[]={"genesis","megadrive","sms","gg",
    "megacd","segacd","sega32x","32x","saturn","dreamcast",
    "sg1000","pico"};
  for(const char* s:sega) if(id==s) return true;
  return false;
}
std::vector<LibraryItem> buildLibraryItems(
    const GameList& catalog,const std::vector<RetroTabSystem>& retro){
  std::vector<LibraryItem> out;
  for(const Game& g:catalog){
    if(g.platform==Platform::Retro) continue;  // retro vem da aba
    out.push_back({g,platformLabel(g.platform),"",-1});
  }
  for(int i=0;i<(int)retro.size();i++)
    for(const Game& g:retro[i].games)
      out.push_back({g,retro[i].display,retro[i].formatLine,i});
  return out;
}
bool libraryItemInCategory(const LibraryItem& item,
                           const std::string& id){
  const Game& g=item.game;
  if(id=="ocultos") return g.hidden;
  if(g.hidden) return false;
  if(id=="todos") return true;
  if(id=="favoritos") return g.favorite;
  if(id=="xbox360") return g.platform==Platform::Xbox360;
  if(id=="arcade")
    return g.platform==Platform::Xbla||g.platform==Platform::Indie;
  if(id=="xboxoriginal") return g.platform==Platform::XboxOriginal;
  if(id=="sega")
    return g.platform==Platform::Retro&&isSegaSystem(g.systemId);
  if(id=="aplicativos") return g.platform==Platform::App;
  if(id=="emuladores") return g.platform==Platform::Retro;
  if(id=="homebrew") return g.platform==Platform::Homebrew;
  if(id=="kinect")
    return lower(g.name).find("kinect")!=std::string::npos;
  if(id.rfind("retro:",0)==0)
    return g.platform==Platform::Retro&&g.systemId==id.substr(6);
  return false;
}
std::vector<LibraryCategory> libraryCategories(
    const std::vector<LibraryItem>& items,
    const std::vector<RetroTabSystem>& retro){
  std::vector<LibraryCategory> cats={
    {"todos","Todos",0},{"favoritos","Favoritos",0},
    {"xbox360","Xbox 360",0},{"arcade","Arcade",0},
    {"xboxoriginal","Xbox Original",0},{"sega","SEGA",0},
    {"aplicativos","Aplicativos",0},{"emuladores","Emuladores",0},
    {"homebrew","Homebrew",0},{"kinect","Kinect",0}};
  for(const RetroTabSystem& s:retro)
    cats.push_back({"retro:"+s.id,s.display,0});
  cats.push_back({"ocultos","Ocultos",0});
  for(LibraryCategory& c:cats)
    for(const LibraryItem& it:items)
      if(libraryItemInCategory(it,c.id)) c.count++;
  return cats;
}
static bool gameLess(const Game& a,const Game& b,SortMode m){
  switch(m){
    case SortMode::Recent:
      if((a.lastPlayedRank==0)!=(b.lastPlayedRank==0))
        return b.lastPlayedRank==0;
      if(a.lastPlayedRank!=b.lastPlayedRank)
        return a.lastPlayedRank<b.lastPlayedRank;
      break;
    case SortMode::MostPlayed:
      if(a.playCount!=b.playCount) return a.playCount>b.playCount;
      break;
    case SortMode::Size:
      if(a.sizeBytes!=b.sizeBytes) return a.sizeBytes>b.sizeBytes;
      break;
    case SortMode::Platform:
      if(a.platform!=b.platform) return a.platform<b.platform;
      break;
    case SortMode::Name: break;
  }
  return lower(a.name)<lower(b.name);
}
std::vector<int> libraryVisible(const std::vector<LibraryItem>& items,
                                const std::string& categoryId,
                                const std::string& query,SortMode sort){
  std::vector<int> out; std::string q=lower(query);
  for(int i=0;i<(int)items.size();i++){
    if(!libraryItemInCategory(items[i],categoryId)) continue;
    if(!q.empty()&&lower(items[i].game.name).find(q)==
        std::string::npos) continue;
    out.push_back(i);
  }
  std::sort(out.begin(),out.end(),[&](int a,int b){
    return gameLess(items[a].game,items[b].game,sort); });
  return out;
}
const char* librarySortLabel(SortMode s){
  switch(s){
    case SortMode::Recent: return "Recentes";
    case SortMode::MostPlayed: return "Mais jogados";
    case SortMode::Size: return "Tamanho";
    case SortMode::Platform: return "Plataforma";
    case SortMode::Name: default: return "A-Z";
  }
}
SortMode libraryNextSort(SortMode s){
  switch(s){
    case SortMode::Name: return SortMode::Recent;
    case SortMode::Recent: return SortMode::MostPlayed;
    case SortMode::MostPlayed: return SortMode::Size;
    case SortMode::Size: return SortMode::Platform;
    default: return SortMode::Name;
  }
}
int libraryColumns(bool showCategories){ return showCategories?6:8; }
float libraryScrollTarget(int focus,int columns,float rowStep){
  int row=columns>0?focus/columns:0;
  return row<2?0.0f:(row-1)*rowStep;
}
LibraryAction libraryNavigate(LibraryState& st,const PadState& p,
                              int categoryCount,int visibleCount,
                              int columns){
  if(categoryCount>0)
    st.category=std::max(0,std::min(st.category,categoryCount-1));
  if(visibleCount>0)
    st.focus=std::max(0,std::min(st.focus,visibleCount-1));
  else st.focus=0;
  if(p.b) return LibraryAction::Exit;
  if(p.start) return LibraryAction::Settings;
  if(p.y){  // Y mostra/esconde categorias (foto)
    st.showCategories=!st.showCategories;
    if(!st.showCategories&&st.zone==LibraryZone::Categories)
      st.zone=LibraryZone::Grid;
    return LibraryAction::None;
  }
  if(p.lt||p.rt){  // LT/RT categoria, sem sair da tela
    if(categoryCount>0){
      st.category=(st.category+(p.rt?1:categoryCount-1))%
                  categoryCount;
      st.focus=0;
    }
    return LibraryAction::None;
  }
  if(st.zone==LibraryZone::Top){
    if(p.left&&st.topIndex>0) st.topIndex--;
    if(p.right&&st.topIndex<4) st.topIndex++;
    if(p.down) st.zone=LibraryZone::Grid;
    if(p.a){
      if(st.topIndex==0) return LibraryAction::Home;
      if(st.topIndex==2) return LibraryAction::Settings;
      if(st.topIndex==3) return LibraryAction::Search;
      if(st.topIndex==4){ st.sort=libraryNextSort(st.sort);
                          st.focus=0; }
      else st.zone=LibraryZone::Grid;  // icone biblioteca: capas
    }
    return LibraryAction::None;
  }
  if(st.zone==LibraryZone::Categories){
    if(p.down&&st.category+1<categoryCount){
      st.category++; st.focus=0; }
    if(p.up&&st.category>0){ st.category--; st.focus=0; }
    if(p.right||p.a) st.zone=LibraryZone::Grid;  // voltar pras capas
    return LibraryAction::None;
  }
  // Grade de capas.
  if(p.x&&visibleCount>0) return LibraryAction::GameOptions;
  if(p.a&&visibleCount>0) return LibraryAction::Launch;
  int col=columns>0?st.focus%columns:0;
  if(p.right&&st.focus+1<visibleCount) st.focus++;
  if(p.left){
    if(col>0) st.focus--;
    else if(st.showCategories) st.zone=LibraryZone::Categories;
  }
  if(p.down&&st.focus+columns<visibleCount) st.focus+=columns;
  else if(p.down&&visibleCount>0&&st.focus<visibleCount-1&&
          st.focus/columns<(visibleCount-1)/columns)
    st.focus=visibleCount-1;  // ultima fileira incompleta
  if(p.up){
    if(st.focus>=columns) st.focus-=columns;
    else st.zone=LibraryZone::Top;
  }
  return LibraryAction::None;
}
std::vector<LibraryOption> libraryGameOptions(const Game& g){
  std::vector<LibraryOption> out={
      {"jogar","Jogar","Jogo",icon::kPlay},
      {"detalhes","Detalhes","Jogo",icon::kInfo}};
  if(g.platform==Platform::Retro){
    out.push_back({"gerar","Gerar executavel","Jogo",
                   icon::kDownload});
    out.push_back({"alterarcapa","Alterar capa","Aparencia",
                   icon::kImage});
    // Trapacas do .cht do Salvia, descricao traduzida (cheats.h).
    out.push_back({"trapacas",
        g.hasCheat?"Trapacas (cheats)":"Trapacas (sem .cht)",
        "Jogo",icon::kStar});
  }
  out.push_back({"favorito",
      g.favorite?"Remover dos favoritos":"Adicionar aos favoritos",
      "Organizar",g.favorite?icon::kStarFilled:icon::kStar});
  out.push_back({"ocultar",
      g.hidden?"Mostrar na biblioteca":"Ocultar da biblioteca",
      "Organizar",icon::kEyeOff});
  if(g.platform==Platform::Retro)
    out.push_back({"retro","Opcoes retro (shader/patch/controle)",
                   "Aparencia",icon::kSettings});
  return out;
}
int storageUsedPercent(const StorageInfo& s){
  if(!s.valid||s.totalBytes==0) return 0;
  std::uint64_t used=s.totalBytes-
      std::min(s.freeBytes,s.totalBytes);
  return (int)(used*100/s.totalBytes);
}
static std::string gbText(std::uint64_t bytes){
  double gb=(double)bytes/1000000000.0;
  char buf[32];
  if(gb>=100) std::snprintf(buf,sizeof buf,"%.0f",gb);
  else std::snprintf(buf,sizeof buf,"%.1f",gb);
  std::string s=buf;
  for(char& c:s) if(c=='.') c=',';  // pt-BR, como na foto
  return s;
}
std::string storageFreeLine(const StorageInfo& s){
  if(!s.valid) return "";
  return gbText(s.freeBytes)+" GB livres de "+
         gbText(s.totalBytes)+" GB";
}
} // namespace metrone
