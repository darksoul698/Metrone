// Regressoes 2026-12-19 (biblioteca so com Vectorman):
// 1) varredura vazia nao destroi biblioteca/indice bons;
// 2) rom_directory pelado (fbneo) resolve p/ roms\fbneo;
// 3) diagnostico na tela: pasta tentada + motivo + build.
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include "config/config.h"
#include "paths/state.h"
#include "retro/library_scan.h"
#include "retro/png_min.h"
#include "retro/rom_id.h"
#include "net/libretro.h"
using namespace metrone;
static int failures=0;
#define CHECK(c) do{ if(!(c)){ std::printf("FALHOU linha %d: %s\n",\
  __LINE__,#c); failures++; } }while(0)
struct Fake : IStateFiles {
  int listCalls=0;
  std::map<std::string,std::string> f;
  std::map<std::string,std::vector<StateDirEntry>> dirs;
  bool readText(const std::string& p,std::string& o) override {
    auto it=f.find(p); if(it==f.end()) return false;
    o=it->second; return true; }
  bool writeText(const std::string& p,
                 const std::string& v) override {
    f[p]=v; return true; }
  bool exists(const std::string& p) override {
    return f.count(p)>0; }
  bool ensureDir(const std::string&) override { return true; }
  bool listDir(const std::string& p,
               std::vector<StateDirEntry>& o) override {
    listCalls++;
    auto it=dirs.find(p); if(it==dirs.end()) return false;
    o=it->second; return true; }
};
static const std::string kDev="\\Device\\Harddisk0\\Partition1";
static const std::string kBase=kDev+"\\Apps\\Salvia360";
static bool hasGame(const RetroLibraryLoadResult& r,
                    const std::string& name){
  for(const auto& s:r.systems)
    for(const auto& g:s.games) if(g.name==name) return true;
  return false;
}
static std::vector<RetroTabSystem> vectormanComplement(){
  RetroTabSystem s; s.id="genesis"; s.display="Genesis";
  Game g; g.name="Vectorman"; g.systemId="genesis";
  g.path="Hdd1:/Apps/Salvia360\\roms\\Genesis\\Vectorman.SMD";
  s.games={g};
  return {s};
}
int main(){
  Config cfg; Paths paths;
  // --- 0) Abertura sem indice NAO varre (manual somente):
  // zero listDir, biblioteca vazia, aviso orientando o comando.
  // Com indice, abertura le so o indice, tambem sem listar.
  {
    Fake fake;
    fake.f[kBase+"\\salvia.cfg"]="emulators=genesis\n";
    fake.f[kBase+"\\config\\genesis.cfg"]=
        "name=Megadrive\nrom_directory=game:\\roms\\Genesis\n";
    fake.dirs[kBase+"\\roms\\Genesis"]={{"Sonic.md",false,100}};
    auto first=loadRetroLibrary(fake,cfg,paths,
                                vectormanComplement(),{},false);
    CHECK(first.needsManualUpdate&&!first.scanned);
    CHECK(!first.fromCache&&first.gameCount==0);
    CHECK(fake.listCalls==0);
    CHECK(first.message.find("Atualizar biblioteca")!=
          std::string::npos);
    // Comando manual varre e grava o indice.
    auto manual=loadRetroLibrary(fake,cfg,paths,
                                 vectormanComplement(),{},true);
    CHECK(manual.scanned&&manual.gameCount==2);
    int afterManual=fake.listCalls;
    CHECK(afterManual>0);
    // Abertura seguinte: indice, sem tocar nas pastas.
    auto cached=loadRetroLibrary(fake,cfg,paths,
                                 vectormanComplement(),{},false);
    CHECK(cached.fromCache&&cached.gameCount==2);
    CHECK(fake.listCalls==afterManual);
  }
  // --- 1) Varredura boa, depois vazia: mantem anterior+indice
  {
    Fake fake;
    fake.f[kBase+"\\salvia.cfg"]="emulators=genesis snes\n";
    fake.f[kBase+"\\config\\genesis.cfg"]=
        "name=Megadrive\nrom_directory=game:\\roms\\Genesis\n";
    fake.f[kBase+"\\config\\snes.cfg"]=
        "name=Super Nintendo\nrom_directory=game:\\roms\\snes\n";
    fake.dirs[kBase+"\\roms\\Genesis"]={
        {"Vectorman.SMD",false,100},{"Sonic.md",false,100}};
    fake.dirs[kBase+"\\roms\\snes"]={{"Mario.sfc",false,100}};
    auto good=loadRetroLibrary(fake,cfg,paths,
                               vectormanComplement(),{},true);
    CHECK(good.gameCount==3&&!good.scanEmptyKept);
    std::string indexBefore=fake.f[retroLibraryCachePath(paths)];
    CHECK(!indexBefore.empty());
    // Pastas somem (nao listam): so o complemento sobraria.
    fake.dirs.clear();
    auto kept=loadRetroLibrary(fake,cfg,paths,
        vectormanComplement(),good.systems,true);
    CHECK(kept.scanEmptyKept);
    CHECK(kept.gameCount==3&&hasGame(kept,"Sonic"));
    CHECK(fake.f[retroLibraryCachePath(paths)]==indexBefore);
    CHECK(kept.message.find("mantive a biblioteca anterior")!=
          std::string::npos);
    // Diagnostico p/ foto da TV: motivo, pasta e build.
    CHECK(kept.diagnostic.find("nao listou")!=
          std::string::npos);
    CHECK(kept.diagnostic.find("roms\\Genesis")!=
          std::string::npos);
    CHECK(kept.diagnostic.find("build ")!=std::string::npos);
    // Sem previous, mas com indice bom: tambem mantem.
    auto kept2=loadRetroLibrary(fake,cfg,paths,
                                vectormanComplement(),{},true);
    CHECK(kept2.scanEmptyKept&&kept2.gameCount==3);
    CHECK(fake.f[retroLibraryCachePath(paths)]==indexBefore);
  }
  // --- 1b) Nunca houve biblioteca: complemento segue valendo
  {
    Fake fake;
    fake.f[kBase+"\\salvia.cfg"]="emulators=genesis\n";
    fake.f[kBase+"\\config\\genesis.cfg"]=
        "name=Megadrive\nrom_directory=game:\\roms\\Genesis\n";
    auto r=loadRetroLibrary(fake,cfg,paths,
                            vectormanComplement(),{},true);
    CHECK(!r.scanEmptyKept&&r.gameCount==1);
    CHECK(hasGame(r,"Vectorman"));
    CHECK(!fake.f[retroLibraryCachePath(paths)].empty());
  }
  // --- 2) rom_directory pelado: fbneo/Genesis -> roms\<valor>.
  // Isca na pasta errada (<Salvia>\fbneo) nao pode entrar.
  {
    Fake fake;
    fake.f[kBase+"\\salvia.cfg"]="emulators=fbneo genesis\n";
    fake.f[kBase+"\\config\\fbneo.cfg"]=
        "name=Arcade FBNeo\nrom_directory = fbneo\n";
    fake.f[kBase+"\\config\\genesis.cfg"]=
        "name=Megadrive\nrom_directory=Genesis\n";
    fake.dirs[kBase+"\\roms\\fbneo"]={{"1942.zip",false,100}};
    fake.dirs[kBase+"\\fbneo"]={{"Isca.zip",false,100}};
    fake.dirs[kBase+"\\roms\\Genesis"]={{"Sonic.md",false,100}};
    fake.dirs[kBase+"\\Genesis"]={{"Isca2.md",false,100}};
    auto r=loadRetroLibrary(fake,cfg,paths,{},{},true);
    CHECK(hasGame(r,"1942")&&hasGame(r,"Sonic"));
    CHECK(!hasGame(r,"Isca")&&!hasGame(r,"Isca2"));
    CHECK(r.diagnostic.find("entraram:")!=std::string::npos);
    CHECK(r.diagnostic.find("fbneo 1")!=std::string::npos);
  }
  // --- 3) Faixa gravada: arte crua baixada vira capa com faixa
  // em cache\capas-faixa (bug 22:25: tile usava arte sem faixa).
  {
    Fake fake;
    fake.f[kBase+"\\salvia.cfg"]="emulators=genesis\n";
    fake.f[kBase+"\\config\\genesis.cfg"]=
        "name=Megadrive\nrom_directory=game:\\roms\\Genesis\n";
    fake.dirs[kBase+"\\roms\\Genesis"]={{"Sonic.md",false,100}};
    char tid[16];
    std::snprintf(tid,sizeof tid,"%08X",
                  retroTitleId("genesis","Sonic"));
    RgbaImage art; art.w=40; art.h=56;
    art.px.assign((size_t)40*56*4,200);
    fake.f[paths.join(std::string("capas\\")+tid+".png")]=
        encodePng(art);
    auto r=loadRetroLibrary(fake,cfg,paths,{},{},true);
    CHECK(r.gameCount==1);
    std::string composed=paths.join(
        std::string("cache\\capas-faixa\\")+tid+".png");
    CHECK(fake.f.count(composed)>0);
    RgbaImage out;
    CHECK(decodePng(fake.f[composed],out)&&out.w==424&&out.h==600);
    // Faixa preta quadriculada no topo (pixel do canto escuro).
    size_t bp=((size_t)32*424+2)*4;
    CHECK(out.px[bp]<40&&out.px[bp+1]<40&&out.px[bp+2]<40);
    bool tileUses=false;
    for(const auto& sys:r.systems)
      for(const auto& g:sys.games)
        if(g.coverPath==composed) tileUses=true;
    CHECK(tileUses);
    // Segunda carga: sidecar evita regerar, capa continua la.
    std::string before=fake.f[composed];
    auto r2=loadRetroLibrary(fake,cfg,paths,{},r.systems,true);
    CHECK(fake.f[composed]==before&&r2.gameCount==1);
  }
  // --- 3b) Fundo 720p: background/fanart do scraper PRIMEIRO
  // (antes de snap e do cache libretro); escolha manual manda.
  {
    Fake fake;
    fake.f[kBase+"\\salvia.cfg"]="emulators=snes\n";
    fake.f[kBase+"\\config\\snes.cfg"]=
        "name=Super Nintendo\nexecutable=Snes9x2010.xex\n"
        "rom_directory=game:\\roms\\snes\n"
        "assets=assets\\snes\n";
    fake.dirs[kBase+"\\roms\\snes"]={{"Mario.smc",false,100}};
    char tid[16];
    std::snprintf(tid,sizeof tid,"%08X",
                  retroTitleId("snes","Mario"));
    std::string fanart=kBase+"\\assets\\snes\\fanart\\Mario.jpg";
    fake.f[fanart]="jpg-fake";
    fake.f[kBase+"\\assets\\snes\\snap\\Mario.png"]="snap";
    fake.f[paths.join(std::string("fundos\\")+tid+".png")]="lib";
    auto r=loadRetroLibrary(fake,cfg,paths,{},{},true);
    CHECK(r.gameCount==1);
    std::string bg;
    for(const auto& sys:r.systems)
      for(const auto& g:sys.games) bg=g.backgroundPath;
    CHECK(bg.find("fanart")!=std::string::npos);
    // Escolha manual (modal) vence o scraper.
    fake.f[paths.join(std::string("cache\\fundo-escolhido\\")+
                      tid+".txt")]="manual\n";
    auto r2=loadRetroLibrary(fake,cfg,paths,{},r.systems,true);
    for(const auto& sys:r2.systems)
      for(const auto& g:sys.games) bg=g.backgroundPath;
    CHECK(bg.find("fundos")!=std::string::npos);
  }
  // --- 4) CRC/DAT: ROM sintetica identificada, canonico 1o.
  {
    std::string rom="VECTORMAN-ROM-SINTETICA-1234567890";
    std::uint32_t crc=crc32Rom(rom);
    CHECK(crc==crc32Rom(rom)&&crc!=crc32Rom(rom+"x"));
    char dat[512];
    std::snprintf(dat,sizeof dat,
        "game (\n name \"Vectorman (USA, Europe)\"\n"
        " rom ( name \"Vectorman (USA, Europe).md\" size %u "
        "crc %08X md5 00 sha1 00 )\n)\n",
        (unsigned)rom.size(),crc);
    RomIdentity id=identifyRomInDat(dat,crc,rom.size());
    CHECK(id.matched&&id.confidence==100);
    CHECK(id.canonical=="Vectorman (USA, Europe)");
    CHECK(id.label().find("CRC")!=std::string::npos);
    RomIdentity miss=identifyRomInDat(dat,crc^1,rom.size());
    CHECK(!miss.matched&&miss.confidence==0);
    // Baixar pelo nome nao exige CRC: variantes do arquivo vem
    // primeiro, canonico do CRC e so sugestao extra; sem
    // casamento, os candidatos pelo nome continuam completos.
    auto names=libretroNameCandidates("Vectorman",
        "roms/Genesis/Vectorman.SMD",id.canonical);
    CHECK(!names.empty()&&names[0]=="Vectorman");
    bool br=false,canon=false;
    for(const std::string& n:names){
      if(n=="Vectorman (Brazil)") br=true;
      if(n==id.canonical) canon=true;
    }
    CHECK(br&&canon);
    auto semCrc=libretroNameCandidates("Vectorman",
        "roms/Genesis/Vectorman.SMD",miss.canonical);
    CHECK(semCrc.size()>=5&&semCrc[0]=="Vectorman");
    bool usa=false;
    for(const std::string& n:semCrc)
      if(n=="Vectorman (USA, Europe)") usa=true;
    CHECK(usa);
  }
  if(failures){ std::printf("%d falhas\n",failures); return 1; }
  std::printf("library_scan OK\n");
  return 0;
}
