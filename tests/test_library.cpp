// Tela Biblioteca numa tela so: categorias da foto + retro por
// sistema, busca/ordenar, navegacao por zonas sem RB/LB, modal de
// opcoes e indicador de armazenamento.
#include <cassert>
#include <cstdio>
#include "ui/library.h"
using namespace metrone;
static Game mk(const char* name,Platform p,bool fav=false,
               bool hidden=false){
  Game g; g.name=name; g.platform=p; g.favorite=fav;
  g.hidden=hidden; g.path=std::string("Hdd1:\\Games\\")+name;
  return g;
}
int main(){
  GameList catalog={mk("Halo 3",Platform::Xbox360,true),
    mk("Limbo",Platform::Xbla),mk("Fable",Platform::XboxOriginal),
    mk("XeXMenu",Platform::Homebrew),mk("Oculto",Platform::Xbox360,
    false,true)};
  std::vector<RetroTabSystem> retro(2);
  retro[0].id="genesis"; retro[0].display="Megadrive / Genesis";
  Game v=mk("Vectorman",Platform::Retro); v.systemId="genesis";
  retro[0].games={v};
  retro[1].id="snes"; retro[1].display="Super Nintendo";
  Game m=mk("Mario RPG",Platform::Retro); m.systemId="snes";
  retro[1].games={m};
  auto items=buildLibraryItems(catalog,retro);
  assert(items.size()==7);
  auto cats=libraryCategories(items,retro);
  // Ordem da foto + sistemas retro antes de Ocultos.
  assert(cats[0].label=="Todos"&&cats[0].count==6);
  assert(cats[3].label=="Arcade"&&cats[3].count==1);
  assert(cats[5].label=="SEGA"&&cats[5].count==1);
  assert(cats[7].label=="Emuladores"&&cats[7].count==2);
  assert(cats[10].label=="Megadrive / Genesis"&&cats[10].count==1);
  assert(cats.back().label=="Ocultos"&&cats.back().count==1);
  // Busca + categoria + A-Z.
  auto vis=libraryVisible(items,"todos","mario",SortMode::Name);
  assert(vis.size()==1&&items[vis[0]].game.name=="Mario RPG");
  vis=libraryVisible(items,"emuladores","",SortMode::Name);
  assert(vis.size()==2&&items[vis[0]].game.name=="Mario RPG");
  assert(std::string(librarySortLabel(SortMode::Name))=="A-Z");
  assert(libraryNextSort(SortMode::Name)==SortMode::Recent);
  assert(libraryColumns(true)==6&&libraryColumns(false)==8);
  // Navegacao: LT/RT categoria, Y esconde, zonas, topo, modal.
  LibraryState st; PadState p;
  p.rt=true;
  assert(libraryNavigate(st,p,(int)cats.size(),6,6)==
         LibraryAction::None&&st.category==1);
  p=PadState{}; p.y=true;
  libraryNavigate(st,p,(int)cats.size(),6,6);
  assert(!st.showCategories);
  p=PadState{}; p.y=true;
  libraryNavigate(st,p,(int)cats.size(),6,6);
  assert(st.showCategories);
  st.focus=0; p=PadState{}; p.left=true;  // 1a coluna -> categorias
  libraryNavigate(st,p,(int)cats.size(),6,6);
  assert(st.zone==LibraryZone::Categories);
  p=PadState{}; p.down=true;
  libraryNavigate(st,p,(int)cats.size(),6,6);
  assert(st.category==2);
  p=PadState{}; p.a=true;  // voltar pras capas
  libraryNavigate(st,p,(int)cats.size(),6,6);
  assert(st.zone==LibraryZone::Grid);
  p=PadState{}; p.up=true;  // 1a fileira -> topo
  libraryNavigate(st,p,(int)cats.size(),6,6);
  assert(st.zone==LibraryZone::Top);
  st.topIndex=3; p=PadState{}; p.a=true;
  assert(libraryNavigate(st,p,(int)cats.size(),6,6)==
         LibraryAction::Search);
  st.topIndex=4; p=PadState{}; p.a=true;
  libraryNavigate(st,p,(int)cats.size(),6,6);
  assert(st.sort==SortMode::Recent);
  st.zone=LibraryZone::Grid; p=PadState{}; p.x=true;
  assert(libraryNavigate(st,p,(int)cats.size(),6,6)==
         LibraryAction::GameOptions);
  p=PadState{}; p.a=true;
  assert(libraryNavigate(st,p,(int)cats.size(),6,6)==
         LibraryAction::Launch);
  p=PadState{}; p.b=true;
  assert(libraryNavigate(st,p,(int)cats.size(),6,6)==
         LibraryAction::Exit);
  // Rolagem: 3a fileira rola um passo.
  assert(libraryScrollTarget(0,6,196)==0);
  assert(libraryScrollTarget(12,6,196)==196);
  // Opcoes do jogo: retro tem gerar + opcoes retro.
  auto opts=libraryGameOptions(v);
  bool hasGerar=false,hasRetro=false,hasTrapacas=false;
  for(auto& o:opts){ hasGerar|=o.id=="gerar";
                     hasRetro|=o.id=="retro";
                     hasTrapacas|=o.id=="trapacas"; }
  assert(hasGerar&&hasRetro&&hasTrapacas);
  // Icones/grupos do modal completo (foto): toda opcao tem
  // icone Fluent e grupo; Jogar abre no grupo Jogo.
  for(auto& o:opts){ assert(o.icon>=0xE000); assert(!o.group.empty()); }
  assert(opts[0].id=="jogar"&&opts[0].group=="Jogo");
  assert(libraryGameOptions(catalog[0]).size()==4);
  // Armazenamento da foto: 99% usado, 3,3 GB livres de 238 GB.
  StorageInfo s; s.device="USB 1"; s.valid=true;
  s.freeBytes=3300000000ULL; s.totalBytes=238000000000ULL;
  assert(storageUsedPercent(s)==98);
  assert(storageFreeLine(s)=="3,3 GB livres de 238 GB");
  std::printf("library OK\n");
  return 0;
}
