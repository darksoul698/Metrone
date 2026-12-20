#include "retro/retro_tab.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <sstream>
#include "retro/autoboot.h"
#include "retro/cover_gen.h"
#include "retro/cheats.h"
namespace metrone {
static std::string trim2(const std::string& s){
  size_t a=0,b=s.size();
  while(a<b&&std::isspace((unsigned char)s[a])) a++;
  while(b>a&&std::isspace((unsigned char)s[b-1])) b--;
  return s.substr(a,b-a);
}
static std::string lower2(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
std::string retroRomFolder(const std::string& systemId){
  // Pastas reais do dono (foto 2026-12-19): Genesis com G maiusculo.
  const RetroSystem* s=findRetroSystem(systemId);
  return s?s->romFolder:systemId;
}
std::vector<RetroTabSystem> parseRetroLibrary(const std::string& text,
                                              const Config& cfg){
  std::vector<RetroTabSystem> out;
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){
    line=trim2(line); if(line.empty()||line[0]=='#') continue;
    std::vector<std::string> tok; size_t pos=0;
    while(true){ size_t p=line.find('|',pos);
      tok.push_back(trim2(line.substr(pos,p==std::string::npos
                                      ?std::string::npos:p-pos)));
      if(p==std::string::npos) break; pos=p+1; }
    if(tok.size()<4||tok[0].empty()||tok[2].empty()||tok[3].empty())
      continue;
    std::string id=lower2(tok[0]);
    RetroTabSystem* sys=nullptr;
    for(auto& s:out) if(s.id==id){ sys=&s; break; }
    if(!sys){
      // Nome da fileira: formato original do console (tabela),
      // nao o rotulo generico da biblioteca ("Genesis" vira
      // "Megadrive / Genesis"); config do Salvia sobrescreve.
      const RetroSystem* rs=findRetroSystem(id);
      RetroTabSystem ns;
      ns.id=id;
      ns.display=rs?rs->name:(tok[1].empty()?id:tok[1]);
      if(rs){ ns.coreFile=rs->defaultCore;
              ns.formatLine=retroFormatLine(*rs); }
      out.push_back(ns); sys=&out.back(); }
    Game g; g.name=tok[2]; g.platform=Platform::Retro;
    g.systemId=id; g.titleId=retroTitleId(id,tok[2]);
    g.path=cfg.retroCoresDir+"\\roms\\"+retroRomFolder(id)+"\\"+tok[3];
    g.hasCover=tok.size()>5&&tok[5]=="capa";
    sys->games.push_back(g);
  }
  for(auto& s:out)
    std::sort(s.games.begin(),s.games.end(),
              [](const Game& a,const Game& b){return a.name<b.name;});
  return out;
}
// --- Instalacao do Salvia: nomes/assets/dados (somente leitura) ---
static std::map<std::string,std::string> parseKv(
    const std::string& text){
  std::map<std::string,std::string> kv;
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){
    line=trim2(line);
    if(line.empty()||line[0]=='#'||line[0]==';') continue;
    size_t eq=line.find('=');
    if(eq==std::string::npos) continue;
    std::string v=trim2(line.substr(eq+1));
    if(v.size()>=2&&v.front()=='"'&&v.back()=='"')
      v=trim2(v.substr(1,v.size()-2));
    kv[lower2(trim2(line.substr(0,eq)))]=v;
  }
  return kv;
}
std::vector<std::string> parseSalviaEmulatorList(
    const std::string& salviaCfgText){
  std::vector<std::string> out;
  auto kv=parseKv(salviaCfgText);
  auto it=kv.find("emulators");
  if(it==kv.end()) return out;
  std::string list=it->second;
  for(char& c:list) if(c==','||c==';') c=' ';
  std::stringstream ss(list); std::string tok;
  while(ss>>tok) out.push_back(tok);
  return out;
}
SalviaEmuConfig parseSalviaEmuConfig(const std::string& internalName,
                                     const std::string& text){
  auto kv=parseKv(text);
  SalviaEmuConfig e; e.internalName=internalName;
  auto get=[&](const char* k){ auto i=kv.find(k);
    return i==kv.end()?std::string():i->second; };
  e.name=get("name"); e.system=get("system");
  e.description=get("description");
  e.executable=get("executable");  // pode listar varios com ';'
  size_t semi=e.executable.find(';');
  if(semi!=std::string::npos)
    e.executable=trim2(e.executable.substr(0,semi));
  e.romDirectory=get("rom_directory"); e.assets=get("assets");
  e.titleBkgAssets=get("title_bkg_assets");
  e.musicFile=get("music_file");
  return e;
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
// assets= pode ser relativo a pasta do Salvia (assets\snes),
// absoluto, game:\assets\snes (game: = pasta do Salvia, nao a
// nossa), .\assets\snes ou PELADO (assets=mame). Idem
// title_bkg_assets=/music_file=. Barra normal vira invertida.
static std::string resolveSalviaPath(const Config& cfg,
                                     const std::string& raw){
  std::string p=trim2(raw);
  if(p.empty()) return p;
  for(char& c:p) if(c=='/') c='\\';
  std::string low=lower2(p);
  if(low.rfind("game:",0)==0){
    p=p.substr(5);
    size_t a=p.find_first_not_of("\\");
    p=a==std::string::npos?"":p.substr(a);
    return joinWin(cfg.retroCoresDir,p);
  }
  if(p.find(':')!=std::string::npos) return p;  // Hdd:\, Usb0:\
  if(p.rfind(".\\",0)==0) p=p.substr(2);
  if(p.find('\\')==std::string::npos)
    p="assets\\"+p;  // pelado: assets=mame -> assets\mame
  return joinWin(cfg.retroCoresDir,p);
}
std::vector<std::string> salviaAssetDirs(
    const Config& cfg,const RetroTabSystem& sys){
  std::vector<std::string> out;
  auto add=[&](const std::string& d){
    if(!d.empty()&&std::find(out.begin(),out.end(),d)==out.end())
      out.push_back(d); };
  add(sys.assetsDir); add(sys.titleBkgDir);
  std::string base=joinWin(cfg.retroCoresDir,"assets");
  add(joinWin(base,sys.id));
  add(joinWin(base,retroRomFolder(sys.id)));
  static const std::map<std::string,std::vector<std::string>>
      kAliases={{"genesis",{"megadrive","mega-drive"}},
        {"sms",{"mastersystem","master-system"}},
        {"psx",{"playstation","ps1"}},
        {"snes",{"superfamicom","super-nintendo"}},
        {"nes",{"famicom"}},{"gb",{"gameboy","gbc"}},
        {"gba",{"gameboyadvance"}},{"n64",{"nintendo64"}},
        {"megacd",{"segacd","mega-cd"}},
        {"fbneo",{"mame","fbn","arcade"}},
        {"arcade",{"mame","fbn","fbneo"}},
        {"mame2003",{"mame","fbn"}},{"neogeo",{"mame","fbn"}}};
  auto al=kAliases.find(sys.id);
  if(al!=kAliases.end())
    for(const std::string& a:al->second) add(joinWin(base,a));
  return out;
}
std::string salviaBoxArtPath(const std::string& assetsDir,
                             const std::string& romFileName){
  return joinWin(joinWin(assetsDir,"box2d"),
                 fileStem(romFileName)+".png");
}
std::string salviaSnapPath(const std::string& assetsDir,
                           const std::string& romFileName){
  return joinWin(joinWin(assetsDir,"snap"),
                 fileStem(romFileName)+".png");
}
std::vector<std::string> salviaCartArtPaths(
    const std::string& assetsDir,const std::string& romFileName){
  std::vector<std::string> out;
  if(assetsDir.empty()) return out;
  std::string stem=fileStem(romFileName)+".png";
  for(const char* dir:{"cart","cartridge","box3d","support",
                       "media","box2d"})
    out.push_back(joinWin(joinWin(assetsDir,dir),stem));
  return out;
}
void applySalviaConfigs(std::vector<RetroTabSystem>& tab,
                        const Config& cfg,
                        const std::vector<SalviaEmuConfig>& emus,
                        const FileExists& exists){
  auto has=[&](const std::string& p){
    return exists&&!p.empty()&&exists(p); };
  for(auto& sys:tab){
    const RetroSystem* rs=findRetroSystem(sys.id);
    const SalviaEmuConfig* match=nullptr;
    for(const auto& e:emus){
      bool byFolder=!e.romDirectory.empty()&&
        lower2(lastComponent(e.romDirectory))==
          lower2(retroRomFolder(sys.id));
      bool byCore=rs&&!e.executable.empty()&&
        lower2(lastComponent(e.executable))==
          lower2(rs->defaultCore)&&
        (e.romDirectory.empty()||byFolder);
      bool byName=lower2(e.internalName)==lower2(sys.id)||
        lower2(e.system)==lower2(sys.id);
      if(byFolder||byName||byCore){ match=&e; break; }
    }
    if(match){
      if(!match->name.empty()) sys.display=match->name;
      if(!match->executable.empty())
        sys.coreFile=lastComponent(match->executable);
      std::string assets=resolveSalviaPath(cfg,match->assets);
      std::string titleDir=match->titleBkgAssets.empty()?assets
        :resolveSalviaPath(cfg,match->titleBkgAssets);
      sys.titleBkgDir=titleDir;
      // assetsDir = 1a pasta que TEM arte do scraper (images.bin
      // ou title.png); assets= pode apontar p/ pasta vazia e a
      // arte morar no title_bkg_assets= (fbneo/mame/fbn).
      sys.assetsDir=assets;
      {
        RetroTabSystem probe=sys; probe.assetsDir=assets;
        for(const std::string& d:salviaAssetDirs(cfg,probe))
          if(has(joinWin(d,"images.bin"))||
             has(joinWin(d,"title.png"))){
            sys.assetsDir=d; break; }
      }
      sys.titlePath=joinWin(titleDir,"title.png");
      if(!has(sys.titlePath))
        sys.titlePath=joinWin(sys.assetsDir,"title.png");
      sys.backgroundPath=joinWin(titleDir,"background.jpg");
      sys.hasTitle=has(sys.titlePath);
      sys.hasBackground=has(sys.backgroundPath);
      sys.hasPackedArt=false;
      for(const std::string& d:salviaAssetDirs(cfg,sys))
        if(has(joinWin(d,"images.bin"))){
          sys.hasPackedArt=true; break; }
      std::printf("metrone: salvia %s assets=%s title_bkg=%s "
                  "escolhida=%s images.bin=%s\n",sys.id.c_str(),
                  assets.c_str(),titleDir.c_str(),
                  sys.assetsDir.c_str(),
                  sys.hasPackedArt?"sim":"nao");
      sys.musicFile=resolveSalviaPath(cfg,match->musicFile);
    }
    for(auto& g:sys.games){
      std::string romFile=lastComponent(g.path);
      std::string stem=fileStem(romFile);
      if(!sys.assetsDir.empty()){
        std::string box=salviaBoxArtPath(sys.assetsDir,romFile);
        if(has(box)){ g.coverPath=box; g.hasCover=true; }
        std::string snap=salviaSnapPath(sys.assetsDir,romFile);
        if(has(snap)){ g.backgroundPath=snap;
                       g.hasBackground=true; }
        for(const std::string& cart:
              salviaCartArtPaths(sys.assetsDir,romFile))
          if(has(cart)){ g.cartPath=cart; g.hasCart=true; break; }
      }
      // Dados do dono: save/state/cheat/.opt ja existentes.
      std::string data=joinWin(cfg.retroCoresDir,"data");
      g.hasSave=has(joinWin(joinWin(data,"saves"),stem+".srm"));
      g.hasState=has(joinWin(joinWin(data,"states"),
                             stem+".state"));
      g.hasCheat=false;
      for(const std::string& c:
            cheatFileCandidates(cfg,g,sys.coreFile))
        if(has(c)){ g.hasCheat=true; break; }
      std::string romDir=g.path.substr(
          0,g.path.size()-romFile.size());
      g.hasOpt=has(romDir+stem+".opt");
    }
  }
}
std::uint32_t retroTitleId(const std::string& systemId,
                           const std::string& name){
  std::string key=lower2(systemId+"/"+name);
  std::uint32_t h=0x811C9DC5u;
  for(char c:key){ h^=(std::uint8_t)c; h*=0x01000193u; }
  return 0x4D540000u|(h&0xFFFFu);
}
// SHA-1 minimo (implementacao propria, mesma do Salvia Config)
// p/ recalcular o header digest do XEX2 ao remendar o TitleID.
struct Sha1 { std::uint32_t h[5]; std::uint64_t len=0;
              std::uint8_t buf[64]; int n=0;
  Sha1(){ h[0]=0x67452301;h[1]=0xEFCDAB89;h[2]=0x98BADCFE;
          h[3]=0x10325476;h[4]=0xC3D2E1F0; }
  static std::uint32_t rol(std::uint32_t v,int b){
    return (v<<b)|(v>>(32-b)); }
  void block(const std::uint8_t* p){
    std::uint32_t w[80];
    for(int i=0;i<16;i++)
      w[i]=(p[i*4]<<24)|(p[i*4+1]<<16)|(p[i*4+2]<<8)|p[i*4+3];
    for(int i=16;i<80;i++)
      w[i]=rol(w[i-3]^w[i-8]^w[i-14]^w[i-16],1);
    std::uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4];
    for(int i=0;i<80;i++){
      std::uint32_t f,k;
      if(i<20){ f=(b&c)|(~b&d); k=0x5A827999; }
      else if(i<40){ f=b^c^d; k=0x6ED9EBA1; }
      else if(i<60){ f=(b&c)|(b&d)|(c&d); k=0x8F1BBCDC; }
      else { f=b^c^d; k=0xCA62C1D6; }
      std::uint32_t t=rol(a,5)+f+e+k+w[i];
      e=d; d=c; c=rol(b,30); b=a; a=t;
    }
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;
  }
  void update(const std::uint8_t* p,size_t len2){
    len+=len2;
    while(len2){ int take=std::min(64-n,(int)len2);
      std::copy(p,p+take,buf+n); n+=take; p+=take; len2-=take;
      if(n==64){ block(buf); n=0; } }
  }
  void final(std::uint8_t out[20]){
    std::uint64_t bits=len*8; std::uint8_t pad=0x80;
    update(&pad,1); std::uint8_t zero=0;
    while(n!=56) update(&zero,1);
    for(int i=0;i<8;i++) buf[56+i]=(std::uint8_t)(bits>>(56-8*i));
    block(buf);
    for(int i=0;i<5;i++) for(int j=0;j<4;j++)
      out[i*4+j]=(std::uint8_t)(h[i]>>(24-8*j));
  }
};
static std::uint32_t be32(const std::uint8_t* p){
  return (p[0]<<24)|(p[1]<<16)|(p[2]<<8)|p[3]; }
bool patchXexTitleId(std::vector<std::uint8_t>& xex,
                     std::uint32_t titleId){
  size_t size=xex.size();
  if(size<0x200||std::string((char*)xex.data(),4)!="XEX2")
    return false;
  std::uint32_t headerSize=be32(&xex[8]), security=be32(&xex[16]);
  std::uint32_t count=be32(&xex[20]);
  if(headerSize>size||security+0x17C>size) return false;
  bool found=false;
  for(std::uint32_t i=0;i<count;i++){
    std::uint32_t key=be32(&xex[0x18+8*i]);
    std::uint32_t value=be32(&xex[0x1C+8*i]);
    if(key==0x00040006&&value+16<=size){
      xex[value+12]=(std::uint8_t)(titleId>>24);
      xex[value+13]=(std::uint8_t)(titleId>>16);
      xex[value+14]=(std::uint8_t)(titleId>>8);
      xex[value+15]=(std::uint8_t)titleId; found=true;
    }
  }
  if(!found) return false;
  Sha1 s;
  s.update(&xex[security+0x17C],headerSize-(security+0x17C));
  s.update(xex.data(),security+8);
  std::uint8_t digest[20]; s.final(digest);
  std::copy(digest,digest+20,&xex[security+0x164]);
  return true;
}
static bool readArtPng(IStateFiles& files,const std::string& alias,
                       RgbaImage& out){
  if(alias.empty()) return false;
  std::string bytes;
  for(const std::string& cand:devicePathCandidates(alias))
    if(files.readText(cand,bytes)&&decodePng(bytes,out))
      return true;
  return false;
}

// Arte do Salvia: 1) images.bin empacotado (FilePackage v2:
// magic+versao+blob+indice+indexOffset no fim); 2) solta em
// assets/<emu>/box2d|cart|snap|snaptit. Log detalhado no
// metrone.log (foto 2026-12-19: capa seguiu procedural mesmo
// apos a correcao do offset; sem log nao da p/ saber se e
// pacote ausente, entrada com outro nome ou decode falhando).
struct PackedEntry{ std::string name; std::uint64_t off=0,size=0; };
struct PackedArt{ std::string bytes; std::vector<PackedEntry> entries;
                  bool loaded=false; };
static std::string normArtName(std::string s){
  s=lower2(s);
  std::string out;
  for(char c:s) if(std::isalnum((unsigned char)c)) out+=c;
  return out;
}
static PackedArt loadPackedArt(IStateFiles& files,
                               const std::string& assetsDir,
                               const std::string& stem){
  PackedArt pk;
  std::string path=joinWin(assetsDir,"images.bin");
  for(const std::string& cand:devicePathCandidates(path))
    if(files.readText(cand,pk.bytes)){ pk.loaded=true; break; }
  if(!pk.loaded){
    std::printf("metrone: arte pacote ausente %s\n",path.c_str());
    return pk;
  }
  const std::string& b=pk.bytes;
  auto u32=[&](size_t o){ return (std::uint32_t)(std::uint8_t)b[o]|
    ((std::uint32_t)(std::uint8_t)b[o+1]<<8)|
    ((std::uint32_t)(std::uint8_t)b[o+2]<<16)|
    ((std::uint32_t)(std::uint8_t)b[o+3]<<24); };
  if(b.size()<16||u32(0)!=0x46474B50u){
    std::printf("metrone: arte pacote invalido %s bytes=%u "
                "magic=%08X\n",path.c_str(),(unsigned)b.size(),
                b.size()>=4?u32(0):0u);
    pk.loaded=false; return pk;
  }
  size_t idx=u32(b.size()-4);
  if(idx+4>b.size()){
    std::printf("metrone: arte pacote indice fora %s idx=%u "
                "bytes=%u\n",path.c_str(),(unsigned)idx,
                (unsigned)b.size());
    pk.loaded=false; return pk;
  }
  std::uint32_t count=u32(idx); size_t o=idx+4;
  for(std::uint32_t i=0;i<count&&o+4<=b.size();i++){
    std::uint32_t nl=u32(o); o+=4;
    if(o+nl+4>b.size()) break;
    std::string name=b.substr(o,nl); o+=nl;
    std::uint32_t tl=u32(o); o+=4+tl;
    if(o+16>b.size()) break;
    auto u64=[&](size_t q){ std::uint64_t v=0;
      for(int k=7;k>=0;k--) v=(v<<8)|(std::uint8_t)b[q+k];
      return v; };
    PackedEntry e; e.name=name; e.off=u64(o); e.size=u64(o+8);
    o+=16;
    pk.entries.push_back(e);
  }
  std::printf("metrone: arte pacote %s bytes=%u entradas=%u\n",
              path.c_str(),(unsigned)b.size(),
              (unsigned)pk.entries.size());
  std::string stemNorm=normArtName(stem);
  int shown=0;
  for(const PackedEntry& e:pk.entries)
    if(normArtName(e.name).find(stemNorm)!=std::string::npos&&
       shown<12){
      std::printf("metrone: arte entrada '%s' off=%u size=%u\n",
                  e.name.c_str(),(unsigned)e.off,
                  (unsigned)e.size);
      shown++;
    }
  if(!shown)
    std::printf("metrone: arte nenhuma entrada com '%s' no "
                "pacote\n",stem.c_str());
  return pk;
}
static bool decodePackedEntry(const PackedArt& pk,
                              const PackedEntry& e,RgbaImage& out){
  // offset do indice e dentro do blob: arquivo = HEADER(8)+off.
  if(8+e.off+e.size>pk.bytes.size()){
    std::printf("metrone: arte entrada '%s' fora do pacote "
                "off=%u size=%u bytes=%u\n",e.name.c_str(),
                (unsigned)e.off,(unsigned)e.size,
                (unsigned)pk.bytes.size());
    return false;
  }
  std::string data=pk.bytes.substr((size_t)(8+e.off),
                                   (size_t)e.size);
  if(decodePng(data,out)) return true;
  std::printf("metrone: arte decode falhou '%s' size=%u "
              "inicio=%02X %02X %02X %02X\n",e.name.c_str(),
              (unsigned)e.size,
              data.size()>0?(unsigned)(std::uint8_t)data[0]:0u,
              data.size()>1?(unsigned)(std::uint8_t)data[1]:0u,
              data.size()>2?(unsigned)(std::uint8_t)data[2]:0u,
              data.size()>3?(unsigned)(std::uint8_t)data[3]:0u);
  return false;
}
static bool findSalviaArt(IStateFiles& files,const Config& cfg,
                          const Game& game,
                          const RetroTabSystem& sys,
                          RgbaImage& art,const char*& kind){
  std::string romFile=lastComponent(game.path);
  std::string stem=fileStem(romFile);
  std::vector<std::string> names;
  auto add=[&](const std::string& n){
    if(!n.empty()&&std::find(names.begin(),names.end(),n)==names.end())
      names.push_back(n); };
  add(stem); add(game.name);
  for(const char* reg:{" (USA)"," (USA, Europe)"," (Europe)",
                       " (World)"," (Japan)"," (Brazil)"}){
    add(stem+reg); add(game.name+reg); }
  std::vector<std::string> dirs=salviaAssetDirs(cfg,sys);
  std::printf("metrone: arte busca jogo=%s rom=%s sistema=%s "
              "assetsDir=%s\n",game.name.c_str(),romFile.c_str(),
              game.systemId.c_str(),
              sys.assetsDir.empty()?"(vazio)":sys.assetsDir.c_str());
  struct Kind{ const char* dir; const char* label; };
  const Kind kinds[]={{"box2d","box2d"},{"cart","cartucho"},
      {"cartridge","cartucho"},{"box3d","cartucho"},
      {"snap","snap"},{"snaptit","snap"}};
  std::vector<PackedArt> packs;
  for(const std::string& d:dirs)
    packs.push_back(loadPackedArt(files,d,stem));
  int looseTried=0;
  for(const Kind& k:kinds){
    // 1) empacotado: casa por basename normalizado (aceita
    //    'box2d/Vectorman (USA).png', 'Vectorman.png', etc.)
    for(size_t di=0;di<dirs.size();di++){
      const PackedArt& pk=packs[di];
      if(!pk.loaded) continue;
      for(const PackedEntry& e:pk.entries){
        std::string norm=e.name;
        for(char& c:norm) if(c=='/') c='\\';
        std::string low=lower2(norm);
        bool inKind=low.rfind(std::string(k.dir)+"\\",0)==0||
                    low.find("\\"+std::string(k.dir)+"\\")!=
                        std::string::npos||
                    low.find('\\')==std::string::npos;
        if(!inKind) continue;
        std::string base=fileStem(lastComponent(norm));
        bool match=false;
        for(const std::string& n:names)
          if(normArtName(base)==normArtName(n)) match=true;
        if(match&&decodePackedEntry(pk,e,art)){
          kind=k.label;
          std::printf("metrone: arte %s empacotada %s '%s'\n",
                      k.label,dirs[di].c_str(),e.name.c_str());
          return true;
        }
      }
    }
    // 2) solta nos assets
    for(const std::string& d:dirs)
      for(const std::string& n:names){
        std::string rel=std::string(k.dir)+"\\"+n+".png";
        looseTried++;
        if(readArtPng(files,joinWin(d,rel),art)){
          kind=k.label;
          std::printf("metrone: arte %s solta %s\\%s\n",k.label,
                      d.c_str(),rel.c_str());
          return true;
        }
      }
  }
  std::printf("metrone: arte nao achada jogo=%s tentados_soltos=%d "
              "esperado box2d\\%s.png em %s\n",game.name.c_str(),
              looseTried,stem.c_str(),
              dirs.empty()?"?":dirs[0].c_str());
  return false;
}
// Um componente de pasta FATX: invalido vira '-', controle vira
// espaco, espacos colapsam, sem ponto/espaco nas pontas.
static std::string sanitizeFolderComponent(const std::string& s,
                                           const char* fallback){
  std::string out;
  for(unsigned char c:s){
    if(c<0x20||c==0x7F) out+=' ';
    else if(c=='\\'||c=='/'||c==':'||c=='*'||c=='?'||c=='"'||
            c=='<'||c=='>'||c=='|') out+='-';
    else out+=(char)c;
  }
  std::string collapsed;
  for(char c:out){
    if(c==' '&&(collapsed.empty()||collapsed.back()==' ')) continue;
    collapsed+=c;
  }
  size_t a=0,b=collapsed.size();
  while(a<b&&(collapsed[a]==' '||collapsed[a]=='.')) a++;
  while(b>a&&(collapsed[b-1]==' '||collapsed[b-1]=='.')) b--;
  std::string r=collapsed.substr(a,b-a);
  return r.empty()?std::string(fallback):r;
}
std::string retroSystemFolderName(const std::string& display){
  // Primeiro segmento nao vazio antes de '/' ou '\':
  // "Megadrive / Genesis" -> "Megadrive".
  size_t pos=0;
  while(pos<=display.size()){
    size_t p=display.find_first_of("/\\",pos);
    std::string seg=trim2(display.substr(
        pos,p==std::string::npos?std::string::npos:p-pos));
    if(!seg.empty()) return sanitizeFolderComponent(seg,"Retro");
    if(p==std::string::npos) break;
    pos=p+1;
  }
  return "Retro";
}
std::string retroGameFolderName(const std::string& name){
  return sanitizeFolderComponent(name,"Jogo");
}
RetroGenerateResult generateRetroShortcut(
    IStateFiles& files,const Config& cfg,const Game& game,
    const RetroTabSystem& sys,bool withCover){
  const std::string& display=sys.display;
  RetroGenerateResult r;
  r.dir=cfg.retroOutputDir+"\\"+retroSystemFolderName(display)+
        "\\"+retroGameFolderName(game.name);
  std::string devDir=auroraAliasToDevicePath(r.dir);
  std::string xexPath=devDir+"\\default.xex";
  std::string txtPath=devDir+"\\rom.txt";
  bool xexExists=files.exists(xexPath);
  bool txtExists=files.exists(txtPath);
  bool existed=xexExists&&txtExists;
  std::string stub;
  if(!xexExists&&!files.readText(cfg.retroStubTemplate,stub)){
    r.message="sem stub template em "+cfg.retroStubTemplate+
              " (copie rom-stub.xex ao lado da dash)";
    return r;
  }
  if(!files.ensureDir(devDir)){
    r.message="nao criou a pasta "+r.dir; return r;
  }
  if(!xexExists){
    std::vector<std::uint8_t> bytes(stub.begin(),stub.end());
    if(!patchXexTitleId(bytes,retroTitleId(game.systemId,game.name))){
      r.message="stub template invalido (nao e XEX2 remendavel)";
      return r;
    }
    if(!files.writeText(xexPath,
                        std::string(bytes.begin(),bytes.end()))){
      r.message="nao gravou default.xex em "+r.dir; return r;
    }
    r.created=true;
  }
  if(!txtExists){
    char tid[16];
    std::snprintf(tid,sizeof tid,"%08X",
                  retroTitleId(game.systemId,game.name));
    std::ostringstream o;
    o<<"# Gerado na aba Retro do Metrone.\n"
     <<"nome="<<game.name<<"\nsistema="<<game.systemId<<"\n"
     <<"runner="<<(sys.coreFile.empty()
         ?resolveRunnerPath(cfg,game.systemId)
         :joinPath(cfg.retroCoresDir,sys.coreFile))<<"\n"
     <<"rom="<<devicePathToAuroraAlias(game.path)<<"\n"
     <<"titleid="<<tid<<"\nmodo="
     <<(cfg.retroAutoboot?"autoboot":"launchdata")<<"\n"
     <<"retorno="<<cfg.retroReturn<<"\n"
     <<"shader=1\nproporcao=0\ncolunas_wide=0\noverclock=100\n"
     <<"fastboot=0\npatch=\npatch_crc32=\npatch_idioma=pt-BR\n"
     <<"patch_modo=0\ncontrole=0\nmsu1=0\nra=1\n"
     <<"atalho_opcoes="<<cfg.retroShortcutOptions<<"\n"
     <<"atalho_sair="<<cfg.retroShortcutExit<<"\n";
    if(!files.writeText(txtPath,o.str())){
      r.message="nao gravou rom.txt em "+r.dir; return r;
    }
    r.created=true;
  }
  if(!withCover){
    r.ok=true;
    r.message=std::string(existed?"executavel ja existia: "
                                  :"executavel gerado: ")+r.dir+
              " (capa nao alterada; use Alterar capa)";
    std::printf("metrone: %s\n",r.message.c_str());
    return r;
  }
  // Capa completa no app: logo do Salvia dele + arte
  // box2d/cartucho/snap, faixa quadriculada, capa.png + S3DV.
  RgbaImage logo,art;
  bool hasLogo=readArtPng(files,sys.titlePath,logo);
  if(!hasLogo&&!sys.assetsDir.empty())
    hasLogo=readArtPng(files,joinWin(sys.assetsDir,"title.png"),
                       logo);
  if(!hasLogo)
    hasLogo=readArtPng(files,cfg.retroCoresDir+"\\assets\\"+
                       game.systemId+"\\title.png",logo);
  const char* artKind="procedural";
  if(readArtPng(files,game.coverPath,art)) artKind="box2d";
  else if(readArtPng(files,game.cartPath,art)) artKind="cartucho";
  else if(readArtPng(files,game.backgroundPath,art))
    artKind="snap";
  else findSalviaArt(files,cfg,game,sys,art,artKind);
  // Capa ja composta (cache capas-faixa ou capa.png gerada,
  // 424x600) nao ganha faixa de novo.
  bool alreadyFaixa=art.valid()&&art.w==424&&art.h==600&&
    (game.coverPath.find("capas-faixa")!=std::string::npos||
     game.coverPath.find("capa.png")!=std::string::npos);
  if(alreadyFaixa) artKind="faixa-cache";
  RgbaImage cover=alreadyFaixa&&cfg.retroCoverBanner
      ?art:composeRetroCover(game.systemId,display,
                             game.name,logo,art);
  char tidHex[16];
  std::snprintf(tidHex,sizeof tidHex,"%08X",
                retroTitleId(game.systemId,game.name));
  // Grava e CONFERE lendo de volta: faixa que nao gravou tem que
  // dizer onde e por que (bug 2026-12-19 22:25), nao sumir.
  std::string png=encodePng(cover), s3dv=packS3dv(cover);
  std::string capaPath=devDir+"\\capa.png";
  std::string binPath=devDir+"\\"+tidHex+".bin";
  std::string back;
  bool pngOk=cover.valid()&&!png.empty()&&
    files.writeText(capaPath,png)&&
    files.readText(capaPath,back)&&back.size()==png.size();
  bool binOk=!s3dv.empty()&&files.writeText(binPath,s3dv)&&
    files.readText(binPath,back)&&back.size()==s3dv.size();
  bool coverOk=pngOk&&binOk;
  std::printf("metrone: capa faixa %s -> %s\\capa.png %s "
              "(%u bytes), %s.bin %s (%u bytes), logo %s arte %s\n",
              game.name.c_str(),r.dir.c_str(),
              pngOk?"gravada":"FALHOU",(unsigned)png.size(),tidHex,
              binOk?"gravado":"FALHOU",(unsigned)s3dv.size(),
              hasLogo?"Salvia":"texto",artKind);
  r.ok=true;
  r.message=std::string(existed?"ja existia, capa regerada: "
                                :"executavel+capa gerados: ")+
            r.dir+" (logo "+(hasLogo?"do Salvia":"texto")+
            ", arte "+artKind+
            (coverOk?")":", CAPA FALHOU em "+r.dir+"\\capa.png)");
  if(std::string(artKind)=="procedural")
    r.message+="; sem arte (ver metrone.log)";
  if(!coverOk) r.ok=false;
  return r;
}
RetroGenerateResult generateRetroShortcut(
    IStateFiles& files,const Config& cfg,const Game& game,
    const std::string& display){
  RetroTabSystem sys; sys.id=game.systemId; sys.display=display;
  return generateRetroShortcut(files,cfg,game,sys);
}
} // namespace metrone
