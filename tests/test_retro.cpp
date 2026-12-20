// Retrogames: titulo, core, scanner fake, comando, config, retorno.
#include <cstdio>
#include <map>
#include <set>
#include "config/config.h"
#include "data/catalog.h"
#include "retro/retro.h"
#include "retro/autoboot.h"
#include "retro/jpeg_min.h"
#include "paths/state.h"
#include "retro/retro_tab.h"
#include "retro/library_scan.h"
#include "retro/cheats.h"
#include "retro/cover_gen.h"
#include "ui/screens.h"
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
  CHECK(retroSystems().size()>=39);
  CHECK(findRetroSystem("snes")!=nullptr);
  CHECK(findRetroSystem("atari")==nullptr);
  CHECK(retroSystemForExtension("sfc")->id=="snes");
  CHECK(retroSystemForExtension("zip")==nullptr);  // ambiguo
  // Core padrao x config
  Config cfg;
  const RetroSystem* snes=findRetroSystem("snes");
  CHECK(resolveCorePath(cfg,*snes)
        =="game:/retro/cores/Snes9x.xex");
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
  fs["game:/retro/roms/psx"]={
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
    if(g.systemId=="psx") ps1Count++;
    if(g.name=="Super Mario World") marioCover=g.hasCover;
  }
  CHECK(snesCount==3); CHECK(ps1Count==2); CHECK(marioCover);
  // Desativado nao varre
  Config off=cfg; off.retroEnabled=false;
  CHECK(scanRetroRoms(off,list,exists).empty());
  // Colecoes automaticas + fileira + busca junto do catalogo 360
  auto rows=retroCollections(roms);
  CHECK(rows.size()==4);  // Retrogames + nes + snes + psx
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
  CHECK(Config{}.retroDownloadCovers);  // padrao: baixar (pedido 2026-12-19)

  // --- Autoboot + Modal Y (desenho Metro720 do dono) ---
  // Runner por sistema + config sobrescrevendo
  Config ac;
  CHECK(resolveRunnerPath(ac,"snes")=="Hdd1:/Apps/Salvia360/Snes9x.xex");
  CHECK(resolveRunnerPath(ac,"ps1")=="Hdd1:/Apps/Salvia360/pcsxr-360.xex");
  CHECK(resolveRunnerPath(ac,"n64")=="Hdd1:/Apps/Salvia360/xbox64.xex");
  ac.retroRunners["snes"]="Snes9x.xex";
  CHECK(resolveRunnerPath(ac,"snes")=="Hdd1:/Apps/Salvia360/Snes9x.xex");
  CHECK(autobootPath(ac)=="Hdd1:/Apps/Salvia360/autoboot.ini");
  // Opcoes por sistema: padrao, clamp do que nao se aplica
  CHECK(defaultRetroOptions("gb").shader==ShaderMode::Lcd3x);
  CHECK(defaultRetroOptions("arcade").shader==ShaderMode::CrtEasyMode);
  RetroGameOptions wide; wide.aspect=AspectMode::Wide169;
  wide.wideColumns=20; wide.overclockPercent=200; wide.msu1=true;
  RetroGameOptions gen=sanitizeRetroOptions("genesis",wide);
  CHECK(gen.aspect==AspectMode::Wide169&&gen.wideColumns==20);
  CHECK(gen.overclockPercent==100&&!gen.msu1);
  RetroGameOptions snesO=sanitizeRetroOptions("snes",wide);
  CHECK(snesO.wideColumns==0&&snesO.aspect==AspectMode::Original43);
  CHECK(snesO.msu1);
  RetroGameOptions ps1O=sanitizeRetroOptions("ps1",wide);
  CHECK(ps1O.overclockPercent==200&&ps1O.aspect==AspectMode::Wide169);
  // Selo PT-BR so com CRC conferindo; MSU-1 detectado; auxiliares
  RetroGameOptions patch; patch.patchPath="game:/patches/jogo.ips";
  patch.patchBaseCrc32=0x0A2F8288;
  CHECK(patchBadgePtBr(0x0A2F8288,patch));
  CHECK(!patchBadgePtBr(0xDEADBEEF,patch));
  CHECK(!patchBadgePtBr(0,patch));
  Game msuGame; msuGame.msu1=true; msuGame.systemId="snes";
  auto badges=retroBadges(msuGame,0x0A2F8288,patch);
  CHECK(badges.size()==2&&badges[0]=="[PT-BR Disponivel]");
  CHECK(badges[1]=="[MSU-1]");
  std::set<std::string> msuFiles={
    "game:/retro/roms/snes/Jogo.msu","game:/retro/roms/snes/Jogo-1.pcm"};
  CHECK(detectMsu1("game:/retro/roms/snes/Jogo.sfc",
        [&](const std::string& p){ return msuFiles.count(p)>0; }));
  CHECK(!detectMsu1("game:/retro/roms/snes/Jogo.sfc",
        [](const std::string&){ return false; }));
  CHECK(isRetroAuxFile("Jogo.msu")&&isRetroAuxFile("Jogo-1.pcm"));
  CHECK(isRetroAuxFile("traducao.ips")&&!isRetroAuxFile("Jogo.sfc"));
  // Autoboot ida-e-volta com shader/controle/retorno/atalhos
  Autoboot ab; ab.rom="Usb0:\\roms\\genesis\\Sonic.md";
  ab.systemId="genesis"; ab.runner="game:/Cores/salvia_runner.xex";
  ab.returnPath="Hdd1:\\Apps\\Metrone\\default.xex";
  ab.shortcutOptions="back+y";  // atalho do projeto antigo, configuravel
  ab.options=gen; ab.options.control=ControlProfile::LightPhaser;
  ab.options.patchPath="game:/patches/sonic.ips";
  ab.options.patchBaseCrc32=0x1234ABCD;
  Autoboot ab2;
  CHECK(parseAutoboot(serializeAutoboot(ab),ab2));
  CHECK(ab2.rom==ab.rom&&ab2.returnPath==ab.returnPath);
  CHECK(ab2.shortcutOptions=="back+y");
  CHECK(ab2.options.wideColumns==20);
  CHECK(ab2.options.control==ControlProfile::LightPhaser);
  CHECK(ab2.options.patchBaseCrc32==0x1234ABCD);
  CHECK(!parseAutoboot("lixo=1\n",ab2));
  // retro.cache ida-e-volta
  RetroOptionsCache cache; cache[ab.rom]=ab.options;
  RetroOptionsCache cache2=parseRetroCache(serializeRetroCache(cache));
  CHECK(cache2.size()==1&&cache2[ab.rom].wideColumns==20);
  // .cfg/.opt + mescla preservando o resto + RA mascarado
  CHECK(salviaCfgLines(gen,"genesis").find("shaderMode=")!=
        std::string::npos);
  CHECK(coreOptLines(gen,"genesis").find("wide_columns=20")!=
        std::string::npos);
  std::string merged=mergeCfgLines("shaderMode=0\noutra=fica\n",
                                   "shaderMode=5\nnova=1\n");
  CHECK(merged.find("shaderMode=5")!=std::string::npos);
  CHECK(merged.find("outra=fica")!=std::string::npos);
  CHECK(merged.find("nova=1")!=std::string::npos);
  CHECK(maskSecret("segredo123")=="********");
  CHECK(raCfgLines("dono","tok",true).find("ra_token=tok")!=
        std::string::npos);
  // Plano de lancamento: autoboot grava via interface fake;
  // launchdata nao grava autoboot (fallback sem patch)
  struct FakeFiles : IStateFiles {
    std::map<std::string,std::string> data;
    bool readText(const std::string& p,std::string& out) override {
      auto it=data.find(p); if(it==data.end()) return false;
      out=it->second; return true; }
    bool writeText(const std::string& p,
                   const std::string& t) override {
      data[p]=t; return true; }
    bool exists(const std::string& p) override {
      return data.count(p)>0; }
    bool ensureDir(const std::string&) override { return true; }
  };
  Game sonic; sonic.name="Sonic"; sonic.systemId="genesis";
  sonic.platform=Platform::Retro; sonic.path=ab.rom;
  Config lc; lc.raUser="dono"; lc.raToken="tok-secreto";
  RetroLaunchPlan plan=buildRetroLaunchPlan(lc,sonic,gen,ReturnMarker{});
  CHECK(plan.useAutoboot&&plan.launchData==ab.rom);
  FakeFiles fakeFiles;
  CHECK(writeRetroLaunchPlan(fakeFiles,plan,"game:/retorno.txt"));
  CHECK(fakeFiles.data.count("Hdd1:/Apps/Salvia360/autoboot.ini")==1);
  CHECK(fakeFiles.data["Hdd1:/Apps/Salvia360/autoboot.ini"].find("retorno=")!=
        std::string::npos);
  CHECK(fakeFiles.data.count("game:/retorno.txt")==1);
  CHECK(fakeFiles.data["Hdd1:/Apps/Salvia360/salvia.cfg"].find("ra_token=")!=
        std::string::npos);
  Config ld=lc; ld.retroAutoboot=false;
  RetroLaunchPlan plan2=buildRetroLaunchPlan(ld,sonic,gen,ReturnMarker{});
  FakeFiles fake2;
  CHECK(!plan2.useAutoboot);
  CHECK(writeRetroLaunchPlan(fake2,plan2,"game:/retorno.txt"));
  CHECK(fake2.data.count("Hdd1:/Apps/Salvia360/autoboot.ini")==0);

  // Traducao alias Aurora <-> device path + fallback dispositivo
  CHECK(auroraAliasToDevicePath("Hdd1:\\Apps\\Salvia360\\Snes9x.xex")==std::string("\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\Snes9x.xex"));
  CHECK(auroraAliasToDevicePath("Usb0:\\roms\\a.md")==std::string("\\Device\\Mass0\\roms\\a.md"));
  CHECK(auroraAliasToDevicePath("Usb1:/roms/a.md")==std::string("\\Device\\Mass1\\roms\\a.md"));
  CHECK(auroraAliasToDevicePath("Usb2:\\x")==std::string("\\Device\\Mass2\\x"));
  CHECK(auroraAliasToDevicePath("hdd:\\x")==std::string("\\Device\\Harddisk0\\Partition1\\x"));
  CHECK(devicePathToAuroraAlias("\\Device\\Mass1\\roms\\a.md")==std::string("Usb1:\\roms\\a.md"));
  // Salvia monta Hdd:, nao Hdd1: (bug Vectorman 2026-12-19)
  CHECK(devicePathToAuroraAlias("\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD")==std::string("Hdd:\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD"));
  CHECK(devicePathToAuroraAlias("Hdd1:\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD")==std::string("Hdd:\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD"));
  auto cands=devicePathCandidates("Hdd1:\\Apps\\Salvia360\\Genesis-Plus-GX.xex");
  CHECK(cands.size()==4);
  CHECK(cands[0]==std::string("\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\Genesis-Plus-GX.xex"));
  CHECK(cands[2]==std::string("\\Device\\Mass1\\Apps\\Salvia360\\Genesis-Plus-GX.xex"));
  // Salvia no externo: resolve p/ Mass1, launch data volta em alias
  std::set<std::string> ext={
    "\\Device\\Mass1\\Apps\\Salvia360\\Genesis-Plus-GX.xex",
    "\\Device\\Mass1\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD"};
  auto extExists=[&](const std::string& p){ return ext.count(p)>0; };
  CHECK(resolveDevicePath("Hdd1:\\Apps\\Salvia360\\Genesis-Plus-GX.xex",extExists)==std::string("\\Device\\Mass1\\Apps\\Salvia360\\Genesis-Plus-GX.xex"));
  Game vect; vect.name="Vectorman"; vect.systemId="genesis";
  vect.platform=Platform::Retro;
  vect.path="Hdd1:\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD";
  RetroLaunchPlan vp=buildRetroLaunchPlan(lc,vect,gen,ReturnMarker{},extExists);
  CHECK(vp.runnerPath==std::string("\\Device\\Mass1\\Apps\\Salvia360\\Genesis-Plus-GX.xex"));
  CHECK(vp.autobootFile==std::string("\\Device\\Mass1\\Apps\\Salvia360\\autoboot.ini"));
  CHECK(vp.launchData==std::string("Usb1:\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD"));
  CHECK(vp.autobootText.find("rom=Usb1:")!=std::string::npos);
  // SNES (bug 2026-12-19 "nao foi possivel descompactar"):
  // runner do cfg do Salvia (Snes9x2010) manda sobre a tabela
  // (Snes9x); launch data em Hdd:\\roms\\snes\\<rom>.smc.
  {
    Game mario; mario.name="Mario"; mario.systemId="snes";
    mario.platform=Platform::Retro;
    mario.path="Hdd1:\\Apps\\Salvia360\\roms\\snes\\Mario.smc";
    std::set<std::string> have={
      "\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\Snes9x.xex",
      "\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\Snes9x2010.xex",
      "\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\roms\\snes\\Mario.smc"};
    auto has=[&](const std::string& p){ return have.count(p)>0; };
    RetroLaunchPlan sp=buildRetroLaunchPlan(lc,mario,gen,
        ReturnMarker{},has,"Snes9x2010.xex");
    CHECK(sp.runnerPath.find("Snes9x2010.xex")!=
          std::string::npos);
    CHECK(sp.launchData==std::string(
        "Hdd:\\Apps\\Salvia360\\roms\\snes\\Mario.smc"));
    // Override inexistente cai p/ o core da tabela.
    RetroLaunchPlan sp2=buildRetroLaunchPlan(lc,mario,gen,
        ReturnMarker{},has,"NaoExiste.xex");
    CHECK(sp2.runnerPath.find("\\Snes9x.xex")!=
          std::string::npos);
  }
  // Lancamento genesis/snes/arcade (regressao 2026-12-20:
  // nenhuma ROM abria). Tabela manda no genesis mesmo com cfg
  // apontando outro core; SNES cfg primeiro; arcade fbneo.
  {
    std::set<std::string> have={
      "\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\Genesis-Plus-GX.xex",
      "\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\picodrive.xex",
      "\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\fbneo.xex",
      "\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD",
      "\\Device\\Harddisk0\\Partition1\\Apps\\Salvia360\\roms\\arcade\\sf2.zip"};
    auto has=[&](const std::string& p){ return have.count(p)>0; };
    RetroLaunchPlan gp=buildRetroLaunchPlan(lc,vect,gen,
        ReturnMarker{},has,"picodrive.xex");
    CHECK(gp.runnerPath.find("Genesis-Plus-GX.xex")!=
          std::string::npos);
    CHECK(gp.launchData==std::string(
        "Hdd:\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD"));
    Game sf2; sf2.name="sf2"; sf2.systemId="arcade";
    sf2.platform=Platform::Retro;
    sf2.path="Hdd1:\\Apps\\Salvia360\\roms\\arcade\\sf2.zip";
    RetroLaunchPlan ap=buildRetroLaunchPlan(lc,sf2,gen,
        ReturnMarker{},has,"fbneo.xex");
    CHECK(ap.runnerPath.find("fbneo.xex")!=std::string::npos);
    CHECK(ap.launchData==std::string(
        "Hdd:\\Apps\\Salvia360\\roms\\arcade\\sf2.zip"));
    // Escrita falhando nao bloqueia (fail-open): retorna false
    // p/ log, mas o plano/launch data seguem validos.
    struct FailFiles : IStateFiles {
      bool readText(const std::string&,std::string&) override {
        return false; }
      bool writeText(const std::string&,
                     const std::string&) override {
        return false; }
      bool exists(const std::string&) override { return false; }
      bool ensureDir(const std::string&) override {
        return false; }
    } failFiles;
    CHECK(!writeRetroLaunchPlan(failFiles,gp,"game:/retorno.txt"));
    CHECK(!gp.launchData.empty()&&!gp.runnerPath.empty());
  }
  // JPEG do background do scraper decodifica (32x18 sintetico).
  {
    static const char jpg[]=
      "\xff\xd8\xff\xe0\x00\x10\x4a\x46\x49\x46\x00\x01\x01\x00\x00\x01\x00\x01\x00\x00\xff\xdb\x00\x43"
      "\x00\x06\x04\x05\x06\x05\x04\x06\x06\x05\x06\x07\x07\x06\x08\x0a\x10\x0a\x0a\x09\x09\x0a\x14\x0e"
      "\x0f\x0c\x10\x17\x14\x18\x18\x17\x14\x16\x16\x1a\x1d\x25\x1f\x1a\x1b\x23\x1c\x16\x16\x20\x2c\x20"
      "\x23\x26\x27\x29\x2a\x29\x19\x1f\x2d\x30\x2d\x28\x30\x25\x28\x29\x28\xff\xdb\x00\x43\x01\x07\x07"
      "\x07\x0a\x08\x0a\x13\x0a\x0a\x13\x28\x1a\x16\x1a\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28"
      "\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28"
      "\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\x28\xff\xc0\x00\x11\x08\x00\x12\x00\x20\x03"
      "\x01\x22\x00\x02\x11\x01\x03\x11\x01\xff\xc4\x00\x1f\x00\x00\x01\x05\x01\x01\x01\x01\x01\x01\x00"
      "\x00\x00\x00\x00\x00\x00\x00\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\xff\xc4\x00\xb5\x10\x00"
      "\x02\x01\x03\x03\x02\x04\x03\x05\x05\x04\x04\x00\x00\x01\x7d\x01\x02\x03\x00\x04\x11\x05\x12\x21"
      "\x31\x41\x06\x13\x51\x61\x07\x22\x71\x14\x32\x81\x91\xa1\x08\x23\x42\xb1\xc1\x15\x52\xd1\xf0\x24"
      "\x33\x62\x72\x82\x09\x0a\x16\x17\x18\x19\x1a\x25\x26\x27\x28\x29\x2a\x34\x35\x36\x37\x38\x39\x3a"
      "\x43\x44\x45\x46\x47\x48\x49\x4a\x53\x54\x55\x56\x57\x58\x59\x5a\x63\x64\x65\x66\x67\x68\x69\x6a"
      "\x73\x74\x75\x76\x77\x78\x79\x7a\x83\x84\x85\x86\x87\x88\x89\x8a\x92\x93\x94\x95\x96\x97\x98\x99"
      "\x9a\xa2\xa3\xa4\xa5\xa6\xa7\xa8\xa9\xaa\xb2\xb3\xb4\xb5\xb6\xb7\xb8\xb9\xba\xc2\xc3\xc4\xc5\xc6"
      "\xc7\xc8\xc9\xca\xd2\xd3\xd4\xd5\xd6\xd7\xd8\xd9\xda\xe1\xe2\xe3\xe4\xe5\xe6\xe7\xe8\xe9\xea\xf1"
      "\xf2\xf3\xf4\xf5\xf6\xf7\xf8\xf9\xfa\xff\xc4\x00\x1f\x01\x00\x03\x01\x01\x01\x01\x01\x01\x01\x01"
      "\x01\x00\x00\x00\x00\x00\x00\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\xff\xc4\x00\xb5\x11\x00"
      "\x02\x01\x02\x04\x04\x03\x04\x07\x05\x04\x04\x00\x01\x02\x77\x00\x01\x02\x03\x11\x04\x05\x21\x31"
      "\x06\x12\x41\x51\x07\x61\x71\x13\x22\x32\x81\x08\x14\x42\x91\xa1\xb1\xc1\x09\x23\x33\x52\xf0\x15"
      "\x62\x72\xd1\x0a\x16\x24\x34\xe1\x25\xf1\x17\x18\x19\x1a\x26\x27\x28\x29\x2a\x35\x36\x37\x38\x39"
      "\x3a\x43\x44\x45\x46\x47\x48\x49\x4a\x53\x54\x55\x56\x57\x58\x59\x5a\x63\x64\x65\x66\x67\x68\x69"
      "\x6a\x73\x74\x75\x76\x77\x78\x79\x7a\x82\x83\x84\x85\x86\x87\x88\x89\x8a\x92\x93\x94\x95\x96\x97"
      "\x98\x99\x9a\xa2\xa3\xa4\xa5\xa6\xa7\xa8\xa9\xaa\xb2\xb3\xb4\xb5\xb6\xb7\xb8\xb9\xba\xc2\xc3\xc4"
      "\xc5\xc6\xc7\xc8\xc9\xca\xd2\xd3\xd4\xd5\xd6\xd7\xd8\xd9\xda\xe2\xe3\xe4\xe5\xe6\xe7\xe8\xe9\xea"
      "\xf2\xf3\xf4\xf5\xf6\xf7\xf8\xf9\xfa\xff\xda\x00\x0c\x03\x01\x00\x02\x11\x03\x11\x00\x3f\x00\xe7"
      "\x28\xa2\x8a\xfb\xf3\xe1\x02\x8a\x28\xa0\x02\x8a\x28\xa0\x02\x8a\x28\xa0\x0f\xff\xd9";
    RgbaImage img;
    CHECK(decodeJpeg(std::string(jpg,sizeof(jpg)-1),img));
    CHECK(img.w==32&&img.h==18);
    RgbaImage img2;
    CHECK(decodeImageAuto(std::string(jpg,sizeof(jpg)-1),img2));
  }
  // Modal Y: campos por sistema + ajuste ciclando
  auto fieldsGen=retroModalFields("genesis",gen,badges);
  bool hasCols=false,hasOver=false;
  for(auto& f:fieldsGen){ hasCols|=f.id=="colunas";
                          hasOver|=f.id=="overclock"; }
  CHECK(hasCols&&!hasOver);
  auto fieldsPs1=retroModalFields("ps1",ps1O,{});
  hasOver=false; for(auto& f:fieldsPs1) hasOver|=f.id=="overclock";
  CHECK(hasOver);
  RetroGameOptions adj=defaultRetroOptions("snes");
  ShaderMode before=adj.shader;
  retroModalAdjust("snes",adj,"shader",1);
  CHECK(adj.shader!=before);
  retroModalAdjust("snes",adj,"ra",1);
  CHECK(!adj.raEnabled);
  // Config autoboot/atalhos/RA ida-e-volta
  Config cc=parseConfig(
    "retro_modo=launchdata\nretro_cores_pasta=Usb0:\\Cores\n"
    "retro_runner_ps1=meu_ps1.xex\nretro_atalho_opcoes=back+y\n"
    "ra_usuario=dono\n");
  CHECK(!cc.retroAutoboot&&cc.retroCoresDir=="Usb0:\\Cores");
  CHECK(cc.retroRunners["ps1"]=="meu_ps1.xex");
  CHECK(cc.retroShortcutOptions=="back+y"&&cc.raUser=="dono");
  Config cc2=parseConfig(serializeConfig(cc));
  CHECK(cc2.retroAutoboot==cc.retroAutoboot);
  CHECK(cc2.retroShortcutOptions=="back+y");

  // Aba Retro: biblioteca.txt -> sistemas/jogos, caminho do dono
  Config tabCfg;
  auto tab=parseRetroLibrary(
    "genesis|Genesis|Vectorman|Vectorman.SMD|ABCD1234|capa|1\n"
    "genesis|Genesis|Sonic|Sonic.md|-|-|0\n"
    "snes|Super Nintendo|Super Mario World|smw.sfc|-|-|0\n"
    "linha quebrada\n",tabCfg);
  CHECK(tab.size()==2&&tab[0].games.size()==2);
  CHECK(tab[0].games[1].name=="Vectorman");
  CHECK(tab[0].games[1].path==
        "Hdd1:/Apps/Salvia360\\roms\\Genesis\\Vectorman.SMD");
  CHECK(tab[0].games[1].platform==Platform::Retro);
  CHECK(parseRetroLibrary("",tabCfg).empty());
  // Maquina de estado: RB entra, navega, A lanca, X gera, B volta
  NavState nav; PadState pad;
  pad.rb=true; navigate(nav,pad,{3,3},10,{2,1});
  CHECK(nav.screen==Screen::Library);  // retro virou categoria
  nav.screen=Screen::RetroTab;
  pad=PadState{}; navigate(nav,pad,{3,3},10,{2,1});
  pad.right=true; navigate(nav,pad,{3,3},10,{2,1});
  CHECK(nav.retroCol==1);
  pad=PadState{}; navigate(nav,pad,{3,3},10,{2,1});
  pad.down=true; navigate(nav,pad,{3,3},10,{2,1});
  CHECK(nav.retroRow==1&&nav.retroCol==0);  // clamp na fileira menor
  pad=PadState{}; navigate(nav,pad,{3,3},10,{2,1});
  pad.a=true;
  CHECK(navigate(nav,pad,{3,3},10,{2,1}).retroLaunch);
  pad=PadState{}; navigate(nav,pad,{3,3},10,{2,1});
  pad.x=true;
  CHECK(navigate(nav,pad,{3,3},10,{2,1}).retroGenerate);
  pad=PadState{}; navigate(nav,pad,{3,3},10,{2,1});
  pad.b=true; navigate(nav,pad,{3,3},10,{2,1});
  CHECK(nav.screen==Screen::Home);
  // Retorno perfeito: marcador ida-e-volta aba/sistema/jogo/rolagem
  ReturnMarker rm; rm.screen="retro"; rm.row=0; rm.focus=1;
  rm.systemId="genesis"; rm.game="Vectorman"; rm.scroll=220;
  ReturnMarker rmBack;
  CHECK(parseReturnMarker(serializeReturnMarker(rm),rmBack));
  CHECK(rmBack.screen=="retro"&&rmBack.game=="Vectorman"&&
        rmBack.focus==1&&rmBack.scroll==220);
  // X gera executavel solto: stubBytes fake XEX2 remendavel + rom.txt
  struct GenFakeFiles : IStateFiles {
    std::map<std::string,std::string> f;
    bool readText(const std::string& p,std::string& o) override {
      auto it=f.find(p); if(it==f.end()) return false;
      o=it->second; return true; }
    bool writeText(const std::string& p,
                   const std::string& s) override {
      f[p]=s; return true; }
    bool exists(const std::string& p) override {
      return f.count(p)>0; }
    bool ensureDir(const std::string&) override { return true; }
  } genFake;
  std::string stubBytes(0x400,'\0');
  stubBytes.replace(0,4,"XEX2");
  auto put32=[&](size_t off,std::uint32_t v){
    stubBytes[off]=(char)(v>>24); stubBytes[off+1]=(char)(v>>16);
    stubBytes[off+2]=(char)(v>>8); stubBytes[off+3]=(char)v; };
  put32(8,0x300); put32(16,0x100); put32(20,1);
  put32(0x18,0x00040006); put32(0x1C,0x200);
  genFake.f[tabCfg.retroStubTemplate]=stubBytes;
  RetroGenerateResult genRes=generateRetroShortcut(
      genFake,tabCfg,tab[0].games[1],"Genesis");
  CHECK(genRes.ok&&genRes.created);
  std::string devDir=auroraAliasToDevicePath(genRes.dir);
  CHECK(genFake.exists(devDir+"\\default.xex"));
  CHECK(genFake.f[devDir+"\\rom.txt"].find("Vectorman.SMD")!=
        std::string::npos);
  CHECK(genFake.f[devDir+"\\rom.txt"].find("Genesis-Plus-GX.xex")!=
        std::string::npos);
  RetroGenerateResult gen2=generateRetroShortcut(
      genFake,tabCfg,tab[0].games[1],"Genesis");
  CHECK(gen2.ok&&!gen2.created);  // idempotente
  // Pasta de saida = um componente por nivel: display com barra
  // nao aninha (bug 2026-12-19: Games\Retro\Megadrive \ Genesis\
  // Vectorman, um nivel a mais p/ a varredura da dash).
  CHECK(retroSystemFolderName("Megadrive / Genesis")=="Megadrive");
  CHECK(retroSystemFolderName("Super Nintendo / Super Famicom")
        =="Super Nintendo");
  CHECK(retroSystemFolderName("Mega Drive")=="Mega Drive");
  CHECK(retroSystemFolderName("M.A.M.E.")=="M.A.M.E");
  CHECK(retroGameFolderName("Jogo:  Teste.")=="Jogo- Teste");
  RetroGenerateResult genBarra=generateRetroShortcut(
      genFake,tabCfg,tab[0].games[1],"Megadrive / Genesis");
  CHECK(genBarra.ok);
  CHECK(genBarra.dir==tabCfg.retroOutputDir+"\\Megadrive\\Vectorman");
  CHECK(genBarra.dir.find("Genesis")==std::string::npos);
  CHECK(genFake.exists(auroraAliasToDevicePath(genBarra.dir)+
                       "\\capa.png"));
  // Nome com caractere invalido p/ FATX: pasta sanitizada,
  // nome exibido/rom.txt preservado.
  Game jogoColon=tab[0].games[1];
  jogoColon.name="Vectorman: Missao Final";
  RetroGenerateResult genColon=generateRetroShortcut(
      genFake,tabCfg,jogoColon,"Megadrive / Genesis");
  CHECK(genColon.ok);
  CHECK(genColon.dir==tabCfg.retroOutputDir+
        "\\Megadrive\\Vectorman- Missao Final");
  CHECK(genColon.dir.find(':')==
        tabCfg.retroOutputDir.find(':'));  // so o ':' do Hdd1:
  CHECK(genFake.f[auroraAliasToDevicePath(genColon.dir)+
                  "\\rom.txt"].find(
        "nome=Vectorman: Missao Final")!=std::string::npos);
  // Arte empacotada images.bin (FilePackage v2): offset do indice
  // e dentro do blob, arquivo = 8+offset. Regressao 2026-12-19.
  {
    RgbaImage px; px.w=2; px.h=2;
    px.px={255,0,0,255, 0,255,0,255, 0,0,255,255, 9,9,9,255};
    std::string png=encodePng(px);
    std::string pack;
    auto w32=[&](std::uint32_t v){ for(int i=0;i<4;i++)
      pack+=(char)((v>>(8*i))&0xFF); };
    auto w64=[&](std::uint64_t v){ for(int i=0;i<8;i++)
      pack+=(char)((v>>(8*i))&0xFF); };
    w32(0x46474B50u); w32(2); pack+=png;
    std::uint32_t idx=(std::uint32_t)pack.size();
    w32(1);
    std::string name="box2d/Vectorman (USA).png";
    w32((std::uint32_t)name.size()); pack+=name;
    w32(0); w64(0); w64(png.size()); w32(idx);
    RetroTabSystem sysPk; sysPk.id="genesis";
    sysPk.display="Megadrive"; sysPk.assetsDir="assets\\genesis";
    genFake.f["assets\\genesis\\images.bin"]=pack;
    Game gPk=tab[0].games[1]; gPk.coverPath=""; gPk.cartPath="";
    gPk.backgroundPath="";
    RetroGenerateResult genPk=generateRetroShortcut(
        genFake,tabCfg,gPk,sysPk);
    CHECK(genPk.ok);
    CHECK(genPk.message.find("arte box2d")!=std::string::npos);
  }
  // Nome da fileira no formato original + formato do console
  CHECK(tab[0].display=="Megadrive / Genesis");
  CHECK(tab[1].display=="Super Nintendo / Super Famicom");
  CHECK(tab[0].coreFile=="Genesis-Plus-GX.xex");
  CHECK(tab[0].formatLine.find("320x224")!=std::string::npos);
  CHECK(findRetroSystem("Genesis")->id=="genesis");
  CHECK(findRetroSystem("ps1")->id=="psx");
  CHECK(findRetroSystem("vb")->id=="virtualboy");
  CHECK(resolveRunnerPath(tabCfg,"atarilynx")==
        "Hdd1:/Apps/Salvia360/beetle-lynx.xex");
  CHECK(resolveRunnerPath(tabCfg,"x68000")==
        "Hdd1:/Apps/Salvia360/px68k.xex");
  // Instalacao do Salvia: salvia.cfg + config/<emu>.cfg mandam
  auto emuList=parseSalviaEmulatorList(
    "# comentario\nemulators=genesis snes psx\nmusicVolume=7\n");
  CHECK(emuList.size()==3&&emuList[0]=="genesis");
  SalviaEmuConfig emuGen=parseSalviaEmuConfig("genesis",
    "name=Mega Drive / Genesis (aba dele)\n"
    "system=genesis\nexecutable=Genesis-Plus-GX.xex;picodrive.xex\n"
    "rom_directory=Hdd:\\Apps\\Salvia360\\roms\\Genesis\n"
    "assets=assets\\genesis\nmusic_file=assets\\music\\genesis.mp3\n");
  CHECK(emuGen.name=="Mega Drive / Genesis (aba dele)");
  CHECK(emuGen.executable=="Genesis-Plus-GX.xex");
  std::set<std::string> salviaFiles={
    "Hdd1:/Apps/Salvia360\\assets\\genesis\\title.png",
    "Hdd1:/Apps/Salvia360\\assets\\genesis\\background.jpg",
    "Hdd1:/Apps/Salvia360\\assets\\genesis\\box2d\\Vectorman.png",
    "Hdd1:/Apps/Salvia360\\data\\saves\\Vectorman.srm",
    "Hdd1:/Apps/Salvia360\\data\\states\\Vectorman.state",
    "Hdd1:/Apps/Salvia360\\data\\cheats\\Genesis Plus GX\\"
      "Vectorman.cht",
    "Hdd1:/Apps/Salvia360\\roms\\Genesis\\Vectorman.opt"};
  applySalviaConfigs(tab,tabCfg,{emuGen},
    [&](const std::string& p){ return salviaFiles.count(p)>0; });
  CHECK(tab[0].display=="Mega Drive / Genesis (aba dele)");
  CHECK(tab[0].hasTitle&&tab[0].hasBackground);
  CHECK(tab[0].musicFile.find("genesis.mp3")!=std::string::npos);
  const Game& vectTab=tab[0].games[1];
  CHECK(vectTab.hasCover&&vectTab.coverPath.find("box2d")!=
        std::string::npos);
  CHECK(vectTab.hasSave&&vectTab.hasState&&vectTab.hasCheat&&vectTab.hasOpt);
  CHECK(!tab[0].games[0].hasSave);  // Sonic sem save: sem selo
  // Cartucho: box2d do Salvia e caixa/cartucho; candidatos cart/
  CHECK(vectTab.hasCart&&vectTab.cartPath.find("box2d")!=
        std::string::npos);
  auto cartPaths=salviaCartArtPaths("Hdd1:\\assets\\genesis",
                                    "Vectorman.SMD");
  CHECK(cartPaths.size()==6&&
        cartPaths[0].find("cart\\Vectorman.png")!=
          std::string::npos);
  // PNG proprio: encode -> decode ida-e-volta, lixo recusado
  RgbaImage synth; synth.w=17; synth.h=9;
  synth.px.resize(17*9*4);
  for(size_t i=0;i<synth.px.size();i++)
    synth.px[i]=(std::uint8_t)(i*37%256);
  RgbaImage synthBack;
  CHECK(decodePng(encodePng(synth),synthBack));
  CHECK(synthBack.w==17&&synthBack.h==9&&
        synthBack.px==synth.px);
  CHECK(!decodePng(std::string("nao e png"),synthBack));
  // Compositor: faixa preta Mega Drive, clara Master System,
  // logo assentado, arte no corpo, S3DV 127208 B
  RgbaImage logo; logo.w=40; logo.h=10;
  logo.px.assign(40*10*4,255);
  RgbaImage art; art.w=10; art.h=10;
  art.px.assign(10*10*4,0);
  for(size_t i=0;i<art.px.size();i+=4){
    art.px[i]=200; art.px[i+1]=30; art.px[i+2]=30;
    art.px[i+3]=255; }
  RgbaImage cover=composeRetroCover("genesis","Mega Drive",
                                    "Vectorman",logo,art);
  CHECK(cover.w==424&&cover.h==600);
  size_t bodyPx=((size_t)300*424+212)*4;
  CHECK(cover.px[bodyPx]==200&&cover.px[bodyPx+1]==30);
  std::string s3dv=packS3dv(cover);
  CHECK(s3dv.size()==127208&&s3dv.compare(0,4,"S3DV")==0);
  RgbaImage coverSms=composeRetroCover("sms","Master System",
                                       "Alex Kidd",RgbaImage(),
                                       RgbaImage());
  CHECK(coverSms.px[(7*424+7)*4]>200);  // faixa clara TecToy
  // Arte horizontal (caixa SNES 800x400): inteira pela largura,
  // bordas sem corte, resto fundo desfocado/escurecido dela.
  RgbaImage wideArt; wideArt.w=800; wideArt.h=400;
  wideArt.px.assign(800*400*4,255);
  for(int y=0;y<400;y++) for(int x=0;x<800;x++){
    uint8_t* p=&wideArt.px[((size_t)y*800+x)*4];
    if(x<40){ p[0]=255; p[1]=0; p[2]=0; }
    else if(x>=760){ p[0]=0; p[1]=0; p[2]=255; }
    else if(x>=380&&x<420&&y>=180&&y<220){
      p[0]=0; p[1]=200; p[2]=0; }
    else { p[0]=240; p[1]=240; p[2]=240; }
    p[3]=255;
  }
  RgbaImage coverSnes=composeRetroCover(
      "snes","Super Nintendo","Jogo Horizontal",
      RgbaImage(),wideArt);
  CHECK(coverSnes.w==424&&coverSnes.h==600);
  auto pxAt=[&](int x,int y)->const uint8_t*{
    return &coverSnes.px[((size_t)y*424+x)*4]; };
  CHECK(pxAt(400,20)[0]<30);            // faixa preta no topo
  // Arte: altura 212 a partir de y=172; bordas visiveis.
  CHECK(pxAt(4,278)[0]>200&&pxAt(4,278)[2]<80);
  CHECK(pxAt(419,278)[2]>200&&pxAt(419,278)[0]<80);
  CHECK(pxAt(212,278)[1]>150);          // centro intacto
  CHECK(pxAt(212,90)[0]<160);           // fundo escurecido
  CHECK(pxAt(212,560)[0]<160);
  // X gera capa junto: capa.png + <TitleID>.bin ao lado do stub
  CHECK(genFake.exists(devDir+"\\capa.png"));
  char tidHex[16];
  std::snprintf(tidHex,sizeof tidHex,"%08X",
                retroTitleId("genesis","Vectorman"));
  CHECK(genFake.exists(devDir+"\\"+tidHex+".bin"));
  CHECK(genFake.f[devDir+"\\capa.png"].compare(1,3,"PNG")==0);
  CHECK(genRes.message.find("capa")!=std::string::npos);
  // Trapacas: .cht padrao RetroArch que o Salvia baixa
  // (data/cheats/<core>/<rom>.cht), parse + liga/desliga
  // preservando o resto do arquivo + traducao PT.
  const std::string cht=
    "cheats = 3\n\n"
    "cheat0_desc = \"Infinite Health\"\n"
    "cheat0_code = \"FF00:09\"\n"
    "cheat0_enable = false\n\n"
    "cheat1_desc = \"Level Select\"\n"
    "cheat1_code = \"ABCD-EFGH\"\n"
    "cheat1_enable = true\n\n"
    "cheat2_desc = \"Invincibility\"\n"
    "cheat2_address = \"1234\"\n"
    "cheat2_value = \"255\"\n";
  auto cheats=parseCheats(cht);
  CHECK(cheats.size()==3);
  CHECK(cheats[0].desc=="Infinite Health"&&!cheats[0].enabled);
  CHECK(cheats[1].enabled&&cheats[1].code=="ABCD-EFGH");
  CHECK(cheatsEnabledCount(cheats)==1);
  std::string chtOn=setCheatEnabled(cht,0,true);
  CHECK(parseCheats(chtOn)[0].enabled);
  CHECK(chtOn.find("cheat1_code = \"ABCD-EFGH\"")!=
        std::string::npos);  // resto intacto
  std::string chtOff=setCheatEnabled(chtOn,1,false);
  CHECK(!parseCheats(chtOff)[1].enabled);
  // Sem cheatN_enable (RA-handled): insere apos desc/address.
  std::string cht2=setCheatEnabled(cht,2,true);
  CHECK(parseCheats(cht2)[2].enabled);
  CHECK(cht2.find("cheat2_value")!=std::string::npos);
  CHECK(translateCheatDesc("Infinite Health")=="Vida infinita");
  CHECK(translateCheatDesc("Infinite Lives")=="Vidas infinitas");
  CHECK(translateCheatDesc("Infinite Ammo")=="Municao infinita");
  CHECK(translateCheatDesc("Invincibility")=="Invencibilidade");
  CHECK(translateCheatDesc("Level Select")=="Selecionar fase");
  CHECK(translateCheatDesc("Player 1 Infinite Energy")==
        "Jogador 1 energia infinita");
  CHECK(translateCheatDesc("Moon Jump")=="Pulo lunar");
  CHECK(translateCheatDesc("Codigo XYZ do autor")==
        "Codigo XYZ do autor");  // sem traducao: original
  // Selo de tamanho da epoca (megabits nas caixas).
  CHECK(retroCartSizeLabel("genesis",2u<<20)=="16 MEGA");
  CHECK(retroCartSizeLabel("genesis",1u<<20)=="8 MEGA");
  CHECK(retroCartSizeLabel("snes",(4u<<20)+512)=="32 MEGA");
  CHECK(retroCartSizeLabel("nes",256u<<10)=="2 MEGA");
  CHECK(retroCartSizeLabel("gb",32u<<10)=="32 KB");
  CHECK(retroCartSizeLabel("psx",650ull<<20)=="650 MB");
  CHECK(retroCartSizeLabel("genesis",0).empty());
  Game vectCheat; vectCheat.platform=Platform::Retro;
  vectCheat.systemId="genesis";
  vectCheat.path="Hdd1:/Apps/Salvia360/roms/Genesis/Vectorman.SMD";
  Config cheatCfg;
  CHECK(cheatFilePath(cheatCfg,vectCheat)=="Hdd1:/Apps/Salvia360"
        "\\data\\cheats\\Genesis Plus GX\\Vectorman.cht");
  // Candidatos .cht: core executavel, sistema e nome com regiao.
  {
    auto cands=cheatFileCandidates(cheatCfg,vectCheat,
                                   "Genesis-Plus-GX.xex");
    auto has=[&](const std::string& sub){
      for(const auto& c:cands)
        if(c.find(sub)!=std::string::npos) return true;
      return false; };
    CHECK(has("data\\cheats\\Genesis-Plus-GX\\Vectorman.cht"));
    CHECK(has("data\\cheats\\genesis\\Vectorman.cht"));
    CHECK(has("Genesis Plus GX\\Vectorman (USA).cht"));
    CHECK(cands[0]==cheatFilePath(cheatCfg,vectCheat));
  }
  // Assets do scraper: assets= pelado/game:\ e arte no
  // title_bkg_assets= (fbneo: assets\mame x assets\fbn).
  {
    std::vector<RetroTabSystem> fbTab(1);
    fbTab[0].id="fbneo"; fbTab[0].display="Arcade FBNeo";
    Game sf; sf.name="Street Fighter II"; sf.systemId="fbneo";
    sf.path="Hdd1:/Apps/Salvia360/roms/arcade/sf2.zip";
    fbTab[0].games.push_back(sf);
    SalviaEmuConfig fb=parseSalviaEmuConfig("fbneo",
        "name=Final Burn\nexecutable=fbneo.xex;fbanext.xex\n"
        "rom_directory=fbneo\nassets=mame\n"
        "title_bkg_assets=game:\\assets\\fbn\n");
    Config fbCfg;
    applySalviaConfigs(fbTab,fbCfg,{fb},
        [](const std::string& p){
          return p.find("assets\\fbn\\images.bin")!=
                     std::string::npos||
                 p.find("data\\cheats\\FBNeo\\sf2.cht")!=
                     std::string::npos; });
    CHECK(fbTab[0].hasPackedArt);
    CHECK(fbTab[0].assetsDir.find("assets\\fbn")!=
          std::string::npos);
    CHECK(fbTab[0].games[0].hasCheat);
    auto dirs=salviaAssetDirs(fbCfg,fbTab[0]);
    bool hasMame=false;
    for(const auto& d:dirs)
      if(d.find("assets\\mame")!=std::string::npos) hasMame=true;
    CHECK(hasMame);
  }
  // Biblioteca automatica: salvia.cfg + config/<emu>.cfg mandam,
  // ROMs listadas da pasta, biblioteca.txt so complemento.
  {
    struct ScanFake : IStateFiles {
      std::map<std::string,std::string> f;
      std::map<std::string,std::vector<StateDirEntry>> dirs;
      bool readText(const std::string& p,std::string& o) override {
        auto it=f.find(p); if(it==f.end()) return false;
        o=it->second; return true; }
      bool writeText(const std::string& p,
                     const std::string& s) override {
        f[p]=s; return true; }
      bool exists(const std::string& p) override {
        return f.count(p)>0; }
      bool ensureDir(const std::string&) override { return true; }
      bool listDir(const std::string& p,
                   std::vector<StateDirEntry>& o) override {
        auto it=dirs.find(p); if(it==dirs.end()) return false;
        o=it->second; return true; }
    } scanFake;
    const std::string dev="\\Device\\Harddisk0\\Partition1";
    scanFake.f[dev+"\\Apps\\Salvia360\\salvia.cfg"]=
        "emulators=genesis snes\n";
    scanFake.f[dev+"\\Apps\\Salvia360\\config\\genesis.cfg"]=
        "name=Megadrive / Genesis\n"
        "executable=Genesis-Plus-GX.xex\n"
        "rom_directory=Hdd:\\Apps\\Salvia360\\roms\\Genesis\n"
        "assets=assets\\genesis\n";
    scanFake.f[dev+"\\Apps\\Salvia360\\config\\snes.cfg"]=
        "name=Super Nintendo / Super Famicom\n"
        "executable=Snes9x.xex\n"
        "rom_directory=Hdd:\\Apps\\Salvia360\\roms\\snes\n"
        "assets=assets\\snes\n";
    scanFake.dirs[dev+"\\Apps\\Salvia360\\roms\\Genesis"]={
        {"Vectorman.SMD",false,100},
        {"Sonic the Hedgehog (USA).md",false,200},
        {"leiame.txt",false,10},{"Vectorman.ips",false,10}};
    scanFake.dirs[dev+"\\Apps\\Salvia360\\roms\\snes"]={
        {"Super Mario World (USA).sfc",false,300},
        {"[BIOS] Super Famicom.zip",false,10}};
    // Capa gerada (prioridade) + baixada do mesmo jogo.
    scanFake.f[dev+"\\Games\\Retro\\Megadrive\\Vectorman\\capa.png"]=
        encodePng(synth);
    char sonicTid[16],marioTid[16];
    std::snprintf(sonicTid,sizeof sonicTid,"%08X",
                  retroTitleId("genesis","Sonic the Hedgehog"));
    std::snprintf(marioTid,sizeof marioTid,"%08X",
                  retroTitleId("snes","Super Mario World"));
    scanFake.f[std::string("game:\\capas\\")+sonicTid+".png"]=
        encodePng(synth);
    // Arte do Mario so dentro do images.bin do Salvia.
    {
      std::string png=encodePng(synth),pack;
      auto w32=[&](std::uint32_t v){ for(int i=0;i<4;i++)
        pack+=(char)((v>>(8*i))&0xFF); };
      auto w64=[&](std::uint64_t v){ for(int i=0;i<8;i++)
        pack+=(char)((v>>(8*i))&0xFF); };
      w32(0x46474B50u); w32(2); pack+=png;
      std::uint32_t idx=(std::uint32_t)pack.size();
      w32(1);
      std::string name="box2d/Super Mario World (USA).png";
      w32((std::uint32_t)name.size()); pack+=name;
      w32(0); w64(0); w64(png.size()); w32(idx);
      scanFake.f[dev+"\\Apps\\Salvia360\\assets\\snes\\images.bin"]=
          pack;
    }
    Config scanCfg;
    auto complement=parseRetroLibrary(
        "genesis|Genesis|Vectorman|Vectorman.SMD|-|-|0\n"
        "genesis|Genesis|Jogo Extra|Extra.md|-|-|0\n",scanCfg);
    Paths scanPaths;
    // Abertura sem indice nao varre; 1a carga e o comando manual.
    RetroLibraryLoadResult load=loadRetroLibrary(
        scanFake,scanCfg,scanPaths,complement,{},true);
    CHECK(load.scanned&&!load.fromCache);
    CHECK(load.gameCount==4);  // 2 genesis + mario + complemento
    CHECK(load.systemCount==2);
    CHECK(load.systems[0].display=="Megadrive / Genesis");
    const Game* vect=nullptr; const Game* sonic=nullptr;
    const Game* mario=nullptr;
    for(const auto& s:load.systems)
      for(const Game& g:s.games){
        if(g.name=="Vectorman") vect=&g;
        if(g.name=="Sonic the Hedgehog") sonic=&g;
        if(g.name=="Super Mario World") mario=&g;
      }
    CHECK(vect&&vect->hasCover);
    CHECK(vect->coverPath.find("Games\\Retro\\Megadrive\\"
          "Vectorman\\capa.png")!=std::string::npos);
    CHECK(sonic&&sonic->coverPath.find("capas-faixa\\")!=
          std::string::npos);
    CHECK(mario&&mario->coverPath.find("capas-faixa\\")!=
          std::string::npos);
    CHECK(scanFake.exists(
        std::string("game:\\cache\\arte\\")+marioTid+".png"));
    CHECK(scanFake.exists(retroLibraryCachePath(scanPaths)));
    // Abertura seguinte: indice, mesmo sem listar pasta.
    scanFake.dirs.clear();
    RetroLibraryLoadResult cached=loadRetroLibrary(
        scanFake,scanCfg,scanPaths,complement,load.systems,false);
    CHECK(cached.fromCache&&cached.gameCount==4);
    // ROM nova + Atualizar biblioteca: entra e conta os novos.
    scanFake.dirs[dev+"\\Apps\\Salvia360\\roms\\Genesis"]={
        {"Vectorman.SMD",false,100},
        {"Sonic the Hedgehog (USA).md",false,200},
        {"Streets of Rage 2 (USA).md",false,200}};
    scanFake.dirs[dev+"\\Apps\\Salvia360\\roms\\snes"]={
        {"Super Mario World (USA).sfc",false,300}};
    RetroLibraryLoadResult refreshed=loadRetroLibrary(
        scanFake,scanCfg,scanPaths,complement,load.systems,true);
    CHECK(refreshed.scanned&&refreshed.gameCount==5);
    CHECK(refreshed.added==1&&refreshed.removed==0);
    CHECK(refreshed.message.find("+1 novos")!=std::string::npos);
  }
  // Regressao 2026-12-19: so arcade (ZIP) aparecia. rom_directory
  // game:\ (pasta do Salvia), lista com virgulas, .SMD maiusculo,
  // .smc/.nes e extensao fora da tabela tem que listar.
  {
    struct Fake2 : IStateFiles {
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
        auto it=dirs.find(p); if(it==dirs.end()) return false;
        o=it->second; return true; }
    } fake;
    const std::string dev="\\Device\\Harddisk0\\Partition1";
    const std::string base=dev+"\\Apps\\Salvia360";
    fake.f[base+"\\salvia.cfg"]=
        "emulators=arcade,genesis,snes,nes\n";
    fake.f[base+"\\config\\arcade.cfg"]=
        "name=Arcade\nexecutable=mame-2003-plus.xex\n"
        "rom_directory=game:\\roms\\arcade\n";
    fake.f[base+"\\config\\genesis.cfg"]=
        "name=Megadrive\nexecutable=Genesis-Plus-GX.xex\n"
        "rom_directory=game:\\roms\\Genesis\n";
    fake.f[base+"\\config\\snes.cfg"]=
        "name=Super Nintendo\nexecutable=Snes9x.xex\n"
        "rom_directory=\"game:\\roms\\snes\"\n";
    fake.f[base+"\\config\\nes.cfg"]=
        "name=NES\nexecutable=Nestopia.xex\n"
        "rom_directory=roms\\nes\n";
    fake.dirs[base+"\\roms\\arcade"]={
        {"1942.zip",false,100},{"galaga.zip",false,100}};
    fake.dirs[base+"\\roms\\Genesis"]={
        {"Vectorman.SMD",false,100},
        {"Sonic & Knuckles (World).md",false,100},
        {"Jogo Estranho.xyz",false,100},
        {"[BIOS] Mega Drive.bin",false,10},
        {"leiame.txt",false,10}};
    fake.dirs[base+"\\roms\\snes"]={
        {"Super Mario RPG (USA).smc",false,100},
        {"Super Mario RPG BR - V.1.0.ips",false,10}};
    fake.dirs[base+"\\roms\\nes"]={
        {"Super Mario Bros. (World).nes",false,100}};
    Config cfg2; Paths paths2;
    auto load2=loadRetroLibrary(fake,cfg2,paths2,{},{},true);
    CHECK(load2.systemCount==4);
    CHECK(load2.gameCount==7);  // 2 arcade+3 genesis+1 snes+1 nes
    bool vect=false,xyz=false,smrpg=false,smb=false;
    for(const auto& sys:load2.systems)
      for(const auto& g:sys.games){
        if(g.name=="Vectorman") vect=true;
        if(g.name=="Jogo Estranho") xyz=true;
        if(g.name.rfind("Super Mario RPG",0)==0) smrpg=true;
        if(g.name.rfind("Super Mario Bros",0)==0) smb=true;
      }
    CHECK(vect&&xyz&&smrpg&&smb);
  }
  if(failures){ std::printf("%d falhas\n",failures); return 1; }
  std::printf("testes retro OK\n");
  return 0;
}
