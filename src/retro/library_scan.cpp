#include "retro/library_scan.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>
#include "retro/autoboot.h"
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
static bool extractPackedArt(IStateFiles& files,
                             const RetroTabSystem& sys,
                             const Game& game,
                             const std::string& dest){
  if(sys.assetsDir.empty()) return false;
  std::string bytes;
  if(!readAlias(files,joinWin(sys.assetsDir,"images.bin"),bytes))
    return false;
  auto u32=[&](size_t o){
    return (std::uint32_t)(std::uint8_t)bytes[o]|
      ((std::uint32_t)(std::uint8_t)bytes[o+1]<<8)|
      ((std::uint32_t)(std::uint8_t)bytes[o+2]<<16)|
      ((std::uint32_t)(std::uint8_t)bytes[o+3]<<24); };
  if(bytes.size()<16||u32(0)!=0x46474B50u) return false;
  size_t idx=u32(bytes.size()-4);
  if(idx+4>bytes.size()) return false;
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
  for(const char* kind:{"box2d","cart","cartridge","box3d",
                         "snap","snaptit"}){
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
      if(data.compare(0,8,sig,8)!=0) continue;
      std::printf("metrone: arte %s do images.bin -> %s\n",
                  kind,dest.c_str());
      return files.writeText(dest,data);
    }
  }
  return false;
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
      std::string cover;
      for(const std::string& p:generated)
        if(existsAlias(files,p)){ cover=p; break; }
      // 2) Arte baixada do libretro (cache por TitleID).
      std::string downloaded=paths.join(
          std::string("capas\\")+tid+".png");
      if(cover.empty()&&existsAlias(files,downloaded))
        cover=downloaded;
      // 3) Arte do Salvia solta (box2d/cart/snap, variantes).
      if(cover.empty()&&!sys.assetsDir.empty()){
        std::vector<std::string> names{stem,g.name};
        for(const char* reg:{" (USA)"," (USA, Europe)",
                              " (Europe)"," (World)"," (Japan)",
                              " (Brazil)"}){
          names.push_back(stem+reg);
          names.push_back(g.name+reg);
        }
        for(const char* kind:{"box2d","cart","cartridge",
                               "box3d","snap","snaptit"}){
          for(const std::string& n:names){
            std::string p=joinWin(joinWin(sys.assetsDir,kind),
                                  n+".png");
            if(existsAlias(files,p)){ cover=p; break; }
          }
          if(!cover.empty()) break;
        }
      }
      // 4) Arte empacotada no images.bin: extrai p/ o cache.
      if(cover.empty()&&sys.hasPackedArt){
        std::string dest=paths.join(
            std::string("cache\\arte\\")+tid+".png");
        if(existsAlias(files,dest)) cover=dest;
        else {
          files.ensureDir(paths.cacheDir());
          files.ensureDir(paths.join("cache\\arte"));
          if(extractPackedArt(files,sys,g,dest)) cover=dest;
        }
      }
      // Caminho anterior valido (ex.: gerada com outro display)
      // continua valendo se nada melhor apareceu.
      if(cover.empty()&&existsAlias(files,g.coverPath))
        cover=g.coverPath;
      g.coverPath=cover;
      g.hasCover=!cover.empty();
      std::string bg=paths.join(std::string("fundos\\")+tid+".png");
      if(existsAlias(files,bg)){
        g.backgroundPath=bg; g.hasBackground=true;
      } else if(!existsAlias(files,g.backgroundPath)){
        g.backgroundPath.clear(); g.hasBackground=false;
      }
      if(!existsAlias(files,g.cartPath)){
        g.cartPath.clear(); g.hasCart=false;
      }
    }
  }
}
// --- Indice (cache) ---
static std::string field(std::string s){
  for(char& c:s) if(c=='|'||c=='\n'||c=='\r') c=' ';
  return s;
}
static std::string serializeIndex(
    const std::vector<RetroTabSystem>& systems){
  std::ostringstream o;
  o<<"# metrone biblioteca index v1 (gerado; nao editar)\n";
  for(const RetroTabSystem& s:systems)
    for(const Game& g:s.games){
      int flags=(g.hasSave?1:0)|(g.hasState?2:0)|(g.hasCheat?4:0)|
                (g.hasOpt?8:0)|(g.msu1?16:0)|(s.hasTitle?32:0)|
                (s.hasBackground?64:0)|(s.hasPackedArt?128:0);
      o<<field(s.id)<<"|"<<field(s.display)<<"|"<<field(g.name)
       <<"|"<<field(g.path)<<"|"<<g.sizeBytes
       <<"|"<<field(g.coverPath)<<"|"<<field(g.cartPath)
       <<"|"<<field(g.backgroundPath)<<"|"<<flags
       <<"|"<<field(s.coreFile)<<"|"<<field(s.assetsDir)
       <<"|"<<field(s.titlePath)<<"|"<<field(s.backgroundPath)
       <<"|"<<field(s.musicFile)<<"|"<<field(s.formatLine)<<"\n";
    }
  return o.str();
}
static std::vector<RetroTabSystem> parseIndex(
    const std::string& text){
  std::vector<RetroTabSystem> out;
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){
    line=trim(line);
    if(line.empty()||line[0]=='#') continue;
    std::vector<std::string> tok; size_t pos=0;
    while(true){ size_t p=line.find('|',pos);
      tok.push_back(line.substr(pos,p==std::string::npos
                                ?std::string::npos:p-pos));
      if(p==std::string::npos) break; pos=p+1; }
    if(tok.size()<4||tok[0].empty()||tok[2].empty()||tok[3].empty())
      continue;
    RetroTabSystem* sys=nullptr;
    for(auto& s:out) if(s.id==tok[0]){ sys=&s; break; }
    if(!sys){
      RetroTabSystem ns; ns.id=tok[0]; ns.display=tok[1];
      if(tok.size()>9) ns.coreFile=tok[9];
      if(tok.size()>10) ns.assetsDir=tok[10];
      if(tok.size()>11) ns.titlePath=tok[11];
      if(tok.size()>12) ns.backgroundPath=tok[12];
      if(tok.size()>13) ns.musicFile=tok[13];
      if(tok.size()>14) ns.formatLine=tok[14];
      out.push_back(ns); sys=&out.back();
    }
    Game g; g.name=tok[2]; g.path=tok[3];
    g.platform=Platform::Retro; g.systemId=tok[0];
    g.titleId=retroTitleId(tok[0],tok[2]);
    if(tok.size()>4)
      g.sizeBytes=std::strtoull(tok[4].c_str(),nullptr,10);
    if(tok.size()>5){ g.coverPath=tok[5];
                      g.hasCover=!g.coverPath.empty(); }
    if(tok.size()>6){ g.cartPath=tok[6];
                      g.hasCart=!g.cartPath.empty(); }
    if(tok.size()>7){ g.backgroundPath=tok[7];
                      g.hasBackground=!g.backgroundPath.empty(); }
    int flags=tok.size()>8?std::atoi(tok[8].c_str()):0;
    g.hasSave=flags&1; g.hasState=flags&2; g.hasCheat=flags&4;
    g.hasOpt=flags&8; g.msu1=flags&16;
    sys->hasTitle|=flags&32; sys->hasBackground|=flags&64;
    sys->hasPackedArt|=flags&128;
    sys->games.push_back(g);
  }
  return out;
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
      r.systems=parseIndex(text);
      if(countGames(r.systems)>0){
        r.fromCache=true;
        finishSystems(r.systems);
        r.gameCount=countGames(r.systems);
        r.systemCount=(int)r.systems.size();
        r.message="biblioteca do indice: "+
            std::to_string(r.gameCount)+" jogos";
        return r;
      }
      r.systems.clear();
    }
  }
  r.scanned=true;
  std::vector<SalviaEmuConfig> emus=loadSalviaEmuConfigs(files,cfg);
  std::printf("metrone: biblioteca: %u aba(s) no salvia.cfg\n",
              (unsigned)emus.size());
  // rom_directory real pode vir game:\roms\<sistema> (game: e a
  // pasta do Salvia, nao a nossa), relativo ou entre aspas.
  auto resolveDir=[&](std::string dir)->std::string{
    dir=trim(dir);
    if(dir.size()>=2&&dir.front()=='"'&&dir.back()=='"')
      dir=trim(dir.substr(1,dir.size()-2));
    if(dir.empty()) return dir;
    std::string low=lower(dir);
    if(low.rfind("game:",0)==0){
      std::string rest=dir.substr(5);
      size_t a=rest.find_first_not_of("/\\");
      return joinWin(cfg.retroCoresDir,
                     a==std::string::npos?"":rest.substr(a));
    }
    if(dir.find(':')==std::string::npos)
      return joinWin(cfg.retroCoresDir,dir);
    return dir;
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
  auto scanInto=[&](size_t idx,const RetroSystem* rs,
                    const std::string& id,
                    const std::vector<std::string>& dirs){
    ScanStats st;
    std::set<std::string> done;
    for(const std::string& raw:dirs){
      std::string dir=resolveDir(raw);
      if(dir.empty()) continue;
      std::string key=lower(devicePathToAuroraAlias(dir));
      for(char& c:key) if(c=='/') c='\\';
      if(!done.insert(key).second) continue;
      scanRomDir(files,dir,rs,id,0,r.systems[idx].games,
                 seenById[id],st);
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
    scanInto(idx,rs,id,dirs);
  }
  // Reserva SEMPRE: pasta roms\<sistema> da tabela entra mesmo
  // se a aba existia mas apontava p/ outro lugar (bug 2026-12-19:
  // so arcade apareceu). Dedupe por caminho segura repeticao.
  for(const RetroSystem& rs:retroSystems()){
    size_t idx=systemIndex(rs.id,&rs);
    scanInto(idx,&rs,rs.id,
             {joinWin(joinWin(cfg.retroCoresDir,"roms"),
                      rs.romFolder)});
  }
  mergeComplement(r.systems,complement);
  // Nomes/assets/selos da instalacao do Salvia (somente leitura).
  auto exists=[&](const std::string& alias){
    return existsAlias(files,alias); };
  applySalviaConfigs(r.systems,cfg,emus,exists);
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
                  serializeIndex(r.systems));
  r.message="biblioteca atualizada: "+
      std::to_string(r.gameCount)+" jogos em "+
      std::to_string(r.systemCount)+" sistemas";
  if(r.added>0) r.message+=" (+"+std::to_string(r.added)+" novos)";
  if(r.removed>0)
    r.message+=" (-"+std::to_string(r.removed)+" removidos)";
  std::printf("metrone: %s\n",r.message.c_str());
  return r;
}
} // namespace metrone
