#include "app/app.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "theme/theme.h"
#include "render/text.h"
#include "system/settings_menu.h"
#include <cctype>
#include <cstdio>
#include "retro/cheats.h"
#include "retro/systems.h"
#include "retro/autoboot.h"
#include "retro/rom_id.h"
#include "retro/cover_gen.h"
#include "ui/icons.h"
// Tela Biblioteca numa tela so (foto Series360, 2026-12-19):
// categorias a esquerda, grade de capas, topo com icones/busca/
// ordenar, rodape de dicas, opcoes do jogo em modal (X) e opcoes
// gerais na engrenagem. Retro e categoria, sem RB/LB.
namespace metrone {
namespace th=theme;
void App::rebuildLibrary(){
  std::string catId=lib_.category>=0&&
      lib_.category<(int)libCats_.size()
      ?libCats_[lib_.category].id:"todos";
  libItems_=buildLibraryItems(catalog_,retroTab_);
  libCats_=libraryCategories(libItems_,retroTab_);
  for(int i=0;i<(int)libCats_.size();i++)
    if(libCats_[i].id==catId) lib_.category=i;
}
const LibraryItem* App::focusedLibraryItem() const {
  if(libCats_.empty()) return nullptr;
  int cat=std::max(0,std::min(lib_.category,(int)libCats_.size()-1));
  std::vector<int> vis=libraryVisible(libItems_,libCats_[cat].id,
                                      lib_.query,lib_.sort);
  if(lib_.focus<0||lib_.focus>=(int)vis.size()) return nullptr;
  return &libItems_[vis[lib_.focus]];
}
void App::toggleLibraryFlag(bool favorite){
  const LibraryItem* it=focusedLibraryItem();
  if(!it) return;
  std::string path=it->game.path;
  int collId=favorite?0:999;
  Collection* coll=nullptr;
  for(Collection& c:state_.collections)
    if(c.id==collId) coll=&c;
  if(!coll){
    state_.collections.push_back({collId,
        favorite?"Favoritos":"Ocultos",{}});
    coll=&state_.collections.back();
  }
  auto& members=coll->members;
  auto found=std::find(members.begin(),members.end(),path);
  if(found!=members.end()) members.erase(found);
  else members.push_back(path);
  store_.saveCollections(state_);  // colecoes.txt nasce no uso
  // Reflete no catalogo/aba e remonta a biblioteca.
  for(Game& g:catalog_) if(g.path==path)
    (favorite?g.favorite:g.hidden)=!((favorite?g.favorite:g.hidden));
  for(RetroTabSystem& s:retroTab_)
    for(Game& g:s.games) if(g.path==path)
      (favorite?g.favorite:g.hidden)=!((favorite?g.favorite:g.hidden));
  rebuildLibrary();
}
// Controle da biblioteca: bordas + repeat nas direcoes (mesmo
// ritmo da estante). Retorna true se consumiu o frame.
bool App::libraryFrame(const PadState& pad){
  if(nav_.screen!=Screen::Library) return false;
  static int hold=0; static PadState prev;
  bool dir=pad.up||pad.down||pad.left||pad.right;
  bool same=pad.up==prev.up&&pad.down==prev.down&&
            pad.left==prev.left&&pad.right==prev.right;
  hold=(dir&&same)?hold+1:0;
  bool repeat=dir&&hold>=24&&(hold-24)%6==0;
  PadState e;
  e.up=(pad.up&&!prev.up)||(repeat&&pad.up);
  e.down=(pad.down&&!prev.down)||(repeat&&pad.down);
  e.left=(pad.left&&!prev.left)||(repeat&&pad.left);
  e.right=(pad.right&&!prev.right)||(repeat&&pad.right);
  e.a=pad.a&&!prev.a; e.b=pad.b&&!prev.b;
  e.x=pad.x&&!prev.x; e.y=pad.y&&!prev.y;
  e.lt=pad.lt&&!prev.lt; e.rt=pad.rt&&!prev.rt;
  e.start=pad.start&&!prev.start; e.back=pad.back&&!prev.back;
  prev=pad; nav_.prevPad=pad;
  if(coverChoiceOpen_) return coverChoiceFrame(e);
  if(cheatModalOpen_){
    int count=(int)cheatEntries_.size();
    if(e.down&&count) cheatModalField_=
        std::min(count-1,cheatModalField_+1);
    if(e.up&&count) cheatModalField_=
        std::max(0,cheatModalField_-1);
    if(e.b||e.x) cheatModalOpen_=false;  // volta ao modal do jogo
    else if(e.a&&count){
      CheatEntry& c=cheatEntries_[cheatModalField_];
      std::string text;
      if(files_.readText(cheatPath_,text)&&
         files_.writeText(cheatPath_,
             setCheatEnabled(text,c.index,!c.enabled))){
        c.enabled=!c.enabled;
        cheatStatus_=std::string(c.enabled?"Ligada: ":"Desligada: ")+
            translateCheatDesc(c.desc);
        std::printf("metrone: cheat %d %s em %s\n",c.index,
            c.enabled?"ligada":"desligada",cheatPath_.c_str());
      } else cheatStatus_="Nao consegui gravar o .cht";
    }
    return true;
  }
  if(gameModalOpen_){
    const LibraryItem* it=focusedLibraryItem();
    if(!it){ gameModalOpen_=false; return true; }
    if(e.y){  // Y no modal: opcoes retro sempre (nunca mudo)
      std::printf("metrone: Y apertado tela=modal jogo=%s\n",
                  it->game.name.c_str());
      if(it->game.platform==Platform::Retro)
        openRetroModal(it->game,"modal");
      else retroStatus_="Y: opcoes retro so em jogo retro";
      return true;
    }
    auto opts=libraryGameOptions(it->game);
    int count=(int)opts.size();
    if(e.down) gameModalField_=std::min(count-1,gameModalField_+2);
    if(e.up) gameModalField_=std::max(0,gameModalField_-2);
    if(e.right) gameModalField_=std::min(count-1,gameModalField_+1);
    if(e.left) gameModalField_=std::max(0,gameModalField_-1);
    if(e.b||e.x) gameModalOpen_=false;
    else if(e.a){
      std::string id=opts[gameModalField_].id;
      if(id=="trapacas"){ openCheatModal(it->game,it->retroSystem); return true; }
      if(id=="alterarcapa"){
        gameModalOpen_=false;
        openCoverChoice(it->game,it->retroSystem);
        return true;
      }
      gameModalOpen_=false;
      if(id=="jogar"){
        if(it->game.platform==Platform::Retro) launchRetro(it->game);
        else platform_.launchTitle(it->game.path);
      } else if(id=="detalhes"||id=="retro"){
        if(it->game.platform==Platform::Retro){
          retroModalOpen_=true; retroModalField_=0;
          retroModalRom_=it->game.path;
        }
      } else if(id=="gerar"&&it->retroSystem>=0){
        RetroGenerateResult gen=generateExecutable(
            it->game,retroTab_[it->retroSystem]);
        retroStatus_=gen.message;
        std::printf("metrone: %s\n",gen.message.c_str());
      } else if(id=="favorito") toggleLibraryFlag(true);
      else if(id=="ocultar") toggleLibraryFlag(false);
    }
    return true;
  }
  if(e.y){  // Y na Biblioteca: modal retro do focado (nunca mudo)
    const LibraryItem* it=focusedLibraryItem();
    std::printf("metrone: Y apertado tela=biblioteca jogo=%s\n",
                it?it->game.name.c_str():"(nenhum)");
    if(it&&it->game.platform==Platform::Retro){
      openRetroModal(it->game,"biblioteca");
      return true;
    }
    // Sem retro focado: Y mostra/esconde categorias (foto).
    lib_.showCategories=!lib_.showCategories;
    if(!lib_.showCategories&&lib_.zone==LibraryZone::Categories)
      lib_.zone=LibraryZone::Grid;
    retroStatus_=it?"Y: categorias (jogo nao e retro)"
                    :"Y: nenhum jogo focado";
    return true;
  }
  if(libCats_.empty()) rebuildLibrary();
  int cat=std::max(0,std::min(lib_.category,(int)libCats_.size()-1));
  std::vector<int> vis=libraryVisible(libItems_,libCats_[cat].id,
                                      lib_.query,lib_.sort);
  int cols=libraryColumns(lib_.showCategories);
  LibraryAction act=libraryNavigate(lib_,e,(int)libCats_.size(),
                                    (int)vis.size(),cols);
  float target=libraryScrollTarget(lib_.focus,cols,th::kLibTileStepY);
  lib_.scroll+=(target-lib_.scroll)*th::kScrollLerp;
  if(std::fabs(target-lib_.scroll)<0.5f) lib_.scroll=target;
  switch(act){
    case LibraryAction::Exit: nav_.screen=Screen::Home; break;
    case LibraryAction::Home: nav_.screen=Screen::Home; break;
    case LibraryAction::Settings: nav_.screen=Screen::Settings; break;
    case LibraryAction::Search: {
      std::string out;
      SystemUiResult r=systemUi_.showKeyboard(
          "Buscar na biblioteca",lib_.query,out);
      if(r==SystemUiResult::Ok){ lib_.query=out; lib_.focus=0; }
      else retroStatus_="Busca: teclado do sistema indisponivel";
      break; }
    case LibraryAction::GameOptions:
      gameModalOpen_=true; gameModalField_=0; break;
    case LibraryAction::Launch: {
      const LibraryItem* it=focusedLibraryItem();
      if(it){
        if(it->game.platform==Platform::Retro)
          launchRetro(it->game);
        else platform_.launchTitle(it->game.path);
      }
      break; }
    default: break;
  }
  return true;
}
static void hint(QuadBatcher& batch,const Assets& assets,int fontTex,
                 float x,const std::string& text,
                 std::uint32_t color){
  drawTextQuads(batch,assets.font(),15,text,x,700,color,fontTex);
}
void App::drawLibrary(QuadBatcher& batch){
  if(libCats_.empty()) rebuildLibrary();
  // Fundo 720p do jogo focado (scraper > snap > libretro),
  // escurecido p/ leitura; sem arte, fica o gradiente escuro.
  bool hasBg=false;
  if(const LibraryItem* it=focusedLibraryItem()){
    hasBg=!it->game.backgroundPath.empty();
    if(hasBg) drawGameBackground(batch,it->game,0.55f);
  }
  // Painel esquerdo + titulo, como na foto.
  float gridX=lib_.showCategories?th::kLibGridX:th::kMarginX;
  if(lib_.showCategories){
    batch.solid({0,0,300,th::kCanvasH},
        hasBg?0xD90E141Cu:th::kLibPanel);
    drawTextQuads(batch,assets_.font(),28,"Biblioteca",
                  th::kLibCatX,92,0xFFFFFFFFu,fontTextureId_);
    float y=150;
    int first=std::max(0,std::min(lib_.category-5,
        std::max(0,(int)libCats_.size()-10)));
    for(int i=first;i<(int)libCats_.size();i++){
      bool sel=i==lib_.category;
      bool zoneFocus=sel&&lib_.zone==LibraryZone::Categories;
      if(sel) batch.solid({th::kLibCatX-14,y-24,244,34},
          zoneFocus?0xFFF2F7EEu:0xFF22303Eu,6);
      if(zoneFocus)  // borda verde da foto
        batch.solid({th::kLibCatX-14,y-24,244,3},th::kLibFocus);
      std::string label=truncateText(assets_.font(),17,
          libCats_[i].label,170);
      drawTextQuads(batch,assets_.font(),17,label,th::kLibCatX,y,
          zoneFocus?0xFF14202Cu:0xFFD7E2EEu,fontTextureId_);
      if(libCats_[i].count>0){
        std::string n=std::to_string(libCats_[i].count);
        float w=measureText(assets_.font(),15,n);
        drawTextQuads(batch,assets_.font(),15,n,
            th::kLibCatX+216-w,y,zoneFocus?0xFF14202Cu:0xFF8FA3B8u,
            fontTextureId_);
      }
      y+=th::kLibCatRowH;
      if(y>530) break;  // nao invade armazenamento  // resto rola com LT/RT (M3: rolagem lista)
    }
    // Armazenamento (foto): anel % + livre/total, se a API der.
    static bool storageTried=false;
    if(!storage_.valid&&!storageTried){
      storageTried=true;
      std::uint64_t freeB=0,totalB=0;
      if(platform_.storageInfo("game:\\",freeB,totalB)){
        storage_.device="Disco"; storage_.freeBytes=freeB;
        storage_.totalBytes=totalB; storage_.valid=true;
      }
    }
    if(storage_.valid){
      int pct=storageUsedPercent(storage_);
      batch.solid({th::kLibCatX-8,596,64,64},
          pct>=90?0xFFE5343Cu:th::kLibFocus,32);
      batch.solid({th::kLibCatX-2,602,52,52},th::kLibPanel,26);
      std::string p=std::to_string(pct)+"%";
      float w=measureText(assets_.font(),17,p);
      drawTextQuads(batch,assets_.font(),17,p,
          th::kLibCatX+24-w*0.5f,634,0xFFFFFFFFu,fontTextureId_);
      drawTextQuads(batch,assets_.font(),15,storage_.device,
          th::kLibCatX+72,616,0xFFFFFFFFu,fontTextureId_);
      drawTextQuads(batch,assets_.font(),15,
          truncateText(assets_.font(),15,storageFreeLine(storage_),
                       180),
          th::kLibCatX+72,640,0xFF8FA3B8u,fontTextureId_);
    }
  }
  // Topo: icones Início/Biblioteca/Config (foto), sublinhado
  // verde so sob o ativo, sem cruzar texto.
  const std::uint32_t topIcons[3]={icon::kHome,icon::kLibraryFilled,
                                   icon::kSettings};
  const float iconX[3]={gridX+120,gridX+190,gridX+260};
  for(int i=0;i<3;i++){
    float x=iconX[i];
    bool sel=lib_.zone==LibraryZone::Top&&lib_.topIndex==i;
    if(sel) batch.solid({x-10,44,52,52},0xFF22303Eu,8);
    drawIcon(batch,assets_.font(),topIcons[i],30,x,82,
        i==1?0xFFFFFFFFu:0xFF8FA3B8u,fontTextureId_);
    if(i==1) batch.solid({x+3,92,24,3},th::kLibFocus,1);
  }
  float searchX=th::kCanvasW-th::kMarginX-260;
  bool searchSel=lib_.zone==LibraryZone::Top&&lib_.topIndex==3;
  batch.solid({searchX,48,260,40},
      searchSel?0xFF2A3A4Au:0xFF1B2634u,20);
  drawIcon(batch,assets_.font(),icon::kSearch,20,searchX+16,78,
           0xFF8FA3B8u,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,
      lib_.query.empty()?"Buscar na biblioteca":lib_.query,
      searchX+44,74,0xFFB9C6D4u,fontTextureId_);
  bool sortSel=lib_.zone==LibraryZone::Top&&lib_.topIndex==4;
  batch.solid({searchX+30,96,230,34},
      sortSel?0xFF2A3A4Au:0xFF1B2634u,4);
  drawTextQuads(batch,assets_.font(),15,
      std::string("Ordenar: ")+librarySortLabel(lib_.sort),
      searchX+46,119,0xFFD7E2EEu,fontTextureId_);
  // Grade de capas (6 colunas com categorias, como na foto).
  int cat=std::max(0,std::min(lib_.category,(int)libCats_.size()-1));
  std::vector<int> vis=libraryVisible(libItems_,libCats_[cat].id,
                                      lib_.query,lib_.sort);
  int cols=libraryColumns(lib_.showCategories);
  if(vis.empty())
    drawTextQuads(batch,assets_.font(),20,
        lib_.query.empty()?"Nada nesta categoria ainda."
                          :"Nada encontrado para a busca.",
        gridX,300,0xFF8FA3B8u,fontTextureId_);
  for(int pass=0;pass<2;pass++)
    for(int i=0;i<(int)vis.size();i++){
      bool focused=i==lib_.focus&&lib_.zone==LibraryZone::Grid;
      if(focused!=(pass==1)) continue;
      int col=i%cols,row=i/cols;
      Rect r{gridX+col*th::kLibTileStepX,
             th::kLibGridY+row*th::kLibTileStepY-lib_.scroll,
             th::kLibTileW,th::kLibTileH};
      if(r.bottom()<th::kLibGridY-10||r.y>640) continue;
      drawTile(batch,r,libItems_[vis[i]].game,focused,1.0f);
      if(focused)  // borda verde da foto por cima do foco branco
        batch.solid({r.x-3,r.y-3,r.w+6,3},th::kLibFocus);
    }
  // Nome + categoria do focado embaixo da grade.
  if(const LibraryItem* it=focusedLibraryItem()){
    drawTextQuads(batch,assets_.font(),20,
        truncateText(assets_.font(),20,it->game.name,520),
        gridX,672,0xFFFFFFFFu,fontTextureId_);
    float nameW=measureText(assets_.font(),20,
        truncateText(assets_.font(),20,it->game.name,520));
    drawTextQuads(batch,assets_.font(),15,it->categoryLabel,
        gridX+nameW+18,672,0xFF8FA3B8u,fontTextureId_);
  }
  if(!retroStatus_.empty())
    drawTextQuads(batch,assets_.font(),15,
        truncateText(assets_.font(),15,retroStatus_,760),
        gridX,644,0xFFFFFF00u,fontTextureId_);
  // Rodape de dicas com icones dos botoes (foto).
  auto foot=[&](float x,std::uint32_t btn,const std::string& text,
                std::uint32_t color){
    drawIcon(batch,assets_.font(),btn,22,x,704,0xFFFFFFFFu,
             fontTextureId_);
    hint(batch,assets_,fontTextureId_,x+28,text,color);
    return x+28+measureText(assets_.font(),15,text)+26;
  };
  float fx=th::kLibCatX;
  fx=foot(fx,icon::kBtnA,lib_.zone==LibraryZone::Categories
      ?"Voltar pras capas":"Abrir",0xFFD7E2EEu);
  fx=foot(fx,icon::kBtnB,"Sair",0xFFD7E2EEu);
  fx=foot(fx,icon::kBtnY,"Opcoes retro",0xFFD7E2EEu);
  fx=foot(fx,icon::kBtnX,"Opcoes do jogo",0xFFD7E2EEu);
  drawIcon(batch,assets_.font(),icon::kBtnLt,22,fx,704,
           0xFFFFFFFFu,fontTextureId_);
  drawIcon(batch,assets_.font(),icon::kBtnRt,22,fx+24,704,
           0xFFFFFFFFu,fontTextureId_);
  hint(batch,assets_,fontTextureId_,fx+52,"Categoria",0xFFD7E2EEu);
  if(gameModalOpen_) drawGameOptions(batch);
  if(cheatModalOpen_) drawCheatModal(batch);
  if(coverChoiceOpen_) drawCoverChoice(batch);
}
void App::openCheatModal(const Game& g,int retroSystem){
  // Candidatos + traducao p/ device path: ler o alias Hdd1:\
  // direto nao abre no console (bug "nao tem os cht do Salvia").
  std::string coreFile=retroSystem>=0&&
      retroSystem<(int)retroTab_.size()
      ?retroTab_[retroSystem].coreFile:"";
  cheatTried_=cheatFileCandidates(config_,g,coreFile);
  {
    // Baixado pelo Salvia: <hash>_<CRC32 da ROM>.cht na pasta
    // do core. Sem listar a pasta, esse arquivo e invisivel.
    std::string rom;
    for(const std::string& dev:devicePathCandidates(g.path))
      if(files_.readText(dev,rom)) break;
    if(!rom.empty()&&rom.size()<=64u<<20){
      char crcHex[16];
      std::snprintf(crcHex,sizeof crcHex,"%08x",crc32Rom(rom));
      std::string suffix=std::string("_")+crcHex+".cht";
      std::vector<std::string> hashHits;
      std::vector<std::string> dirs;
      for(const std::string& cand:cheatTried_){
        size_t slash=cand.find_last_of("\\/");
        if(slash==std::string::npos) continue;
        std::string dir=cand.substr(0,slash);
        if(std::find(dirs.begin(),dirs.end(),dir)==dirs.end())
          dirs.push_back(dir);
      }
      for(const std::string& dir:dirs){
        std::vector<StateDirEntry> entries;
        bool listed=false;
        for(const std::string& dev:devicePathCandidates(dir))
          if(files_.listDir(dev,entries)){ listed=true; break; }
        if(!listed) continue;
        for(const StateDirEntry& e:entries){
          std::string low=e.name;
          for(char& c:low) c=(char)std::tolower((unsigned char)c);
          if(low.size()>suffix.size()&&
             low.compare(low.size()-suffix.size(),
                         suffix.size(),suffix)==0)
            hashHits.push_back(dir+"\\"+e.name);
        }
        if(!hashHits.empty()) break;
      }
      // Baixado vence o manual na resolucao do Salvia: vai antes.
      cheatTried_.insert(cheatTried_.begin(),
                         hashHits.begin(),hashHits.end());
    }
  }
  cheatPath_=cheatTried_.empty()?"":cheatTried_[0];
  cheatGameName_=g.name;
  cheatEntries_.clear(); cheatModalField_=0; cheatStatus_="";
  for(const std::string& cand:cheatTried_){
    std::string text;
    bool found=false;
    for(const std::string& dev:devicePathCandidates(cand))
      if(files_.readText(dev,text)){
        cheatPath_=dev; found=true; break; }
    if(found){
      cheatEntries_=parseCheats(text);
      if(!cheatEntries_.empty()) break;
    }
  }
  cheatModalOpen_=true;
  std::printf("metrone: trapacas de %s: %d em %s (tentados %u)\n",
      g.name.c_str(),(int)cheatEntries_.size(),
      cheatPath_.c_str(),(unsigned)cheatTried_.size());
  for(size_t i=0;i<cheatTried_.size()&&i<4;i++)
    std::printf("metrone: cht tentado %s\n",
                cheatTried_[i].c_str());
}
void App::drawCheatModal(QuadBatcher& batch){
  batch.solid({0,0,th::kCanvasW,th::kCanvasH},0xCC000000u);
  const float x=190,y=90,w=900,h=540;
  batch.solid({x,y,w,h},0xFF14202Cu,10);
  batch.solid({x,y,w,3},th::kLibFocus,1);
  drawIcon(batch,assets_.font(),icon::kStar,28,x+28,y+52,
           0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),28,
      truncateText(assets_.font(),28,
          "Trapacas - "+cheatGameName_,700),
      x+68,y+50,0xFFFFFFFFu,fontTextureId_);
  std::string sub=cheatEntries_.empty()
      ?"Nenhum .cht para este jogo ainda"
      :std::to_string(cheatsEnabledCount(cheatEntries_))+" de "+
       std::to_string(cheatEntries_.size())+" ligadas";
  drawTextQuads(batch,assets_.font(),15,sub,x+68,y+78,
                0xFF8FA3B8u,fontTextureId_);
  if(cheatEntries_.empty()){
    drawTextQuads(batch,assets_.font(),17,
        "Baixe no Salvia: abra o jogo, menu Cheats > Download",
        x+40,y+150,0xFFE8EEF4u,fontTextureId_);
    drawTextQuads(batch,assets_.font(),17,
        "cheats. O arquivo esperado e:",
        x+40,y+182,0xFFE8EEF4u,fontTextureId_);
    float ty=y+220;
    for(size_t i=0;i<cheatTried_.size()&&i<3;i++){
      drawTextQuads(batch,assets_.font(),15,
          truncateText(assets_.font(),15,cheatTried_[i],820),
          x+40,ty,0xFF8FA3B8u,fontTextureId_);
      ty+=26;
    }
    if(cheatTried_.size()>3)
      drawTextQuads(batch,assets_.font(),15,
          "+ "+std::to_string(cheatTried_.size()-3)+
          " variantes (core/sistema/nome) tentadas",
          x+40,ty,0xFF8FA3B8u,fontTextureId_);
  }
  const int visible=8;
  int first=std::max(0,std::min(cheatModalField_-visible+1,
      std::max(0,(int)cheatEntries_.size()-visible)));
  float ry=y+110;
  for(int i=first;i<(int)cheatEntries_.size()&&
       i<first+visible;i++){
    const CheatEntry& c=cheatEntries_[i];
    bool sel=i==cheatModalField_;
    batch.solid({x+24,ry,w-48,46},
        sel?0xFFFFFFFFu:0xFF22303Eu,6);
    if(sel) batch.solid({x+24,ry,w-48,3},th::kLibFocus,1);
    // Pilula liga/desliga a esquerda.
    batch.solid({x+40,ry+9,92,28},
        c.enabled?0xFF1F6F43u:0xFF3A4A5Au,14);
    std::string pill=c.enabled?"LIGADA":"DESLIG.";
    float pw=measureText(assets_.font(),15,pill);
    drawTextQuads(batch,assets_.font(),15,pill,
        x+86-pw*0.5f,ry+29,0xFFFFFFFFu,fontTextureId_);
    std::string label=c.desc.empty()?"Trapaca "+
        std::to_string(c.index+1):translateCheatDesc(c.desc);
    drawTextQuads(batch,assets_.font(),17,
        truncateText(assets_.font(),17,label,560),
        x+150,ry+30,sel?0xFF14202Cu:0xFFFFFFFFu,fontTextureId_);
    if(!c.code.empty())
      drawTextQuads(batch,assets_.font(),15,
          truncateText(assets_.font(),15,c.code,170),
          x+w-200,ry+30,sel?0xFF3A4A5Au:0xFF8FA3B8u,
          fontTextureId_);
    ry+=54;
  }
  if(!cheatStatus_.empty())
    drawTextQuads(batch,assets_.font(),15,
        truncateText(assets_.font(),15,cheatStatus_,820),
        x+40,y+h-58,0xFFFFFF00u,fontTextureId_);
  drawIcon(batch,assets_.font(),icon::kBtnA,22,x+40,y+h-16,
           0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,"Liga/desliga",
      x+68,y+h-22,0xFFD7E2EEu,fontTextureId_);
  drawIcon(batch,assets_.font(),icon::kBtnB,22,x+230,y+h-16,
           0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,"Voltar",
      x+258,y+h-22,0xFFD7E2EEu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,
      "Estado gravado no .cht; o Salvia pode comecar desligado",
      x+380,y+h-22,0xFF8FA3B8u,fontTextureId_);
}
void App::drawGameOptions(QuadBatcher& batch){
  const LibraryItem* it=focusedLibraryItem();
  if(!it) return;
  const Game& g=it->game;
  auto opts=libraryGameOptions(g);
  // Fundo 720p do jogo (scraper > snap > libretro) cover-crop
  // escurecido; sem fundo, capa ampliada; sem nada, painel.
  batch.solid({0,0,th::kCanvasW,th::kCanvasH},0xF20B1118u);
  if(!g.backgroundPath.empty())
    drawGameBackground(batch,g,0.45f);
  else { int bw=0,bh=0;
    int tex=pngTexture(g.coverPath,bw,bh);
    if(tex>=0) batch.image({0,0,th::kCanvasW,th::kCanvasH},tex,
                           {0,0,1,1},0.35f);
    batch.solid({0,0,th::kCanvasW,th::kCanvasH},0x99000000u); }
  // Layout deterministico 1280x720 margem 69 (foto 2026-12-19:
  // grupos sobrepostos e descricao cortada): capa 69..249,
  // acoes 278..790, descricao 822..1211, rodape em 700.
  drawTile(batch,{69,140,180,254},g,false,0.0f);
  float sy=410;
  auto seal=[&](std::uint32_t ic,const std::string& text){
    if(sy>610) return;
    batch.solid({69,sy,180,34},0xCC1B2634u,17);
    drawIcon(batch,assets_.font(),ic,20,82,sy+27,0xFFD7E2EEu,
             fontTextureId_);
    drawTextQuads(batch,assets_.font(),15,
        truncateText(assets_.font(),15,text,128),110,sy+23,
        0xFFFFFFFFu,fontTextureId_);
    sy+=42;
  };
  if(g.platform==Platform::Retro){
    // ZIP/7z e tamanho comprimido, nao o do cartucho: sem selo.
    std::string ext=fileExtension(g.path);
    std::string cart=(ext=="zip"||ext=="7z")?""
        :retroCartSizeLabel(g.systemId,g.sizeBytes);
    if(!cart.empty()) seal(icon::kGames,cart);
  }
  if(g.playSeconds>0){
    std::uint64_t m=g.playSeconds/60;
    seal(icon::kClock,m>=60?std::to_string(m/60)+" h "+
         std::to_string(m%60)+" min":std::to_string(m)+" min");
  }
  if(g.lastPlayedRank==1) seal(icon::kHistory,"aberto hoje");
  else if(g.lastPlayedRank>1) seal(icon::kHistory,"recente");
  if(g.hasState) seal(icon::kPlay,"continuar (state)");
  else if(g.hasSave) seal(icon::kCheck,"save presente");
  if(g.hasCheat) seal(icon::kStar,"cheats");
  const float x=278,colW=250,gap=12,rowH=42;
  drawTextQuads(batch,assets_.font(),34,
      truncateText(assets_.font(),34,g.name,512),x,182,
      0xFFFFFFFFu,fontTextureId_);
  char idLine[128];
  std::snprintf(idLine,sizeof idLine,"%s  -  ID %08X",
                it->categoryLabel.c_str(),g.titleId);
  drawTextQuads(batch,assets_.font(),15,
      truncateText(assets_.font(),15,idLine,512),x,210,
      0xFFB9C6D4u,fontTextureId_);
  auto button=[&](size_t i,float bx,float by,float bw){
    bool sel=(int)i==gameModalField_;
    batch.solid({bx,by,bw,rowH},sel?0xFFFFFFFFu:0xCC2A3A4Au,6);
    if(sel) batch.solid({bx,by,bw,3},th::kLibFocus,1);
    drawIcon(batch,assets_.font(),opts[i].icon,22,bx+14,by+32,
        sel?0xFF14202Cu:0xFFFFFFFFu,fontTextureId_);
    // Baseline by+29: glifo 15 centrado na barra de 42.
    drawTextQuads(batch,assets_.font(),15,
        truncateText(assets_.font(),15,opts[i].label,bw-54),
        bx+46,by+29,sel?0xFF14202Cu:0xFFFFFFFFu,fontTextureId_);
  };
  float gy=228;
  size_t i=0;
  if(!opts.empty()&&opts[0].id=="jogar"){
    button(0,x,gy,2*colW+gap); gy+=rowH+16; i=1;
  }
  while(i<opts.size()){
    std::string group=opts[i].group;
    drawTextQuads(batch,assets_.font(),15,group,x,gy+14,
                  0xFF8FA3B8u,fontTextureId_);
    float gw=measureText(assets_.font(),15,group);
    batch.solid({x+gw+12,gy+9,2*colW+gap-gw-12,1},0xFF3A4A5Au);
    gy+=24;
    int col=0;
    while(i<opts.size()&&opts[i].group==group){
      button(i,x+col*(colW+gap),gy,colW);
      i++; col++;
      if(col==2){ col=0; gy+=rowH+8; }
    }
    if(col==1) gy+=rowH+8;
    gy+=12;
  }
  // Descricao a direita, dentro da margem (822..1211).
  const float dx=822,dw=th::kCanvasW-th::kMarginX-dx;
  drawTextQuads(batch,assets_.font(),15,
      truncateText(assets_.font(),15,it->categoryLabel,dw),dx,182,
      0xFFB9C6D4u,fontTextureId_);
  std::string desc=it->description;
  if(desc.empty()&&g.platform==Platform::Retro){
    char idb[16];
    std::snprintf(idb,sizeof idb,"%08X",g.titleId);
    files_.readText(store_.paths().join(
        std::string("cache\\")+idb+".txt"),desc);
  }
  if(desc.empty()&&g.platform==Platform::Retro)
    desc="Jogo retro via Salvia. Opcoes de shader, patch e "
         "controle no modal retro.";
  float dy=214;
  std::string line,word;
  auto flush=[&](){
    if(line.empty()) return;
    drawTextQuads(batch,assets_.font(),15,line,dx,dy,
                  0xFFE8EEF4u,fontTextureId_);
    dy+=23; line.clear();
  };
  for(size_t k=0;k<=desc.size();k++){
    if(k==desc.size()||desc[k]==' '||desc[k]=='\n'){
      std::string cand=line.empty()?word:line+" "+word;
      if(measureText(assets_.font(),15,cand)>dw&&!line.empty()){
        flush(); line=word;
      } else line=cand;
      word.clear();
      if(k<desc.size()&&desc[k]=='\n') flush();
      if(dy>520) break;
    } else word+=desc[k];
  }
  flush();
  { int cw=0,ch=0;  // cartucho/midia do Salvia, se houver
    int tex=pngTexture(g.cartPath,cw,ch);
    if(tex>=0&&cw>0&&ch>0&&dy<560){
      float tw=150.0f,th2=tw*ch/cw;
      if(th2>150){ th2=150; tw=th2*cw/ch; }
      batch.image({dx,dy+10,tw,th2},tex,{0,0,1,1});
    } }
  drawIcon(batch,assets_.font(),icon::kBtnA,22,69,704,
           0xFFFFFFFFu,fontTextureId_);
  hint(batch,assets_,fontTextureId_,97,"Selecionar",0xFFD7E2EEu);
  drawIcon(batch,assets_.font(),icon::kBtnB,22,230,704,
           0xFFFFFFFFu,fontTextureId_);
  hint(batch,assets_,fontTextureId_,258,"Voltar",0xFFD7E2EEu);
}
void App::drawSettings(QuadBatcher& batch){
  drawTextQuads(batch,assets_.font(),34,"Configuracoes",
                th::kMarginX,100,0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,
      "Opcoes gerais da dash. B volta.",th::kMarginX,130,
      0xFF8FA3B8u,fontTextureId_);
  const auto& items=settingsItems();
  for(int i=0;i<(int)items.size();i++){
    float y=188+46.0f*i;
    if(i==nav_.settingsIndex)
      batch.solid({th::kMarginX-14,y-32,560,44},0xFF1F6F43u,6);
    drawTextQuads(batch,assets_.font(),20,items[i].label,
                  th::kMarginX,y,0xFFFFFFFFu,fontTextureId_);
  }
  if(!libraryDiag_.empty()){ drawLibraryDiag(batch); return; }
  drawTextQuads(batch,assets_.font(),15,
      "Atualizar biblioteca: revarre as pastas de ROM do Salvia "
      "e as capas.",
      th::kMarginX,540,0xFF8FA3B8u,fontTextureId_);
  if(!libraryStatus_.empty())
    drawTextQuads(batch,assets_.font(),17,
        truncateText(assets_.font(),17,libraryStatus_,1100),
        th::kMarginX,572,0xFFFFFF00u,fontTextureId_);
  drawTextQuads(batch,assets_.font(),17,
      "Atualizacao (OTA GitHub): X verifica, A baixa/aplica "
      "com confirmacao.",
      th::kMarginX,612,0xFFFFFFFFu,fontTextureId_);
  if(!otaStatus_.empty())
    drawTextQuads(batch,assets_.font(),15,
        truncateText(assets_.font(),15,otaStatus_,1100),
        th::kMarginX,644,0xFFFFFF00u,fontTextureId_);
}
} // namespace metrone
