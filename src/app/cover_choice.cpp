#include "app/app.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include "theme/theme.h"
#include "render/text.h"
#include "retro/cover_gen.h"
#include "retro/png_min.h"
#include "retro/jpeg_min.h"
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
static RgbaImage shrinkWide(const RgbaImage& in){
  if(!in.valid()) return in;
  // Cover-crop 16:9 + 480x270 (previa do fundo 720p).
  int cw=in.w,ch=in.h;
  if(in.w*9>in.h*16) cw=in.h*16/9; else ch=in.w*9/16;
  int ox=(in.w-cw)/2,oy=(in.h-ch)/2;
  RgbaImage out; out.w=480; out.h=270;
  out.px.resize((size_t)out.w*out.h*4);
  for(int y=0;y<out.h;y++) for(int x=0;x<out.w;x++){
    const std::uint8_t* sp=&in.px[
        ((size_t)(oy+y*ch/out.h)*in.w+ox+x*cw/out.w)*4];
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
  coverChoiceGame_=g.name;
  coverChoiceMode_=0;  // abre em capa; Y alterna p/ fundo
  coverChoiceOpen_=true;
  buildCoverChoices();
}
void App::buildCoverChoices(){
  coverJob_.reset(); coverJobIndex_=-1;
  coverBuildStartMs_=platform_.nowMs();
  const Game& g=coverChoiceTarget_;
  int retroSystem=coverChoiceSystem_;
  bool fundo=coverChoiceMode_==1;
  coverChoices_.clear();
  coverChoiceField_=0; coverChoiceStatus_="";
  const RetroSystem* sys=findRetroSystem(g.systemId);
  // 1) CRC e OPCIONAL: so sugere nome canonico se o DAT ja
  // estiver em cache. Nada de baixar DAT nem travar o modal;
  // sem casamento (ou sem DAT), baixa pelo nome do arquivo.
  // CRC e so sugestao: sem DAT em cache, nem le a ROM (ler ate
  // 64 MB do USB so p/ sugerir nome travava o modal). ROM de
  // disco/zip tambem nao e lida inteira.
  RomIdentity id;
  if(sys&&!sys->thumbSystem.empty()){
    std::string datPath=store_.paths().join(
        "cache\\dat\\"+sys->id+"-nointro.dat");
    std::string dat,rom;
    std::string lp=g.path;
    for(char& c:lp) c=(char)std::tolower((unsigned char)c);
    bool disc=lp.size()>4&&(lp.rfind(".iso")==lp.size()-4||
        lp.rfind(".cue")==lp.size()-4||
        lp.rfind(".chd")==lp.size()-4||
        lp.rfind(".zip")==lp.size()-4);
    if(!disc&&files_.exists(datPath)&&
       files_.readText(datPath,dat)&&!dat.empty()&&
       readAlias(files_,g.path,rom)&&rom.size()<=8u<<20){
      id.crc=crc32Rom(rom); id.size=rom.size();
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
    if(!decodeImageAuto(raw,art)) return false;
    RgbaImage prev=fundo?shrinkWide(art)
        :(config_.retroCoverBanner
        ?composeRetroCover(g.systemId,display,g.name,logo,art)
        :art);
    std::string path=store_.paths().join(
        "cache\\escolha\\"+std::string(tid)+"-"+
        std::to_string(coverChoices_.size())+".png");
    if(!files_.writeText(path,encodePng(
            fundo?prev:shrinkPreview(prev))))
      return false;
    pngTextureIds_.erase(path);
    CoverChoice cc; cc.label=label; cc.previewPath=path;
    cc.rawBytes=raw; cc.loaded=true;
    coverChoices_.push_back(cc);
    return true;
  };
  // 2a) Scraper/Salvia primeiro: images.bin extraido
  // (cache\arte), box2d/cart/snap soltos nos assets dele.
  {
    std::string raw;
    if(fundo){
      for(const char* ext:{".png",".jpg"}){
        std::string extracted=store_.paths().join(
            std::string("cache\\fundos-scraper\\")+tid+ext);
        if(readAlias(files_,extracted,raw))
          addCandidate("Scraper/Salvia (background)",raw);
      }
    } else {
      std::string extracted=store_.paths().join(
          std::string("cache\\arte\\")+tid+".png");
      if(readAlias(files_,extracted,raw))
        addCandidate("Scraper/Salvia (images.bin)",raw);
    }
    if(retroSystem>=0&&retroSystem<(int)retroTab_.size()){
      std::string stem=g.path;
      size_t slash=stem.find_last_of("\\/");
      if(slash!=std::string::npos) stem=stem.substr(slash+1);
      size_t dot=stem.rfind('.');
      if(dot!=std::string::npos) stem=stem.substr(0,dot);
      // Todas as pastas candidatas (assets=/title_bkg_assets=/
      // assets/<sistema|mame|fbn>), box2d/cart primeiro.
      // Fundo: background/fanart do scraper primeiro (PNG/JPG),
      // snap/titulo depois. Capa: box2d/cart primeiro.
      std::vector<const char*> kinds=fundo
          ?std::vector<const char*>{"background","fanart",
              "backgrounds","fanarts","wallpaper","snap",
              "snaptit"}
          :std::vector<const char*>{"box2d","cart","snap",
              "snaptit"};
      for(const std::string& assets:
            salviaAssetDirs(config_,retroTab_[retroSystem])){
        for(const char* kind:kinds){
        if(!coverChoices_.empty()) break;
          for(const std::string& n:{stem,g.name,
              stem+" (Brazil)",stem+" (USA)",stem+" (Europe)"})
            for(const char* ext:{".png",".jpg",".jpeg"})
              if(readAlias(files_,
                   assets+"\\"+kind+"\\"+n+ext,raw))
                addCandidate(std::string("Scraper/Salvia (")+
                             kind+")",raw);
        }
        if(!coverChoices_.empty()) break;  // 1 do scraper basta
      }
    }
  }
  // Download PREGUICOSO (2026-12-19: "download da capa lento"):
  // o modal abre na hora so com descritores; baixa apenas a
  // candidata FOCADA (loadCoverChoice no frame/navegacao), com
  // cache de acerto e de falha. Teto de 8 descritores: caixa
  // (4 nomes) + tela/titulo (2 cada), host raw primeiro.
  files_.ensureDir(store_.paths().join("cache\\escolha-raw"));
  int added=0;
  std::vector<const char*> thumbKinds=fundo
      ?std::vector<const char*>{"Named_Snaps","Named_Titles"}
      :std::vector<const char*>{"Named_Boxarts","Named_Snaps",
                                "Named_Titles"};
  for(const char* kind:thumbKinds){
    int perKind=fundo?(std::string(kind)=="Named_Snaps"?5:3)
        :(std::string(kind)=="Named_Boxarts"?4:2);
    int inKind=0;
    for(const std::string& name:names){
      if(added>=8||inKind>=perKind) break;
      std::vector<std::string> urls=libretroThumbUrls(
          sys->thumbSystem,kind,{name});
      if(urls.empty()) continue;
      CoverChoice cc;
      std::string kindLabel=std::string(kind)=="Named_Boxarts"
          ?"caixa":std::string(kind)=="Named_Snaps"?"tela"
          :"titulo";
      cc.label=name==id.canonical&&id.matched
          ?"Libretro (sugestao CRC): "+name+" ("+kindLabel+")"
          :"Baixar pelo nome: "+name+" ("+kindLabel+")";
      cc.url=urls[0];  // raw.githubusercontent primeiro
      cc.cachePath=store_.paths().join(
          "cache\\escolha-raw\\"+std::string(tid)+"-"+
          cacheKey(std::string(kind)+"-"+name)+".png");
      cc.previewPath=store_.paths().join(
          "cache\\escolha\\"+std::string(tid)+"-"+
          std::to_string(coverChoices_.size())+".png");
      coverChoices_.push_back(cc);
      added++; inKind++;
    }
  }
  netStatus_.clear();
  if(coverChoices_.empty())
    coverChoiceStatus_=fundo
        ?"Nenhum fundo achado (scraper nem libretro)"
        :"Nenhuma capa achada (scraper nem libretro)";
  else if(!coverChoices_[0].loaded)
    coverChoiceStatus_="Baixando a previa focada...";
  std::printf("metrone: alterar %s %s: %d candidato(s) em "
              "%llu ms\n",fundo?"fundo":"capa",g.name.c_str(),
              (int)coverChoices_.size(),
              (unsigned long long)(platform_.nowMs()-
                                   coverBuildStartMs_));
}
void App::failCoverChoice(int index){
  CoverChoice& c=coverChoices_[index];
  c.failed=true;
  // Cache de falha 7 dias: candidata inexistente nao segura a
  // interface de novo a cada abertura.
  files_.writeText(c.cachePath+".miss",
      std::to_string((long long)std::time(nullptr)));
  coverChoiceStatus_="Sem esta capa (direita tenta a proxima; "
      "B volta)";
  std::printf("metrone: capa candidata falhou %s em %llu ms\n",
      c.url.c_str(),(unsigned long long)(
      platform_.nowMs()-coverJobStartMs_));
}
void App::finishCoverChoice(int index,const std::string& raw){
  CoverChoice& c=coverChoices_[index];
  const Game& g=coverChoiceTarget_;
  const RetroSystem* sys=findRetroSystem(g.systemId);
  std::string display=coverChoiceSystem_>=0&&
      coverChoiceSystem_<(int)retroTab_.size()
      ?retroTab_[coverChoiceSystem_].display
      :(sys?sys->name:g.systemId);
  auto t0=platform_.nowMs();
  RgbaImage art;
  if(!decodeImageAuto(raw,art)){ failCoverChoice(index); return; }
  RgbaImage logo; std::string logoBytes;
  if(coverChoiceSystem_>=0&&
     coverChoiceSystem_<(int)retroTab_.size()){
    const RetroTabSystem& rs=retroTab_[coverChoiceSystem_];
    if(readAlias(files_,rs.titlePath,logoBytes))
      decodePng(logoBytes,logo);
  }
  bool fundo=coverChoiceMode_==1;
  RgbaImage prev=fundo?shrinkWide(art)
      :(config_.retroCoverBanner
      ?composeRetroCover(g.systemId,display,g.name,logo,art)
      :art);
  if(!files_.writeText(c.previewPath,
                       encodePng(fundo?prev
                                       :shrinkPreview(prev)))){
    failCoverChoice(index); return;
  }
  pngTextureIds_.erase(c.previewPath);
  c.rawBytes=raw; c.loaded=true;
  coverChoiceStatus_="";
  std::printf("metrone: capa previa pronta %s decode+faixa+"
      "escrita %llu ms, total %llu ms\n",g.name.c_str(),
      (unsigned long long)(platform_.nowMs()-t0),
      (unsigned long long)(platform_.nowMs()-
                           coverJobStartMs_));
}
bool App::loadCoverChoice(int index){
  if(index<0||index>=(int)coverChoices_.size()) return false;
  CoverChoice& c=coverChoices_[index];
  if(c.loaded) return true;
  if(c.failed||c.url.empty()) return false;
  if(coverJob_&&coverJobIndex_==index) return false;
  if(coverJob_){ coverJob_->cancel(); coverJob_.reset(); }
  coverJobStartMs_=platform_.nowMs();
  std::string raw;
  if(files_.exists(c.cachePath)&&
     files_.readText(c.cachePath,raw)&&
     isPng(std::vector<std::uint8_t>(raw.begin(),raw.end()))){
    finishCoverChoice(index,raw);
    return c.loaded;
  }
  std::string miss;
  if(files_.exists(c.cachePath+".miss")&&
     files_.readText(c.cachePath+".miss",miss)){
    long long when=std::atoll(miss.c_str());
    if(when>0&&(long long)std::time(nullptr)-when<7*24*3600){
      c.failed=true;
      coverChoiceStatus_="Sem esta capa (direita tenta a "
          "proxima; B volta)";
      return false;
    }
  }
  if(!http_) http_=createHttpsClient();
  // Teto total 6 s, corpo max 3 MB, fatiado por quadro.
  coverJob_=http_->startJob(c.url,3u<<20,6);
  coverJobIndex_=index;
  if(!coverJob_){  // fallback sincrono com cancelamento B
    std::vector<std::uint8_t> body;
    bool ok=http_->get(c.url,body,
        [this](std::size_t got,std::size_t){
          netProgress("Baixando capa: "+
              std::to_string(got>>10)+" KB (B cancela)"); },
        3u<<20,6,[this]{ return platform_.readPad().b; })&&
        isPng(body);
    netStatus_.clear();
    if(!ok){ failCoverChoice(index); return false; }
    raw.assign(body.begin(),body.end());
    files_.writeText(c.cachePath,raw);
    finishCoverChoice(index,raw);
    return c.loaded;
  }
  coverChoiceStatus_="Baixando capa... (B cancela)";
  return false;
}
bool App::coverChoiceFrame(const PadState& e){
  if(!coverChoiceOpen_) return false;
  if(e.y){  // Y: capa <-> fundo 720p, candidatos proprios
    coverChoiceMode_=coverChoiceMode_==1?0:1;
    buildCoverChoices();
    return true;
  }
  int count=(int)coverChoices_.size();
  if(coverJob_){
    if(e.b){  // B cancela o download, modal continua aberto
      coverJob_->cancel(); coverJob_.reset();
      coverChoiceStatus_="Download cancelado (B volta)";
      std::printf("metrone: capa download cancelado em "
          "%llu ms\n",(unsigned long long)(
          platform_.nowMs()-coverJobStartMs_));
      return true;
    }
    auto st=coverJob_->step(8);  // orcamento por quadro
    if(st==IHttpJob::State::Running){
      coverChoiceStatus_="Baixando capa: "+
          std::to_string(coverJob_->received()>>10)+" KB, "+
          std::to_string((platform_.nowMs()-
              coverJobStartMs_)/1000)+"s (B cancela)";
      return true;
    }
    int idx=coverJobIndex_;
    std::string raw(coverJob_->body().begin(),
                    coverJob_->body().end());
    bool ok=st==IHttpJob::State::Done&&
        isPng(coverJob_->body());
    coverJob_.reset(); coverJobIndex_=-1;
    if(idx>=0&&idx<count){
      if(ok){
        files_.writeText(coverChoices_[idx].cachePath,raw);
        finishCoverChoice(idx,raw);
      } else failCoverChoice(idx);
    }
    return true;
  }
  if(e.left&&count)
    coverChoiceField_=(coverChoiceField_+count-1)%count;
  if(e.right&&count)
    coverChoiceField_=(coverChoiceField_+1)%count;
  // So a focada baixa; vizinha so quando navegar ate ela.
  if(count&&!coverChoices_[coverChoiceField_].loaded&&
     !coverChoices_[coverChoiceField_].failed)
    loadCoverChoice(coverChoiceField_);
  if(e.b){  // volta ao modal do jogo, capa atual mantida
    coverChoiceOpen_=false; gameModalOpen_=true;
    return true;
  }
  if(e.a&&count&&coverChoices_[coverChoiceField_].loaded){
    const CoverChoice& c=coverChoices_[coverChoiceField_];
    char tid[16];
    const Game& g=coverChoiceTarget_;
    std::snprintf(tid,sizeof tid,"%08X",
        g.titleId?g.titleId:retroTitleId(g.systemId,g.name));
    bool fundo=coverChoiceMode_==1;
    std::string dest=store_.paths().join(
        std::string(fundo?"fundos\\":"capas\\")+tid+".png");
    files_.ensureDir(fundo?store_.paths().backgroundsDir()
                           :store_.paths().coversDir());
    files_.ensureDir(store_.paths().join(
        fundo?"cache\\fundo-escolhido":"cache\\capa-escolhida"));
    // Fundo JPG do scraper vira PNG 720p no cache fundos\.
    std::string bytes=c.rawBytes;
    if(fundo){
      RgbaImage art;
      if(decodeImageAuto(bytes,art,1280))
        bytes=encodePng(art);
    }
    std::string back;
    bool ok=!bytes.empty()&&files_.writeText(dest,bytes)&&
            files_.readText(dest,back)&&back.size()==bytes.size();
    if(ok){
      // Escolha manual manda sobre o scraper; sidecar limpo
      // forca recompor a faixa com a arte nova.
      files_.writeText(store_.paths().join(std::string(
          fundo?"cache\\fundo-escolhido\\"
               :"cache\\capa-escolhida\\")+tid+".txt"),
          c.label+"\n");
      if(!fundo)
        files_.writeText(store_.paths().join(
            std::string("cache\\capas-faixa\\")+tid+
            ".png.src"),"");
      // So o jogo alvo: resolver a biblioteca inteira aqui
      // varria centenas de caminhos no USB (minutos).
      if(coverChoiceSystem_>=0&&
         coverChoiceSystem_<(int)retroTab_.size()){
        std::vector<RetroTabSystem> one;
        one.push_back(retroTab_[coverChoiceSystem_]);
        one[0].games.clear();
        for(const Game& gg:retroTab_[coverChoiceSystem_].games)
          if(gg.path==g.path) one[0].games.push_back(gg);
        auto t0=platform_.nowMs();
        resolveRetroCoverPaths(files_,config_,store_.paths(),
                               one);
        std::printf("metrone: capa aplicar resolve 1 jogo "
            "%llu ms\n",(unsigned long long)(
            platform_.nowMs()-t0));
        if(!one[0].games.empty())
          for(Game& gg:retroTab_[coverChoiceSystem_].games)
            if(gg.path==g.path){
              gg.coverPath=one[0].games[0].coverPath;
              gg.hasCover=one[0].games[0].hasCover;
              gg.backgroundPath=
                  one[0].games[0].backgroundPath;
              gg.hasBackground=
                  one[0].games[0].hasBackground;
            }
      }
      for(RetroTabSystem& s:retroTab_)
        for(Game& gg:s.games)
          if(gg.path==g.path){
            pngTextureIds_.erase(gg.coverPath);
            pngTextureIds_.erase(gg.backgroundPath);
          }
      bgCurrPath_.clear();  // crossfade p/ o fundo novo
      rebuildLibrary();
      retroStatus_=std::string(fundo?"Fundo alterado: "
          :"Capa alterada (com faixa): ")+c.label;
      std::printf("metrone: %s escolhida %s -> %s\n",
                  fundo?"fundo":"capa",g.name.c_str(),
                  dest.c_str());
      coverChoiceOpen_=false; gameModalOpen_=true;
    } else {
      coverChoiceStatus_=std::string("Nao gravou ")+
          (fundo?"o fundo em ":"a capa em ")+dest;
      std::printf("metrone: %s escolhida FALHOU %s\n",
                  fundo?"fundo":"capa",dest.c_str());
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
  bool fundo=coverChoiceMode_==1;
  drawTextQuads(batch,assets_.font(),28,
      truncateText(assets_.font(),28,
          std::string(fundo?"Alterar fundo - "
                            :"Alterar capa - ")+
          coverChoiceGame_,800),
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
      float cw=fundo?(d==0?560:340):(d==0?300:190);
      float ch=fundo?cw*270.0f/480.0f:cw*600.0f/424.0f;
      float cx=x+w/2-cw/2+d*(fundo?430:330);
      float cy=y+110+(424-ch)/2;
      batch.solid({cx-4,cy-4,cw+8,ch+8},
          d==0?0xFFFFFFFFu:0xFF3A4A5Au,6);
      if(coverChoices_[i].loaded){
        int tw=0,thh=0;
        int tex=pngTexture(coverChoices_[i].previewPath,tw,thh);
        if(tex>=0) batch.image({cx,cy,cw,ch},tex,{0,0,1,1},
                               d==0?1.0f:0.55f);
      } else {
        batch.solid({cx,cy,cw,ch},0xFF22303Eu,4);
        drawTextQuads(batch,assets_.font(),15,
            coverChoices_[i].failed
                ?(fundo?"sem fundo":"sem capa")
            :d==0?"baixando...":"direita p/ baixar",
            cx+16,cy+ch/2,0xFF8FA3B8u,fontTextureId_);
      }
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
  drawTextQuads(batch,assets_.font(),15,
      fundo?"Usar este fundo":"Usar esta capa",
      x+68,y+h-22,0xFFD7E2EEu,fontTextureId_);
  drawIcon(batch,assets_.font(),icon::kBtnB,22,x+280,y+h-16,
           0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,"Voltar",
      x+308,y+h-22,0xFFD7E2EEu,fontTextureId_);
  drawIcon(batch,assets_.font(),icon::kBtnY,22,x+430,y+h-16,
           0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),15,
      fundo?"Y volta p/ capa":"Y altera o fundo 720p",
      x+458,y+h-22,0xFFD7E2EEu,fontTextureId_);
}
} // namespace metrone
