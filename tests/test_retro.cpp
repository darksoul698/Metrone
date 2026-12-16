// Retrogames: titulo, core, scanner fake, comando, config, retorno.
#include <cstdio>
#include <map>
#include <set>
#include "config/config.h"
#include "data/catalog.h"
#include "retro/retro.h"
using namespace metrone;
static int failures=0;
#define CHECK(c) do{ if(!(c)){ std::printf("FALHOU %s:%d %s\n",\
  __FILE__,__LINE__,#c); failures++; } }while(0)
int main(){
  // Limpeza de titulo
  CHECK(cleanRomTitle("Super Mario World (USA) [!].sfc")
        =="Super Mario World");
  CHECK(cleanRomTitle("Sonic_The_Hedgehog_(World)_(Rev_A).md")
        =="Sonic The Hedgehog");
  CHECK(cleanRomTitle("Final Fantasy VII (USA) (Disc 1).cue")
        =="Final Fantasy VII (Disc 1)");
  CHECK(cleanRomTitle("1942 (Japan).nes")=="1942");
  CHECK(retroFallbackInitial("zelda")=='Z');
  // Tabela e extensao
  CHECK(retroSystems().size()==11);
  CHECK(findRetroSystem("snes")!=nullptr);
  CHECK(findRetroSystem("atari")==nullptr);
  CHECK(retroSystemForExtension("sfc")->id=="snes");
  CHECK(retroSystemForExtension("zip")==nullptr);  // ambiguo
  // Core padrao x config
  Config cfg;
  const RetroSystem* snes=findRetroSystem("snes");
  CHECK(resolveCorePath(cfg,*snes)
        =="game:/retro/cores/snes9x_libretro.xex");
  cfg.retroCores["snes"]="snes9x2005_libretro.xex";
  CHECK(resolveCorePath(cfg,*snes)
        =="game:/retro/cores/snes9x2005_libretro.xex");
  cfg.retroCores["snes"]="usb:/cores/meu.xex";
  CHECK(resolveCorePath(cfg,*snes)=="usb:/cores/meu.xex");
  cfg.retroCores.clear();
  // Thumbnail convencao libretro
  CHECK(retroThumbPath(cfg,*snes,"Super Mario World (USA).sfc","Boxarts")
    =="game:/retro/thumbnails/Nintendo - Super Nintendo "
     "Entertainment System/Named_Boxarts/Super Mario World (USA).png");
  // Scanner fake: mistura extensao, lixo, BIOS, cue+bin, subpasta
  std::map<std::string,std::vector<DirEntry>> fs;
  fs["game:/retro/roms/snes"]={
    {"Super Mario World (USA) [!].sfc",false,524288},
    {"Zelda - A Link to the Past (USA).smc",false,1048576},
    {"leiame.txt",false,10},{"capa.png",false,10},
    {"[BIOS] Super Famicom.zip",false,10},
    {"jogo.nes",false,10},              // extensao de outro sistema
    {"RPG",true,0}};
  fs["game:/retro/roms/snes/RPG"]={{"Chrono Trigger (USA).sfc",false,1}};
  fs["game:/retro/roms/ps1"]={
    {"Final Fantasy VII (USA) (Disc 1).cue",false,100},
    {"Final Fantasy VII (USA) (Disc 1).bin",false,700000000},
    {"Metal Gear Solid (USA).chd",false,500000000}};
  fs["game:/retro/roms/nes"]={{"Super Mario Bros. (World).nes",false,40976}};
  auto list=[&](const std::string& d){
    auto it=fs.find(d);
    return it==fs.end()?std::vector<DirEntry>{}:it->second; };
  std::set<std::string> thumbs={
    retroThumbPath(cfg,*snes,"Super Mario World (USA) [!].sfc","Boxarts")};
  auto exists=[&](const std::string& p){ return thumbs.count(p)>0; };
  GameList roms=scanRetroRoms(cfg,list,exists);
  CHECK(roms.size()==6);  // 3 snes + 2 ps1 + 1 nes, sem lixo/dup
  int snesCount=0,ps1Count=0; bool marioCover=false;
  for(const Game& g:roms){
    CHECK(g.platform==Platform::Retro);
    CHECK(!g.corePath.empty());
    if(g.systemId=="snes") snesCount++;
    if(g.systemId=="ps1") ps1Count++;
    if(g.name=="Super Mario World") marioCover=g.hasCover;
  }
  CHECK(snesCount==3); CHECK(ps1Count==2); CHECK(marioCover);
  // Desativado nao varre
  Config off=cfg; off.retroEnabled=false;
  CHECK(scanRetroRoms(off,list,exists).empty());
  // Colecoes automaticas + fileira + busca junto do catalogo 360
  auto rows=retroCollections(roms);
  CHECK(rows.size()==4);  // Retrogames + nes + snes + ps1
  CHECK(rows[0].key=="retro"&&rows[0].title=="Retrogames");
  GameList all=fakeCatalog();
  all.insert(all.end(),roms.begin(),roms.end());
  RowConfig row; row.source=RowSource::Collection; row.key="retro:snes";
  row.sort=SortMode::Name;
  GameList snesRow=selectRow(all,row);
  CHECK(snesRow.size()==3);
  CHECK(snesRow[0].name=="Chrono Trigger");
  CHECK(searchGames(all,"mario").size()==2);  // NES + SNES
  CHECK(searchGames(all,"HALO").size()==1);   // 360 continua na busca
  // Comando com espacos/aspas
  Game g; g.path="game:/retro/roms/snes/Super Mario World (USA).sfc";
  g.corePath=resolveCorePath(cfg,*snes);
  RetroCommand cmd=buildRetroCommand(cfg,g);
  CHECK(cmd.program=="game:/retro/retroarch.xex");
  CHECK(cmd.args.size()==3&&cmd.args[0]=="-L");
  CHECK(cmd.quoted.find("\"game:/retro/roms/snes/Super Mario")
        !=std::string::npos);
  RetroCommand cmd2=buildRetroCommand(cfg,g,"game:/retro/retroarch.cfg");
  CHECK(cmd2.args.size()==5&&cmd2.args[2]=="--config");
  CHECK(quoteArg("a\"b")=="\"a\\\"b\"");
  FakeRetroLauncher fake; CHECK(fake.launch(cmd)&&fake.calls==1);
  StubRetroLauncher stub; CHECK(!stub.launch(cmd));  // falha fechado
  // Marcador de retorno
  ReturnMarker m; m.screen="biblioteca"; m.row=2; m.focus=5;
  m.systemId="snes";
  ReturnMarker back;
  CHECK(parseReturnMarker(serializeReturnMarker(m),back));
  CHECK(back.screen=="biblioteca"&&back.row==2&&back.focus==5
        &&back.systemId=="snes");
  CHECK(!parseReturnMarker("lixo sem igual",back));
  // Config ida-e-volta
  Config c=parseConfig(
    "retro_ativado=1\nretro_pasta_base=usb:/retro\n"
    "retro_retroarch=usb:/retro/ra.xex\nretro_baixar_capas=0\n"
    "retro_core_nes=nestopia_libretro.xex\nretro_core_X!=x\n");
  CHECK(c.retroEnabled&&c.retroBase=="usb:/retro");
  CHECK(c.retroArch=="usb:/retro/ra.xex"&&!c.retroDownloadCovers);
  CHECK(c.retroCores["nes"]=="nestopia_libretro.xex");
  CHECK(c.retroCores.size()==1);
  Config c2=parseConfig(serializeConfig(c));
  CHECK(c2.retroBase==c.retroBase&&c2.retroCores==c.retroCores);
  CHECK(!Config{}.retroDownloadCovers);  // padrao: nao baixar capa
  if(failures){ std::printf("%d falhas\n",failures); return 1; }
  std::printf("testes retro OK\n");
  return 0;
}
