#include "retro/library_scan.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>
#include "retro/autoboot.h"
#include "retro/cover_gen.h"
#include "retro/png_min.h"
#include "retro/retro.h"
namespace metrone {
static std::string trim(const std::string& s){
  size_t a=0,b=s.size();
  while(a<b&&std::isspace((unsigned char)s[a])) a++;
  while(b>a&&std::isspace((unsigned char)s[b-1])) b--;
  return s.substr(a,b-a);
}
static std::string lower(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
static std::string lastComponent(std::string p){
  while(!p.empty()&&(p.back()=='\\'||p.back()=='/')) p.pop_back();
  size_t s=p.find_last_of("\\/");
  return s==std::string::npos?p:p.substr(s+1);
}
static std::string joinWin(const std::string& a,
                           const std::string& b){
  if(a.empty()) return b;
  char last=a.back();
  return (last=='\\'||last=='/')?a+b:a+"\\"+b;
}
static bool readAlias(IStateFiles& files,const std::string& alias,
                      std::string& out){
  for(const std::string& cand:devicePathCandidates(alias))
    if(files.readText(cand,out)) return true;
  return false;
}
static bool existsAlias(IStateFiles& files,
                        const std::string& alias){
  if(alias.empty()) return false;
  for(const std::string& cand:devicePathCandidates(alias))
    if(files.exists(cand)) return true;
  return false;
}
static bool listAlias(IStateFiles& files,const std::string& alias,
                      std::vector<StateDirEntry>& out){
  for(const std::string& cand:devicePathCandidates(alias))
    if(files.listDir(cand,out)) return true;
  return false;
}
// Chave de identidade do jogo: sistema + caminho normalizado
// (Hdd1:/Hdd:/device viram a mesma coisa, caixa ignorada).
static std::string gameKey(const Game& g){
  std::string p=devicePathToAuroraAlias(g.path);
  for(char& c:p) if(c=='/') c='\\';
  return lower(g.systemId)+"|"+lower(p);
}
static int countGames(const std::vector<RetroTabSystem>& systems){
  int n=0;
  for(const auto& s:systems) n+=(int)s.games.size();
  return n;
}
std::vector<SalviaEmuConfig> loadSalviaEmuConfigs(
    IStateFiles& files,const Config& cfg){
  std::vector<SalviaEmuConfig> out;
  std::string salviaCfg;
  if(!readAlias(files,cfg.retroSalviaCfg,salviaCfg)) return out;
  for(const std::string& emu:parseSalviaEmulatorList(salviaCfg)){
    std::string text;
    std::string path=joinWin(joinWin(cfg.retroCoresDir,"config"),
                             emu+".cfg");
    if(readAlias(files,path,text))
      out.push_back(parseSalviaEmuConfig(emu,text));
  }
  return out;
}
std::string retroLibraryCachePath(const Paths& paths){
  return paths.join("cache\\biblioteca-index.txt");
}
std::string generatedRetroCoverPath(const Config& cfg,
                                    const RetroTabSystem& sys,
                                    const Game& game){
  return cfg.retroOutputDir+"\\"+retroSystemFolderName(sys.display)+
         "\\"+retroGameFolderName(game.name)+"\\capa.png";
}
// --- Arte empacotada do Salvia (images.bin, FilePackage v2) ---
// Extrai a arte do jogo p/ cache\arte\<TitleID>.png uma vez; o
// tile desenha PNG solto, nao le o pacote a cada frame.
static std::string normArtName(std::string s){
  s=lower(s);
  std::string out;
  for(char c:s) if(std::isalnum((unsigned char)c)) out+=c;
  return out;
}
// kinds/destBase: capa usa box2d/cart/snap -> dest .png; fundo
// usa background/fanart/snap/snaptit -> destBase + extensao real
// (scraper grava background/fanart em JPG). Retorna o caminho
// gravado ou "".
static std::string extractPackedArtKinds(
    IStateFiles& files,const std::string& assetsDir,
    const Game& game,const std::string& destBase,
    const std::vector<const char*>& kinds){
  if(assetsDir.empty()) return "";
  std::string bytes;
  if(!readAlias(files,joinWin(assetsDir,"images.bin"),bytes))
    return "";
  auto u32=[&](size_t o){
    return (std::uint32_t)(std::uint8_t)bytes[o]|
      ((std::uint32_t)(std::uint8_t)bytes[o+1]<<8)|
      ((std::uint32_t)(std::uint8_t)bytes[o+2]<<16)|
      ((std::uint32_t)(std::uint8_t)bytes[o+3]<<24); };
  if(bytes.size()<16||u32(0)!=0x46474B50u) return "";
  size_t idx=u32(bytes.size()-4);
  if(idx+4>bytes.size()) return "";
  std::string stem=fileStem(lastComponent(game.path));
  std::vector<std::string> names{stem,game.name};
  for(const char* reg:{" (USA)"," (USA, Europe)"," (Europe)",
                        " (World)"," (Japan)"," (Brazil)"}){
    names.push_back(stem+reg);
    names.push_back(game.name+reg);
  }
  struct Entry{ std::string name; std::uint64_t off=0,size=0; };
  std::vector<Entry> entries;
  std::uint32_t count=u32(idx); size_t o=idx+4;
  for(std::uint32_t i=0;i<count&&o+4<=bytes.size();i++){
    std::uint32_t nl=u32(o); o+=4;
    if(o+nl+4>bytes.size()) break;
    Entry e; e.name=bytes.substr(o,nl); o+=nl;
    std::uint32_t tl=u32(o); o+=4+tl;
    if(o+16>bytes.size()) break;
    auto u64=[&](size_t q){ std::uint64_t v=0;
      for(int k=7;k>=0;k--) v=(v<<8)|(std::uint8_t)bytes[q+k];
      return v; };
    e.off=u64(o); e.size=u64(o+8); o+=16;
    entries.push_back(e);
  }
  for(const char* kind:kinds){
    for(const Entry& e:entries){
      std::string norm=e.name;
      for(char& c:norm) if(c=='/') c='\\';
      std::string low=lower(norm);
      bool inKind=low.rfind(std::string(kind)+"\\",0)==0||
          low.find("\\"+std::string(kind)+"\\")!=std::string::npos||
          low.find('\\')==std::string::npos;
      if(!inKind) continue;
      std::string base=fileStem(lastComponent(norm));
      bool match=false;
      for(const std::string& n:names)
        if(normArtName(base)==normArtName(n)) match=true;
      if(!match) continue;
      if(8+e.off+e.size>bytes.size()||e.size<8) continue;
      std::string data=bytes.substr((size_t)(8+e.off),
                                    (size_t)e.size);
      static const char sig[8]={(char)0x89,'P','N','G',13,10,26,10};
      bool png=data.compare(0,8,sig,8)==0;
      bool jpg=(unsigned char)data[0]==0xFF&&
               (unsigned char)data[1]==0xD8;
      if(!png&&!jpg) continue;
      std::string dest=destBase+(png?".png":".jpg");
      std::printf("metrone: arte %s do images.bin -> %s\n",
                  kind,dest.c_str());
      return files.writeText(dest,data)?dest:"";
    }
  }
  return "";
}
static bool extractPackedArt(IStateFiles& files,
                             const std::string& assetsDir,
                             const Game& game,
                             const std::string& dest){
  std::string base=dest;
  if(base.size()>4) base=base.substr(0,base.size()-4);
  return extractPackedArtKinds(files,assetsDir,game,base,
      {"box2d","cart","cartridge","box3d","snap","snaptit"})==
      dest;
}

// Capa COM faixa gravada p/ todo jogo com arte (bug 2026-12-19
// 22:25: baixou todos, "nao ta gravando as faixas" - o tile usava
// a arte crua e a faixa so era composta no X, jogo a jogo).
// Compoe uma vez p/ cache\capas-faixa\<TitleID>.png; sidecar .src
// guarda origem+tamanho p/ regerar so quando a arte muda.
static bool readPngAlias(IStateFiles& files,const std::string& alias,
                         std::string& bytes,RgbaImage& out){
  if(alias.empty()) return false;
  for(const std::string& cand:devicePathCandidates(alias))
    if(files.readText(cand,bytes)&&decodePng(bytes,out)) return true;
  return false;
}
static std::string composeFaixaCover(IStateFiles& files,
    const Config& cfg,const Paths& paths,
    const RetroTabSystem& sys,const Game& g,
    const std::string& rawCover,const std::string& tid){
  std::string dest=paths.join("cache\\capas-faixa\\"+tid+".png");
  std::string sidecar=dest+".src";
  std::string rawBytes; RgbaImage art;
  if(!readPngAlias(files,rawCover,rawBytes,art)){
    std::printf("metrone: faixa %s: arte nao decodifica %s\n",
                g.name.c_str(),rawCover.c_str());
    return "";
  }
  std::string logoPath=sys.titlePath;
  if(logoPath.empty()&&!sys.assetsDir.empty())
    logoPath=joinWin(sys.assetsDir,"title.png");
  std::string key=rawCover+"|"+std::to_string(rawBytes.size())+
                  "|"+logoPath+"|"+sys.display;
  std::string have;
  if(files.exists(dest)&&files.readText(sidecar,have)&&have==key)
    return dest;  // ja gravada com faixa, arte nao mudou
  RgbaImage logo; std::string logoBytes;
  bool hasLogo=readPngAlias(files,logoPath,logoBytes,logo);
  if(!hasLogo){
    logoPath=cfg.retroCoresDir+"\\assets\\"+g.systemId+"\\title.png";
    hasLogo=readPngAlias(files,logoPath,logoBytes,logo);
  }
  RgbaImage cover=composeRetroCover(g.systemId,sys.display,g.name,
                                    logo,art);
  if(!cover.valid()){
    std::printf("metrone: faixa %s: compositor falhou\n",
                g.name.c_str());
    return "";
  }
  std::string png=encodePng(cover);
  files.ensureDir(paths.cacheDir());
  files.ensureDir(paths.join("cache\\capas-faixa"));
  std::string back;
  bool ok=!png.empty()&&files.writeText(dest,png)&&
          files.readText(dest,back)&&back.size()==png.size();
  if(!ok){
    std::printf("metrone: faixa %s: NAO gravou %s (%u bytes)\n",
                g.name.c_str(),dest.c_str(),(unsigned)png.size());
    return "";
  }
  files.writeText(sidecar,key);
  std::printf("metrone: faixa gravada %s -> %s (%u bytes, logo %s)\n",
              g.name.c_str(),dest.c_str(),(unsigned)png.size(),
              hasLogo?"Salvia":"texto");
  return dest;
}
void resolveRetroCoverPaths(IStateFiles& files,const Config& cfg,
                            const Paths& paths,
                            std::vector<RetroTabSystem>& systems){
  for(RetroTabSystem& sys:systems){
    const RetroSystem* rs=findRetroSystem(sys.id);
    for(Game& g:sys.games){
      if(!g.titleId) g.titleId=retroTitleId(g.systemId,g.name);
      char tid[16];
      std::snprintf(tid,sizeof tid,"%08X",g.titleId);
      std::string stem=fileStem(lastComponent(g.path));
      // 1) Capa gerada pelo X (faixa+logo), pasta limpa e
      //    variantes de nome do sistema (display/tabela/id).
      std::vector<std::string> generated;
      auto addGen=[&](const std::string& display){
        std::string p=cfg.retroOutputDir+"\\"+
            retroSystemFolderName(display)+"\\"+
            retroGameFolderName(g.name)+"\\capa.png";
        if(std::find(generated.begin(),generated.end(),p)==
           generated.end()) generated.push_back(p); };
      addGen(sys.display);
      if(rs) addGen(rs->name);
      addGen(sys.id);
      std::string cover; bool coverGenerated=false;
      for(const std::string& p:generated)
        if(existsAlias(files,p)){ cover=p; coverGenerated=true; break; }
      // Ordem do dono: scraper/Salvia primeiro, libretro so se
      // nao houver. Excecao: capa escolhida a mao no modal
      // "Alterar capa" (marcador) manda sobre o scraper.
      std::string downloaded=paths.join(
          std::string("capas\\")+tid+".png");
      bool chosen=existsAlias(files,paths.join(
          std::string("cache\\capa-escolhida\\")+tid+".txt"));
      if(cover.empty()&&chosen&&existsAlias(files,downloaded))
        cover=downloaded;
      // 2) Arte do Salvia solta (box2d/cart/snap, variantes) em
      //    QUALQUER pasta candidata (assets=/title_bkg_assets=/
      //    assets/<sistema|apelido|mame|fbn>), nao so assetsDir.
      std::vector<std::string> assetDirs=salviaAssetDirs(cfg,sys);
      if(cover.empty()){
        std::vector<std::string> names{stem,g.name};
        for(const char* reg:{" (USA)"," (USA, Europe)",
                              " (Europe)"," (World)"," (Japan)",
                              " (Brazil)"}){
          names.push_back(stem+reg);
          names.push_back(g.name+reg);
        }
        for(const char* kind:{"box2d","cart","cartridge",
                               "box3d","snap","snaptit"}){
          for(const std::string& d:assetDirs){
            for(const std::string& n:names){
              std::string p=joinWin(joinWin(d,kind),n+".png");
              if(existsAlias(files,p)){ cover=p; break; }
            }
            if(!cover.empty()) break;
          }
          if(!cover.empty()) break;
        }
      }
      // 3) Arte empacotada no images.bin de qualquer candidata:
      //    extrai p/ o cache. Nao depende da flag hasPackedArt
      //    do indice (scraper pode ter rodado depois da varredura).
      if(cover.empty()){
        std::string dest=paths.join(
            std::string("cache\\arte\\")+tid+".png");
        if(existsAlias(files,dest)) cover=dest;
        else for(const std::string& d:assetDirs){
          if(!existsAlias(files,joinWin(d,"images.bin")))
            continue;
          files.ensureDir(paths.cacheDir());
          files.ensureDir(paths.join("cache\\arte"));
          if(extractPackedArt(files,d,g,dest)){
            cover=dest; sys.hasPackedArt=true; break; }
        }
      }
      // 4) Arte baixada do libretro (cache por TitleID).
      if(cover.empty()&&existsAlias(files,downloaded))
        cover=downloaded;
      // Caminho anterior valido (ex.: gerada com outro display)
      // continua valendo se nada melhor apareceu.
      if(cover.empty()&&existsAlias(files,g.coverPath))
        cover=g.coverPath;
      // Arte crua (baixada/Salvia) vira capa COM faixa gravada;
      // capa do X ja tem faixa. Falha mantem a arte crua no tile.
      if(!cover.empty()&&!coverGenerated&&cfg.retroCoverBanner){
        std::string composed=composeFaixaCover(
            files,cfg,paths,sys,g,cover,tid);
        if(!composed.empty()) cover=composed;
      }
      g.coverPath=cover;
      g.hasCover=!cover.empty();
      // Fundo 720p (dono 2026-12-19: "o scraper tem
      // background"): background/fanart do scraper PRIMEIRO
      // (solto ou images.bin, PNG/JPG), snap/titulo depois,
      // libretro so se o scraper nao tiver (cache fundos\).
      // Escolha manual no modal manda sobre tudo.
      {
        std::string bgCache=paths.join(
            std::string("fundos\\")+tid+".png");
        bool bgChosen=existsAlias(files,paths.join(
            std::string("cache\\fundo-escolhido\\")+tid+".txt"));
        std::string bg;
        if(bgChosen&&existsAlias(files,bgCache)) bg=bgCache;
        std::vector<std::string> names{stem,g.name};
        for(const char* reg:{" (Brazil)"," (USA)",
                              " (USA, Europe)"," (Europe)",
                              " (World)"," (Japan)"}){
          names.push_back(stem+reg);
          names.push_back(g.name+reg);
        }
        if(bg.empty())
          for(const char* kind:{"background","fanart",
                                 "backgrounds","fanarts",
                                 "wallpaper","snap","snaptit"}){
            for(const std::string& d:assetDirs){
              for(const std::string& n:names)
                for(const char* ext:{".png",".jpg",".jpeg"}){
                  std::string p=joinWin(joinWin(d,kind),n+ext);
                  if(existsAlias(files,p)){ bg=p; break; }
                }
              if(!bg.empty()) break;
            }
            if(!bg.empty()) break;
          }
        if(bg.empty()){
          std::string destBase=paths.join(
              std::string("cache\\fundos-scraper\\")+tid);
          for(const char* ext:{".png",".jpg"})
            if(existsAlias(files,destBase+ext)){
              bg=destBase+ext; break; }
          if(bg.empty())
            for(const std::string& d:assetDirs){
              if(!existsAlias(files,joinWin(d,"images.bin")))
                continue;
              files.ensureDir(paths.cacheDir());
              files.ensureDir(paths.join("cache\\fundos-scraper"));
              bg=extractPackedArtKinds(files,d,g,destBase,
                  {"background","fanart","backgrounds",
                   "fanarts","wallpaper","snap","snaptit"});
              if(!bg.empty()){ sys.hasPackedArt=true; break; }
            }
        }
        if(bg.empty()&&existsAlias(files,bgCache)) bg=bgCache;
        if(bg.empty()&&existsAlias(files,g.backgroundPath))
          bg=g.backgroundPath;
        // Ultimo recurso: background.jpg do sistema (assets).
        bool bgFallback=false;
        if(bg.empty()&&existsAlias(files,sys.backgroundPath)){
          bg=sys.backgroundPath; bgFallback=true; }
        if(bg!=g.backgroundPath&&!bg.empty())
          std::printf("metrone: fundo %s -> %s\n",
                      g.name.c_str(),bg.c_str());
        g.backgroundPath=bg;
        g.hasBackground=!bg.empty();
        g.backgroundFallback=bgFallback;
      }
      if(!existsAlias(files,g.cartPath)){
        g.cartPath.clear(); g.hasCart=false;
      }
    }
  }
}
// --- Varredura das pastas de ROM ---
static bool isJunkRom(const std::string& name){
  std::string n=lower(name);
  if(n.empty()||n[0]=='.') return true;
  if(n.find("[bios]")!=std::string::npos) return true;
  if(isRetroAuxFile(name)) return true;
  static const char* junk[]={"txt","png","jpg","jpeg","cfg","ini",
    "log","nfo","dat","xml","mem","mcr","mp3","wav","ogg","mp4",
    "avi","pdf","html","htm","json","db","tmp"};
  std::string e=fileExtension(name);
  for(const char* j:junk) if(e==j) return true;
  return false;
}
// Extensao NAO filtra: arquivo na pasta do sistema que nao e
// BIOS/lixo/auxiliar conhecido e jogo (.SMD maiusculo, .smc,
// .nes, formato fora da tabela...). Bug 2026-12-19: so a pasta
// arcade (ZIP) apareceu na biblioteca do dono.
static bool acceptsRom(const RetroSystem*,const std::string&){
  return true;
}
struct ScanStats{
  int seen=0,accepted=0,junk=0,dup=0,listFail=0;
};
static void scanRomDir(IStateFiles& files,const std::string& dir,
                       const RetroSystem* rs,
                       const std::string& systemId,int depth,
                       GameList& out,std::set<std::string>& seen,
                       ScanStats& st){
  std::vector<StateDirEntry> entries;
  if(!listAlias(files,dir,entries)){
    st.listFail++;
    std::printf("metrone: biblioteca %s: nao listou %s\n",
                systemId.c_str(),dir.c_str());
    return;
  }
  std::set<std::string> cueStems;
  for(const auto& e:entries)
    if(!e.isDir&&fileExtension(e.name)=="cue")
      cueStems.insert(lower(fileStem(e.name)));
  std::sort(entries.begin(),entries.end(),
      [](const StateDirEntry& a,const StateDirEntry& b){
        return lower(a.name)<lower(b.name); });
  for(const auto& e:entries){
    if(e.name.empty()||e.name[0]=='.') continue;
    std::string path=joinWin(dir,e.name);
    if(e.isDir){
      if(depth<1) scanRomDir(files,path,rs,systemId,depth+1,out,
                             seen,st);
      continue;
    }
    st.seen++;
    if(isJunkRom(e.name)||!acceptsRom(rs,e.name)){
      st.junk++;
      std::printf("metrone: biblioteca %s: rejeitado %s "
                  "(lixo/bios/auxiliar)\n",
                  systemId.c_str(),e.name.c_str());
      continue;
    }
    if(fileExtension(e.name)=="bin"&&
       cueStems.count(lower(fileStem(e.name)))){
      st.dup++; continue;
    }
    Game g;
    g.name=cleanRomTitle(e.name);
    g.path=path;
    g.platform=Platform::Retro;
    g.systemId=systemId;
    g.titleId=retroTitleId(systemId,g.name);
    g.sizeBytes=e.sizeBytes;
    if(!seen.insert(gameKey(g)).second){ st.dup++; continue; }
    st.accepted++;
    out.push_back(g);
  }
}
static RetroTabSystem makeSystem(const std::string& id,
                                 const RetroSystem* rs){
  RetroTabSystem s;
  s.id=id;
  s.display=rs?rs->name:id;
  if(rs){ s.coreFile=rs->defaultCore;
          s.formatLine=retroFormatLine(*rs); }
  return s;
}
static void mergeComplement(std::vector<RetroTabSystem>& systems,
                            const std::vector<RetroTabSystem>& extra){
  for(const RetroTabSystem& es:extra){
    RetroTabSystem* sys=nullptr;
    for(auto& s:systems) if(s.id==es.id){ sys=&s; break; }
    if(!sys){ systems.push_back(es); continue; }
    for(const Game& eg:es.games){
      Game* found=nullptr;
      for(Game& g:sys->games)
        if(gameKey(g)==gameKey(eg)){ found=&g; break; }
      if(found){
        // Complemento melhora o nome; caminho/arte da varredura
        // mandam. TitleID acompanha o nome exibido.
        if(!eg.name.empty()&&eg.name!=found->name){
          found->name=eg.name;
          found->titleId=retroTitleId(found->systemId,eg.name);
        }
      } else sys->games.push_back(eg);
    }
  }
}
static void finishSystems(std::vector<RetroTabSystem>& systems){
  std::vector<RetroTabSystem> out;
  for(RetroTabSystem& s:systems){
    if(s.games.empty()) continue;
    std::sort(s.games.begin(),s.games.end(),
        [](const Game& a,const Game& b){
          return lower(a.name)<lower(b.name); });
    out.push_back(s);
  }
  systems=out;
}
RetroLibraryLoadResult loadRetroLibrary(
    IStateFiles& files,const Config& cfg,const Paths& paths,
    const std::vector<RetroTabSystem>& complement,
    const std::vector<RetroTabSystem>& previous,
    bool forceScan){
  RetroLibraryLoadResult r;
  std::set<std::string> previousKeys;
  std::map<std::string,Game> previousGames;
  for(const auto& s:previous)
    for(const Game& g:s.games){
      previousKeys.insert(gameKey(g));
      previousGames[gameKey(g)]=g;
    }
  if(!forceScan){
    std::string text;
    if(files.readText(retroLibraryCachePath(paths),text)){
      r.systems=parseRetroLibraryIndex(text);
      if(countGames(r.systems)>0){
        r.fromCache=true;
        finishSystems(r.systems);
        r.gameCount=countGames(r.systems);
        r.systemCount=(int)r.systems.size();
        r.message="biblioteca do indice: "+
            std::to_string(r.gameCount)+" jogos";
        r.diagnostic=r.message+"\nbuild "+metroneBuildStamp()+
            " - Atualizar biblioteca revarre e mostra o "
            "diagnostico das pastas";
        return r;
      }
      r.systems.clear();
    }
    // Primeira abertura sem indice: NAO varrer (a varredura
    // sincrona travava a interface). Aviso curto e biblioteca
    // vazia ate o dono atualizar manualmente.
    r.needsManualUpdate=true;
    r.message="biblioteca ainda nao atualizada: "
        "Configuracoes > Atualizar biblioteca";
    r.diagnostic=r.message+"\nbuild "+metroneBuildStamp()+
        " - a abertura nao varre pastas; a varredura e manual";
    std::printf("metrone: %s\n",r.message.c_str());
    return r;
  }
  r.scanned=true;
  std::vector<SalviaEmuConfig> emus=loadSalviaEmuConfigs(files,cfg);
  std::printf("metrone: biblioteca: %u aba(s) no salvia.cfg\n",
              (unsigned)emus.size());
  // rom_directory real pode vir game:\roms\<sistema> (game: e a
  // pasta do Salvia, nao a nossa), relativo, entre aspas ou
  // PELADO (cfg real 2026-12-19: rom_directory = fbneo). Valor
  // relativo fora de roms\ resolve p/ <Salvia>\roms\<valor>.
  auto resolveDir=[&](std::string dir)->std::string{
    dir=trim(dir);
    if(dir.size()>=2&&dir.front()=='"'&&dir.back()=='"')
      dir=trim(dir.substr(1,dir.size()-2));
    if(dir.empty()) return dir;
    std::string low=lower(dir),rel;
    if(low.rfind("game:",0)==0) rel=dir.substr(5);
    else if(dir.find(':')==std::string::npos) rel=dir;
    else return dir;  // absoluto com alias (Hdd:\...)
    size_t a=rel.find_first_not_of("/\\");
    rel=a==std::string::npos?"":rel.substr(a);
    if(rel.rfind(".\\",0)==0||rel.rfind("./",0)==0)
      rel=rel.substr(2);
    std::string rl=lower(rel);
    for(char& c:rl) if(c=='/') c='\\';
    if(!rel.empty()&&rl!="roms"&&rl.rfind("roms\\",0)!=0&&
       rl.rfind("..\\",0)!=0)
      rel="roms\\"+rel;
    return joinWin(cfg.retroCoresDir,rel);
  };
  std::map<std::string,size_t> byId;
  std::map<std::string,std::set<std::string>> seenById;
  auto systemIndex=[&](const std::string& id,
                       const RetroSystem* rs)->size_t{
    auto it=byId.find(id);
    if(it!=byId.end()) return it->second;
    r.systems.push_back(makeSystem(id,rs));
    byId[id]=r.systems.size()-1;
    return r.systems.size()-1;
  };
  std::vector<RetroScanDiag> diags;
  auto scanInto=[&](size_t idx,const RetroSystem* rs,
                    const std::string& id,
                    const std::vector<std::string>& dirs,
                    bool fromConfig){
    RetroScanDiag* dg=nullptr;
    for(RetroScanDiag& d:diags) if(d.id==id) dg=&d;
    if(!dg){ diags.push_back(RetroScanDiag{}); dg=&diags.back();
             dg->id=id; }
    if(fromConfig) dg->fromConfig=true;
    ScanStats st;
    std::set<std::string> done;
    for(const std::string& raw:dirs){
      std::string dir=resolveDir(raw);
      if(dir.empty()) continue;
      std::string key=lower(devicePathToAuroraAlias(dir));
      for(char& c:key) if(c=='/') c='\\';
      if(!done.insert(key).second) continue;
      if(dg->mainDir.empty()) dg->mainDir=dir;
      ScanStats before=st;
      scanRomDir(files,dir,rs,id,0,r.systems[idx].games,
                 seenById[id],st);
      dg->seen+=st.seen-before.seen;
      dg->accepted+=st.accepted-before.accepted;
      dg->listFail+=st.listFail-before.listFail;
      std::printf("metrone: biblioteca %s: pasta %s vistos=%d "
                  "aceitos=%d rejeitados=%d (lixo=%d dup=%d "
                  "sem-listar=%d) total=%u\n",
                  id.c_str(),dir.c_str(),st.seen,st.accepted,
                  st.junk+st.dup,st.junk,st.dup,st.listFail,
                  (unsigned)r.systems[idx].games.size());
    }
  };
  for(const SalviaEmuConfig& emu:emus){
    const RetroSystem* rs=findRetroSystem(emu.internalName);
    if(!rs) rs=findRetroSystem(emu.system);
    if(!rs&&!emu.romDirectory.empty())
      rs=findRetroSystem(lastComponent(emu.romDirectory));
    std::string id=rs?rs->id:lower(emu.internalName);
    if(id.empty()) continue;
    std::printf("metrone: biblioteca aba %s sistema=%s "
                "rom_directory=%s\n",emu.internalName.c_str(),
                id.c_str(),emu.romDirectory.c_str());
    size_t idx=systemIndex(id,rs);
    std::vector<std::string> dirs{emu.romDirectory};
    if(rs) dirs.push_back(joinWin(joinWin(cfg.retroCoresDir,
                                          "roms"),rs->romFolder));
    dirs.push_back(joinWin(joinWin(cfg.retroCoresDir,"roms"),
                           emu.internalName));
    if(!emu.romDirectory.empty())
      dirs.push_back(joinWin(joinWin(cfg.retroCoresDir,"roms"),
                             lastComponent(emu.romDirectory)));
    scanInto(idx,rs,id,dirs,true);
  }
  // Reserva SEMPRE: pasta roms\<sistema> da tabela entra mesmo
  // se a aba existia mas apontava p/ outro lugar (bug 2026-12-19:
  // so arcade apareceu). Dedupe por caminho segura repeticao.
  for(const RetroSystem& rs:retroSystems()){
    size_t idx=systemIndex(rs.id,&rs);
    scanInto(idx,&rs,rs.id,
             {joinWin(joinWin(cfg.retroCoresDir,"roms"),
                      rs.romFolder)},false);
  }
  // Varredura vazia NAO destroi biblioteca boa (2026-12-19: so
  // sobrou o Vectorman do complemento e o indice foi
  // sobrescrito). Complemento sozinho nao e varredura boa: se
  // as pastas deram 0 e havia anterior/indice com jogos,
  // mantem a anterior e nao toca no indice.
  int scannedGames=countGames(r.systems),scannedSystems=0;
  for(const auto& s:r.systems)
    if(!s.games.empty()) scannedSystems++;
  if(scannedGames==0){
    std::vector<RetroTabSystem> keep=previous;
    if(countGames(keep)==0){
      std::string text;
      if(files.readText(retroLibraryCachePath(paths),text))
        keep=parseRetroLibraryIndex(text);
    }
    if(countGames(keep)>0){
      r.systems=keep; finishSystems(r.systems);
      r.gameCount=countGames(r.systems);
      r.systemCount=(int)r.systems.size();
      r.scanEmptyKept=true;
      r.message="varredura nao achou jogos nas pastas do "
          "Salvia; mantive a biblioteca anterior ("+
          std::to_string(r.gameCount)+" jogos)";
      r.diagnostic=buildRetroScanDiagnostic(
          r.message,0,0,diags,(int)emus.size());
      std::printf("metrone: %s\n",r.message.c_str());
      return r;
    }
  }
  mergeComplement(r.systems,complement);
  // Nomes/assets/selos da instalacao do Salvia (somente leitura).
  auto exists=[&](const std::string& alias){
    return existsAlias(files,alias); };
  applySalviaConfigs(r.systems,cfg,emus,exists);
  for(RetroScanDiag& d:diags)
    for(const RetroTabSystem& sys:r.systems)
      if(sys.id==d.id){
        d.assetsDir=sys.assetsDir;
        d.packedArt=sys.hasPackedArt;
        d.cheatGames=0;
        for(const Game& g:sys.games)
          if(g.hasCheat) d.cheatGames++;
      }
  // Capa conhecida de carga anterior nao se perde na revarredura.
  for(RetroTabSystem& s:r.systems)
    for(Game& g:s.games){
      auto it=previousGames.find(gameKey(g));
      if(it!=previousGames.end()&&g.coverPath.empty()&&
         !it->second.coverPath.empty())
        g.coverPath=it->second.coverPath;
    }
  resolveRetroCoverPaths(files,cfg,paths,r.systems);
  finishSystems(r.systems);
  r.gameCount=countGames(r.systems);
  r.systemCount=(int)r.systems.size();
  std::set<std::string> nowKeys;
  for(const auto& s:r.systems)
    for(const Game& g:s.games) nowKeys.insert(gameKey(g));
  if(!previous.empty()){
    for(const std::string& k:nowKeys)
      if(!previousKeys.count(k)) r.added++;
    for(const std::string& k:previousKeys)
      if(!nowKeys.count(k)) r.removed++;
  }
  files.ensureDir(paths.cacheDir());
  files.writeText(retroLibraryCachePath(paths),
                  serializeRetroLibraryIndex(r.systems));
  r.message="biblioteca atualizada: "+
      std::to_string(r.gameCount)+" jogos em "+
      std::to_string(r.systemCount)+" sistemas";
  if(r.added>0) r.message+=" (+"+std::to_string(r.added)+" novos)";
  if(r.removed>0)
    r.message+=" (-"+std::to_string(r.removed)+" removidos)";
  r.diagnostic=buildRetroScanDiagnostic(
      r.message,scannedGames,scannedSystems,diags,
      (int)emus.size());
  std::printf("metrone: %s\n",r.message.c_str());
  return r;
}
} // namespace metrone
