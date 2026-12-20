#include "app/app.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include "theme/theme.h"
#include "render/text.h"
#include "retro/cover_gen.h"
#include "retro/png_min.h"
#include "retro/rom_id.h"
#include "retro/systems.h"
#include "ui/icons.h"
// Modal Alterar capa (fluxo do dono 2026-12-19): arte do
// scraper/Salvia primeiro; libretro baixando PELO NOME (variantes
// do arquivo BR/US/EU), sem exigir casamento por CRC. CRC/DAT em
// cache vira so sugestao de nome canonico quando casa. Previa COM
// faixa do console+logo, A grava e o tile atualiza na hora, B
// volta mantendo a capa atual.
namespace metrone {
namespace th=theme;
static bool readAlias(IStateFiles& f,const std::string& alias,
                      std::string& out){
  for(const std::string& c:devicePathCandidates(alias))
    if(f.readText(c,out)) return true;
  return false;
}
static bool isPng(const std::vector<std::uint8_t>& d){
  static const std::uint8_t sig[8]={0x89,'P','N','G',13,10,26,10};
  return d.size()>8&&std::equal(sig,sig+8,d.begin());
}
static RgbaImage shrinkPreview(const RgbaImage& in){
  if(!in.valid()||in.w<=212) return in;
  RgbaImage out; out.w=212; out.h=300;
  out.px.resize((size_t)out.w*out.h*4);
  for(int y=0;y<out.h;y++) for(int x=0;x<out.w;x++){
    const std::uint8_t* sp=&in.px[((size_t)(y*in.h/out.h)*in.w+
                                   x*in.w/out.w)*4];
    std::uint8_t* dp=&out.px[((size_t)y*out.w+x)*4];
    dp[0]=sp[0]; dp[1]=sp[1]; dp[2]=sp[2]; dp[3]=sp[3];
  }
  return out;
}
static std::string cacheKey(const std::string& s){
  std::string o;
  for(char c:s) o+=std::isalnum((unsigned char)c)?c:'_';
  return o;
}
void App::openCoverChoice(const Game& g,int retroSystem){
  coverChoiceTarget_=g; coverChoiceSystem_=retroSystem;
  coverChoiceGame_=g.name; coverChoices_.clear();
  coverChoiceField_=0; coverChoiceStatus_="";
  coverChoiceOpen_=true;
  const RetroSystem* sys=findRetroSystem(g.systemId);
  // 1) CRC e OPCIONAL: so sugere nome canonico se o DAT ja
  // estiver em cache. Nada de baixar DAT nem travar o modal;
  // sem casamento (ou sem DAT), baixa pelo nome do arquivo.
  RomIdentity id;
  std::string rom;
  if(readAlias(files_,g.path,rom)&&rom.size()<=64u<<20){
    id.crc=crc32Rom(rom); id.size=rom.size();
    if(sys&&!sys->thumbSystem.empty()){
      std::string datPath=store_.paths().join(
          "cache\\dat\\"+sys->id+"-nointro.dat");
      std::string dat;
      if(files_.exists(datPath)&&files_.readText(datPath,dat)&&
         !dat.empty())
        id=identifyRomInDat(dat,id.crc,id.size);
    }
  }
  coverChoiceId_=id.matched
      ?"Baixar pelo nome (CRC so sugere: "+id.canonical+")"
      :"Baixar pelo nome: variantes do arquivo, sem exigir CRC";
  std::printf("metrone: alterar capa %s: %s\n",g.name.c_str(),
              coverChoiceId_.c_str());
  if(!sys||sys->thumbSystem.empty()){
    coverChoiceStatus_="Sem sistema libretro p/ "+g.systemId;
    return;
  }
  if(!http_) http_=createHttpsClient();
  // 2) Candidatos sempre pelo nome: variantes BR/US/EU do
  // arquivo, boxart/snap/title; canonico do CRC (se casou) como
  // sugestao extra. So raw, teto de 12 previas.
  std::vector<std::string> names=libretroNameCandidates(
      g.name,g.path,id.canonical);
  std::string display=retroSystem>=0&&
      retroSystem<(int)retroTab_.size()
      ?retroTab_[retroSystem].display:sys->name;
  RgbaImage logo; std::string logoBytes;
  if(retroSystem>=0&&retroSystem<(int)retroTab_.size()){
    const RetroTabSystem& rs=retroTab_[retroSystem];
    if(readAlias(files_,rs.titlePath,logoBytes))
      decodePng(logoBytes,logo);
    if(!logo.valid()&&!rs.assetsDir.empty()&&
       readAlias(files_,rs.assetsDir+"\\title.png",logoBytes))
      decodePng(logoBytes,logo);
  }
  char tid[16];
  std::snprintf(tid,sizeof tid,"%08X",
                g.titleId?g.titleId:retroTitleId(g.systemId,g.name));
  files_.ensureDir(store_.paths().join("cache\\escolha"));
  auto addCandidate=[&](const std::string& label,
                        const std::string& raw)->bool{
    for(const CoverChoice& c:coverChoices_)
      if(c.rawBytes==raw) return false;
    RgbaImage art;
    if(!decodePng(raw,art)) return false;
    RgbaImage prev=config_.retroCoverBanner
        ?composeRetroCover(g.systemId,display,g.name,logo,art):art;
    std::string path=store_.paths().join(
        "cache\\escolha\\"+std::string(tid)+"-"+
        std::to_string(coverChoices_.size())+".png");
    if(!files_.writeText(path,encodePng(shrinkPreview(prev))))
      return false;
    pngTextureIds_.erase(path);
    coverChoices_.push_back({label,path,raw});
    return true;
  };
  // 2a) Scraper/Salvia primeiro: images.bin extraido
  // (cache\arte), box2d/cart/snap soltos nos assets dele.
  {
    std::string raw;
    std::string extracted=store_.paths().join(
        std::string("cache\\arte\\")+tid+".png");
    if(readAlias(files_,extracted,raw))
      addCandidate("Scraper/Salvia (images.bin)",raw);
    if(retroSystem>=0&&retroSystem<(int)retroTab_.size()){
      const std::string& assets=retroTab_[retroSystem].assetsDir;
      std::string stem=g.path;
      size_t slash=stem.find_last_of("\\/");
      if(slash!=std::string::npos) stem=stem.substr(slash+1);
      size_t dot=stem.rfind('.');
      if(dot!=std::string::npos) stem=stem.substr(0,dot);
      for(const char* kind:{"box2d","cart","cartridge","box3d",
                             "snap","snaptit"}){
        for(const std::string& n:{stem,g.name,
            stem+" (Brazil)",stem+" (USA)",stem+" (Europe)",
            g.name+" (Brazil)",g.name+" (USA)"}){
          if(readAlias(files_,assets+"\\"+kind+"\\"+n+".png",raw))
            addCandidate(std::string("Scraper/Salvia (")+kind+")",
                         raw);
        }
      }
    }
  }
  // Download sem congelar: overlay redesenhado entre candidatos
  // e durante cada download (progresso por bytes), timeout
  // curto por candidato, cache de acertos p/ nao rebaixar e
  // teto de tentativas. Sincrono, mas a tela anda o tempo todo.
  files_.ensureDir(store_.paths().join("cache\\escolha-raw"));
  int attempts=0;
  for(const char* kind:{"Named_Boxarts","Named_Snaps",
                         "Named_Titles"}){
    if((int)coverChoices_.size()>=6&&
       std::string(kind)!="Named_Boxarts") break;
    for(const std::string& name:names){
      if((int)coverChoices_.size()>=12||attempts>=18) break;
      std::vector<std::string> urls=libretroThumbUrls(
          sys->thumbSystem,kind,{name});
      if(urls.empty()) continue;
      std::string rawPath=store_.paths().join(
          "cache\\escolha-raw\\"+std::string(tid)+"-"+
          cacheKey(std::string(kind)+"-"+name)+".png");
      std::string raw;
      if(files_.exists(rawPath)&&files_.readText(rawPath,raw)&&
         isPng(std::vector<std::uint8_t>(raw.begin(),raw.end()))){
        // cache: sem rede, sem travar
      } else {
        attempts++;
        netProgress("Baixar pelo nome: "+name+" ("+
                    std::to_string(attempts)+")...");
        std::vector<std::uint8_t> body;
        std::size_t shown=0;
        auto prog=[&](std::size_t got,std::size_t){
          if(got-shown>=64u<<10){
            shown=got;
            netProgress("Baixando capa: "+name+" ("+
                        std::to_string(got>>10)+" KB)");
          }
        };
        if(!http_->get(urls[0],body,prog,8u<<20,4)||!isPng(body))
          continue;
        raw.assign(body.begin(),body.end());
        files_.writeText(rawPath,raw);
      }
      std::string kindLabel=std::string(kind)=="Named_Boxarts"
          ?"caixa":std::string(kind)=="Named_Snaps"?"tela":"titulo";
      addCandidate(name==id.canonical&&id.matched
          ?"Libretro (sugestao CRC): "+name+" ("+kindLabel+")"
          :"Baixar pelo nome: "+name+" ("+kindLabel+")",raw);
    }
    if((int)coverChoices_.size()>=12) break;
  }
  netStatus_.clear();
  if(coverChoices_.empty())
    coverChoiceStatus_="Nenhuma capa achada (scraper nem libretro)";
  std::printf("metrone: alterar capa %s: %d candidato(s)\n",
              g.name.c_str(),(int)coverChoices_.size());
}
bool App::coverChoiceFrame(const PadState& e){
  if(!coverChoiceOpen_) return false;
  int count=(int)coverChoices_.size();
  if(e.left&&count)
    coverChoiceField_=(coverChoiceField_+count-1)%count;
  if(e.right&&count)
    coverChoiceField_=(coverChoiceField_+1)%count;
  if(e.b){  // volta ao modal do jogo, capa atual mantida
    coverChoiceOpen_=false; gameModalOpen_=true;
    return true;
  }
  if(e.a&&count){
    const CoverChoice& c=coverChoices_[coverChoiceField_];
    char tid[16];
    const Game& g=coverChoiceTarget_;
    std::snprintf(tid,sizeof tid,"%08X",
        g.titleId?g.titleId:retroTitleId(g.systemId,g.name));
    std::string dest=store_.paths().join(
        std::string("capas\\")+tid+".png");
    files_.ensureDir(store_.paths().coversDir());
    files_.ensureDir(store_.paths().join("cache\\capa-escolhida"));
    std::string back;
    bool ok=files_.writeText(dest,c.rawBytes)&&
            files_.readText(dest,back)&&
            back.size()==c.rawBytes.size();
    if(ok){
      // Escolha manual manda sobre o scraper; sidecar limpo
      // forca recompor a faixa com a arte nova.
      files_.writeText(store_.paths().join(
          std::string("cache\\capa-escolhida\\")+tid+".txt"),
          c.label+"\n");
      files_.writeText(store_.paths().join(
          std::string("cache\\capas-faixa\\")+tid+".png.src"),"");
      resolveRetroCoverPaths(files_,config_,store_.paths(),
                             retroTab_);
      for(RetroTabSystem& s:retroTab_)
        for(Game& gg:s.games)
          if(gg.path==g.path) pngTextureIds_.erase(gg.coverPath);
      rebuildLibrary();
      retroStatus_="Capa alterada (com faixa): "+c.label;
      std::printf("metrone: capa escolhida %s -> %s\n",
                  g.name.c_str(),dest.c_str());
      coverChoiceOpen_=false; gameModalOpen_=true;
    } else {
      coverChoiceStatus_="Nao gravou a capa em "+dest;
      std::printf("metrone: capa escolhida FALHOU %s\n",
                  dest.c_str());
    }
  }
  return true;
}
void App::drawCoverChoice(QuadBatcher& batch){
  batch.solid({0,0,th::kCanvasW,th::kCanvasH},0xCC000000u);
  const float x=140,y=70,w=1000,h=580;
  batch.solid({x,y,w,h},0xFF14202Cu,10);
  batch.solid({x,y,w,3},th::kLibFocus,1);
  drawIcon(batch,assets_.font(),icon::kImage,28,x+28,y+52,
           0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),28,
      truncateText(assets_.font(),28,
          "Alterar capa - "+coverChoiceGame_,800),
      x+68,y+50,0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,
      truncateText(assets_.font(),15,coverChoiceId_,900),
      x+68,y+80,0xFF8FA3B8u,fontTextureId_);
  if(coverChoices_.empty()){
    drawTextQuads(batch,assets_.font(),17,
        coverChoiceStatus_.empty()?"Buscando capas..."
                                 :coverChoiceStatus_,
        x+40,y+180,0xFFE8EEF4u,fontTextureId_);
  } else {
    // Previa grande com faixa + vizinhas menores.
    int count=(int)coverChoices_.size();
    for(int d=-1;d<=1;d++){
      int i=(coverChoiceField_+d+count)%count;
      if(count==1&&d!=0) continue;
      float cw=d==0?300:190, ch=cw*600.0f/424.0f;
      float cx=x+w/2-cw/2+d*330, cy=y+110+(424-ch)/2;
      int tw=0,thh=0;
      int tex=pngTexture(coverChoices_[i].previewPath,tw,thh);
      batch.solid({cx-4,cy-4,cw+8,ch+8},
          d==0?0xFFFFFFFFu:0xFF3A4A5Au,6);
      if(tex>=0) batch.image({cx,cy,cw,ch},tex,{0,0,1,1},
                             d==0?1.0f:0.55f);
    }
    const CoverChoice& c=coverChoices_[coverChoiceField_];
    std::string label=std::to_string(coverChoiceField_+1)+"/"+
        std::to_string(count)+"  "+c.label;
    float lw=measureText(assets_.font(),17,label);
    drawTextQuads(batch,assets_.font(),17,
        truncateText(assets_.font(),17,label,900),
        x+w/2-std::min(lw,900.0f)/2,y+h-64,0xFFFFFFFFu,
        fontTextureId_);
  }
  if(!coverChoiceStatus_.empty()&&!coverChoices_.empty())
    drawTextQuads(batch,assets_.font(),15,
        truncateText(assets_.font(),15,coverChoiceStatus_,900),
        x+40,y+h-92,0xFFFFFF00u,fontTextureId_);
  drawIcon(batch,assets_.font(),icon::kBtnA,22,x+40,y+h-16,
           0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,"Usar esta capa",
      x+68,y+h-22,0xFFD7E2EEu,fontTextureId_);
  drawIcon(batch,assets_.font(),icon::kBtnB,22,x+280,y+h-16,
           0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,"Voltar",
      x+308,y+h-22,0xFFD7E2EEu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,
      "Esquerda/direita troca a previa (ja com faixa)",
      x+430,y+h-22,0xFF8FA3B8u,fontTextureId_);
}
} // namespace metrone
