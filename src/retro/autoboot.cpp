#include "retro/autoboot.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>
namespace metrone {
static std::string trim(const std::string& s){
  size_t a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");
  return a==std::string::npos?"":s.substr(a,b-a+1);
}
static std::string lower(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
static bool toInt(const std::string& s,int& out){
  if(s.empty()) return false; char* e=nullptr;
  long v=std::strtol(s.c_str(),&e,0); if(e==s.c_str()) return false;
  out=(int)v; return true;
}
static std::map<std::string,std::string> parseKv(
    const std::string& text){
  std::map<std::string,std::string> kv;
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){
    line=trim(line);
    if(line.empty()||line[0]=='#'||line[0]=='[') continue;
    size_t eq=line.find('='); if(eq==std::string::npos) continue;
    kv[lower(trim(line.substr(0,eq)))]=trim(line.substr(eq+1));
  }
  return kv;
}
const char* shaderName(ShaderMode m){
  switch(m){
    case ShaderMode::PixelPuro: return "Pixel Puro";
    case ShaderMode::Integer: return "Integer Scaling";
    case ShaderMode::Upscale5xBR: return "Upscale 5xBR";
    case ShaderMode::XBR: return "Upscale xBR";
    case ShaderMode::HQ: return "Upscale HQ2x-4x";
    case ShaderMode::CrtLottes: return "CRT-Lottes";
    case ShaderMode::CrtEasyMode: return "CRT-EasyMode";
    case ShaderMode::Scanlines: return "Scanlines";
    case ShaderMode::Lcd3x: return "LCD3x";
  } return "Integer Scaling";
}
const char* aspectName(AspectMode m){
  switch(m){
    case AspectMode::Original43: return "4:3 original";
    case AspectMode::Wide169: return "16:9 real";
    case AspectMode::Esticar: return "Esticar";
  } return "4:3 original";
}
const char* controlName(ControlProfile c){
  switch(c){
    case ControlProfile::Padrao: return "Controle padrao";
    case ControlProfile::GunCon: return "GunCon";
    case ControlProfile::Zapper: return "Zapper";
    case ControlProfile::SuperScope: return "Super Scope";
    case ControlProfile::LightPhaser: return "Light Phaser";
    case ControlProfile::MouseUsb: return "Mouse USB (hidmouse)";
  } return "Controle padrao";
}
const char* patchModeName(PatchMode m){
  switch(m){
    case PatchMode::Auto: return "Automatico";
    case PatchMode::SoftpatchRam: return "Softpatch em RAM";
    case PatchMode::AplicadorDash: return "Aplicador da dash";
    case PatchMode::Desligado: return "Desligado";
  } return "Automatico";
}
bool systemHasLightgun(const std::string& s){
  return s=="nes"||s=="snes"||s=="genesis"||s=="sms"||s=="ps1";
}
RetroGameOptions defaultRetroOptions(const std::string& systemId){
  RetroGameOptions o;
  if(systemId=="gb"||systemId=="gba") o.shader=ShaderMode::Lcd3x;
  else if(systemId=="arcade"||systemId=="neogeo")
    o.shader=ShaderMode::CrtEasyMode;
  else if(systemId=="ps1"||systemId=="n64")
    o.shader=ShaderMode::Upscale5xBR;
  return sanitizeRetroOptions(systemId,o);
}
RetroGameOptions sanitizeRetroOptions(const std::string& s,
                                      RetroGameOptions o){
  if(s!="genesis"){ o.wideColumns=0;
    if(o.aspect==AspectMode::Wide169&&s!="ps1"&&s!="n64")
      o.aspect=AspectMode::Original43; }
  o.wideColumns=std::max(-32,std::min(64,o.wideColumns));
  if(s!="ps1"&&s!="n64"){ o.overclockPercent=100; o.fastBoot=false; }
  o.overclockPercent=std::max(50,std::min(300,o.overclockPercent));
  if(s!="snes") o.msu1=false;
  if(!systemHasLightgun(s)&&o.control!=ControlProfile::MouseUsb)
    o.control=ControlProfile::Padrao;
  return o;
}
bool patchBadgePtBr(std::uint32_t romCrc32,
                    const RetroGameOptions& o){
  return o.patchMode!=PatchMode::Desligado&&!o.patchPath.empty()&&
         romCrc32!=0&&o.patchBaseCrc32==romCrc32&&
         lower(o.patchLanguage).rfind("pt",0)==0;
}
std::vector<std::string> retroBadges(const Game& game,
                                     std::uint32_t romCrc32,
                                     const RetroGameOptions& o){
  std::vector<std::string> b;
  if(patchBadgePtBr(romCrc32,o)) b.push_back("[PT-BR Disponivel]");
  if(game.msu1||o.msu1) b.push_back("[MSU-1]");
  return b;
}
bool detectMsu1(const std::string& romPath,const FileExists& exists){
  if(!exists) return false;
  size_t slash=romPath.find_last_of("/\\");
  std::string dir=slash==std::string::npos?"":romPath.substr(0,slash);
  std::string stem=fileStem(romPath);
  auto at=[&](const std::string& name){
    return exists(dir.empty()?name:joinPath(dir,name)); };
  return at(stem+".msu")&&(at(stem+".pcm")||at(stem+"-1.pcm")||
                           at(stem+"-0.pcm"));
}
bool isRetroAuxFile(const std::string& fileName){
  std::string e=fileExtension(fileName);
  static const char* aux[]={"msu","pcm","ips","bps","ups","ppf","opt",
                            "cht","srm","state","sav"};
  for(const char* a:aux) if(e==a) return true;
  return false;
}
std::string resolveRunnerPath(const Config& cfg,
                              const std::string& systemId){
  std::string name;
  auto it=cfg.retroRunners.find(systemId);
  if(it!=cfg.retroRunners.end()) name=it->second;
  else if(!cfg.retroRunner.empty()) name=cfg.retroRunner;
  else {
    // .xex do core dentro da pasta do Salvia (pacote dele):
    // tabela completa em systems.cpp (todas as pastas dele).
    const RetroSystem* rs=findRetroSystem(systemId);
    name=rs?rs->defaultCore:"default.xex";
  }
  if(name.find('/')!=std::string::npos||
     name.find('\\')!=std::string::npos||
     name.find(':')!=std::string::npos) return name;
  return joinPath(cfg.retroCoresDir,name);
}
std::string autobootPath(const Config& cfg){
  return joinPath(cfg.retroCoresDir,"autoboot.ini");
}

namespace {
struct DevMap { const char* alias; const char* root; };
const DevMap kDevs[]={
  {"Hdd","\\Device\\Harddisk0\\Partition1"},
  {"Usb0","\\Device\\Mass0"},{"Usb1","\\Device\\Mass1"},
  {"Usb2","\\Device\\Mass2"}};
int devIndex(const std::string& name){
  static const char* names[][4]={
    {"Hdd1","Hdd","hdd","Harddisk0"},
    {"Usb0","usb","usb0","Mass0"},
    {"Usb1","usb1","Mass1",nullptr},
    {"Usb2","usb2","Mass2",nullptr}};
  for(int i=0;i<4;i++) for(int j=0;j<4&&names[i][j];j++)
    if(lower(name)==lower(names[i][j])) return i;
  return -1;
}
std::string stripSep(std::string s){
  size_t a=s.find_first_not_of("/\\");
  s=a==std::string::npos?"":s.substr(a);
  for(char& c:s) if(c=='/') c='\\';  // kernel: so barra invertida
  return s;
}
} // namespace
std::string auroraAliasToDevicePath(const std::string& path){
  size_t colon=path.find(':');
  if(colon!=std::string::npos&&colon>0){
    int i=devIndex(path.substr(0,colon));
    if(i>=0) return std::string(kDevs[i].root)+"\\"+
                    stripSep(path.substr(colon+1));
    return path;
  }
  return path;  // ja device path ou relativo
}
std::string devicePathToAuroraAlias(const std::string& path){
  // Normaliza alias de entrada: Hdd1: (Aurora) -> Hdd: (Salvia
  // monta Hdd:/Usb0:/Usb1:/Usb2:, Launcher::initDrives; Hdd1:
  // nao abre la dentro -- bug "nao descompactou" 2026-12-19).
  size_t colon=path.find(':');
  if(colon!=std::string::npos&&colon>0){
    int i=devIndex(path.substr(0,colon));
    if(i>=0) return std::string(kDevs[i].alias)+":\\"+
                    stripSep(path.substr(colon+1));
  }
  for(const DevMap& d:kDevs){
    std::string root=d.root;
    if(lower(path).rfind(lower(root),0)==0)
      return std::string(d.alias)+":\\"+stripSep(path.substr(root.size()));
  }
  return path;
}
std::vector<std::string> devicePathCandidates(const std::string& path){
  std::string dev=auroraAliasToDevicePath(path);
  // acha dispositivo e resto a partir da forma device
  for(int i=0;i<4;i++){
    std::string root=kDevs[i].root;
    if(lower(dev).rfind(lower(root),0)==0){
      std::string rest=stripSep(dev.substr(root.size()));
      std::vector<std::string> out{dev};
      for(int j=0;j<4;j++) if(j!=i)
        out.push_back(std::string(kDevs[j].root)+"\\"+rest);
      return out;
    }
  }
  return {path};
}
std::string resolveDevicePath(const std::string& path,
                              const FileExists& exists){
  if(!exists) return path;
  for(const std::string& c:devicePathCandidates(path))
    if(exists(c)) return c;
  return auroraAliasToDevicePath(path);
}
static void writeOptions(std::ostringstream& o,
                         const RetroGameOptions& x){
  o<<"shader="<<(int)x.shader<<"\nproporcao="<<(int)x.aspect
   <<"\ncolunas_wide="<<x.wideColumns
   <<"\noverclock="<<x.overclockPercent
   <<"\nfastboot="<<(x.fastBoot?1:0)
   <<"\npatch="<<x.patchPath<<"\npatch_crc32=";
  char buf[16]; std::snprintf(buf,sizeof buf,"%08X",x.patchBaseCrc32);
  o<<buf<<"\npatch_idioma="<<x.patchLanguage
   <<"\npatch_modo="<<(int)x.patchMode
   <<"\ncontrole="<<(int)x.control
   <<"\nmsu1="<<(x.msu1?1:0)<<"\nra="<<(x.raEnabled?1:0)<<"\n";
}
static void readOptions(const std::map<std::string,std::string>& kv,
                        RetroGameOptions& x){
  int n;
  auto get=[&](const char* k,std::string& v){
    auto it=kv.find(k); if(it!=kv.end()) v=it->second; };
  auto getInt=[&](const char* k,int& v){
    auto it=kv.find(k); if(it!=kv.end()&&toInt(it->second,n)) v=n; };
  int v;
  v=(int)x.shader; getInt("shader",v);
  if(v>=0&&v<=8) x.shader=(ShaderMode)v;
  v=(int)x.aspect; getInt("proporcao",v);
  if(v>=0&&v<=2) x.aspect=(AspectMode)v;
  getInt("colunas_wide",x.wideColumns);
  getInt("overclock",x.overclockPercent);
  v=x.fastBoot?1:0; getInt("fastboot",v); x.fastBoot=v!=0;
  get("patch",x.patchPath);
  std::string crc; get("patch_crc32",crc);
  if(!crc.empty()) x.patchBaseCrc32=
      (std::uint32_t)std::strtoul(crc.c_str(),nullptr,16);
  get("patch_idioma",x.patchLanguage);
  v=(int)x.patchMode; getInt("patch_modo",v);
  if(v>=0&&v<=3) x.patchMode=(PatchMode)v;
  v=(int)x.control; getInt("controle",v);
  if(v>=0&&v<=5) x.control=(ControlProfile)v;
  v=x.msu1?1:0; getInt("msu1",v); x.msu1=v!=0;
  v=x.raEnabled?1:0; getInt("ra",v); x.raEnabled=v!=0;
}
std::string serializeAutoboot(const Autoboot& a){
  std::ostringstream o;
  o<<"# Metrone autoboot: contrato dash -> runner Salvia.\n"
   <<"# Apagar este arquivo volta o runner ao menu normal.\n"
   <<"versao="<<a.version<<"\nrom="<<a.rom
   <<"\nsistema="<<a.systemId<<"\nrunner="<<a.runner
   <<"\nretorno="<<a.returnPath
   <<"\natalho_opcoes="<<a.shortcutOptions
   <<"\natalho_sair="<<a.shortcutExit<<"\n";
  writeOptions(o,a.options);
  return o.str();
}
bool parseAutoboot(const std::string& text,Autoboot& out){
  auto kv=parseKv(text);
  if(kv.find("rom")==kv.end()||kv["rom"].empty()) return false;
  Autoboot a; int n;
  if(kv.count("versao")&&toInt(kv["versao"],n)) a.version=n;
  a.rom=kv["rom"]; a.systemId=kv["sistema"]; a.runner=kv["runner"];
  a.returnPath=kv["retorno"];
  if(kv.count("atalho_opcoes")&&!kv["atalho_opcoes"].empty())
    a.shortcutOptions=kv["atalho_opcoes"];
  if(kv.count("atalho_sair")&&!kv["atalho_sair"].empty())
    a.shortcutExit=kv["atalho_sair"];
  readOptions(kv,a.options);
  a.options=sanitizeRetroOptions(a.systemId,a.options);
  out=a; return true;
}
std::string serializeRetroCache(const RetroOptionsCache& cache){
  std::ostringstream o;
  o<<"# Metrone retro.cache: opcoes do Modal Y por ROM.\n";
  for(const auto& kv:cache){
    o<<"[rom:"<<kv.first<<"]\n";
    writeOptions(o,kv.second);
  }
  return o.str();
}
RetroOptionsCache parseRetroCache(const std::string& text){
  RetroOptionsCache cache;
  std::string current, block;
  auto flush=[&](){
    if(current.empty()) return;
    RetroGameOptions o;
    readOptions(parseKv(block),o);
    cache[current]=o; block.clear();
  };
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){
    std::string t=trim(line);
    if(t.rfind("[rom:",0)==0&&!t.empty()&&t.back()==']'){
      flush(); current=t.substr(5,t.size()-6);
    } else if(!current.empty()) block+=line+"\n";
  }
  flush();
  return cache;
}
std::string salviaCfgLines(const RetroGameOptions& o,
                           const std::string& systemId){
  RetroGameOptions x=sanitizeRetroOptions(systemId,o);
  std::ostringstream s;
  s<<"shaderMode="<<(int)x.shader<<"\n"
   <<"aspectMode="<<(int)x.aspect<<"\n"
   <<"controlProfile="<<(int)x.control<<"\n"
   <<"enableAchievements="<<(x.raEnabled?"yes":"no")<<"\n";
  return s.str();
}
std::string coreOptLines(const RetroGameOptions& o,
                         const std::string& systemId){
  RetroGameOptions x=sanitizeRetroOptions(systemId,o);
  std::ostringstream s;
  // Chaves no estilo core option; conferir nome/indice no .opt real
  // do core antes de confiar (o arquivo comenta os valores).
  if(systemId=="genesis")
    s<<"genesis_plus_gx_wide="<<(x.aspect==AspectMode::Wide169?1:0)
     <<"\ngenesis_plus_gx_wide_columns="<<x.wideColumns<<"\n";
  if(systemId=="ps1"||systemId=="n64")
    s<<"overclock_percent="<<x.overclockPercent
     <<"\nfast_boot="<<(x.fastBoot?1:0)
     <<"\nwidescreen_hack="<<(x.aspect==AspectMode::Wide169?1:0)<<"\n";
  if(systemId=="snes"&&x.msu1) s<<"msu1=1\n";
  return s.str();
}
std::string mergeCfgLines(const std::string& existing,
                          const std::string& lines){
  // Chave casa sem caixa, mas sai com a grafia da linha nova
  // (shaderMode nao vira shadermode no .cfg do Salvia).
  std::map<std::string,std::pair<std::string,std::string>> fresh;
  { std::stringstream fs(lines); std::string line;
    while(std::getline(fs,line)){
      std::string t=trim(line); size_t eq=t.find('=');
      if(eq==std::string::npos) continue;
      std::string k=trim(t.substr(0,eq));
      fresh[lower(k)]={k,trim(t.substr(eq+1))};
    } }
  std::ostringstream o; std::set<std::string> done;
  std::stringstream ss(existing); std::string line;
  while(std::getline(ss,line)){
    std::string t=trim(line);
    size_t eq=t.find('=');
    std::string k=eq==std::string::npos?"":lower(trim(t.substr(0,eq)));
    auto it=fresh.find(k);
    if(it!=fresh.end()){
      if(done.insert(k).second)
        o<<it->second.first<<"="<<it->second.second<<"\n";
    } else o<<line<<"\n";
  }
  for(const auto& kv:fresh)
    if(!done.count(kv.first))
      o<<kv.second.first<<"="<<kv.second.second<<"\n";
  return o.str();
}
std::string maskSecret(const std::string& secret){
  if(secret.empty()) return "(vazio)";
  return "********";
}
std::string raCfgLines(const std::string& user,
                       const std::string& token,bool enabled){
  std::ostringstream o;
  o<<"enableAchievements="<<(enabled?"yes":"no")<<"\n";
  if(enabled&&!user.empty()) o<<"ra_usuario="<<user<<"\n";
  if(enabled&&!token.empty()) o<<"ra_token="<<token<<"\n";
  return o.str();
}
RetroLaunchPlan buildRetroLaunchPlan(const Config& cfg,
    const Game& game,const RetroGameOptions& options,
    const ReturnMarker& marker,const FileExists& exists,
    const std::string& runnerOverride){
  RetroLaunchPlan p;
  p.useAutoboot=cfg.retroAutoboot;
  // Runner: executable= do cfg do Salvia primeiro (bug SNES
  // 2026-12-19: direto no Salvia abria, pelo Metrone dava erro
  // de ROM -- lancavamos o core da tabela, nao o configurado).
  // Candidato inexistente cai p/ tabela/alternativo conhecido.
  std::vector<std::string> runnerCands;
  auto addRunner=[&](const std::string& name){
    if(name.empty()) return;
    std::string full=(name.find('/')!=std::string::npos||
        name.find('\\')!=std::string::npos||
        name.find(':')!=std::string::npos)
        ?name:joinPath(cfg.retroCoresDir,name);
    if(std::find(runnerCands.begin(),runnerCands.end(),full)==
       runnerCands.end()) runnerCands.push_back(full);
  };
  // Prioridade provada: core da tabela primeiro (Vectorman
  // abriu assim); cfg do Salvia primeiro SO no SNES, onde a
  // tabela divergia do configurado. Cfg casado errado p/ outro
  // sistema nao pode trocar o core que funcionava.
  if(game.systemId=="snes") addRunner(runnerOverride);
  addRunner(resolveRunnerPath(cfg,game.systemId));
  addRunner(runnerOverride);
  if(game.systemId=="snes"){
    addRunner("Snes9x2010.xex");
    addRunner("Snes9x.xex");
  }
  p.runnerPath=resolveDevicePath(runnerCands[0],exists);
  if(exists)
    for(const std::string& cand:runnerCands){
      std::string dev=resolveDevicePath(cand,exists);
      if(exists(dev)){ p.runnerPath=dev; break; }
    }
  std::string romPath=resolveDevicePath(game.path,exists);
  // autoboot.ini ao lado do runner ENCONTRADO, nao do configurado.
  size_t slash=p.runnerPath.find_last_of("/\\");
  p.autobootFile=slash==std::string::npos?autobootPath(cfg)
      :p.runnerPath.substr(0,slash)+
        (p.runnerPath[slash]=='/'?"/autoboot.ini":"\\autoboot.ini");
  p.launchData=devicePathToAuroraAlias(romPath);
  p.returnMarkerText=serializeReturnMarker(marker);
  Autoboot a;
  a.rom=devicePathToAuroraAlias(romPath);
  a.systemId=game.systemId;
  a.runner=devicePathToAuroraAlias(p.runnerPath);
  a.returnPath=cfg.retroReturn;
  a.shortcutOptions=cfg.retroShortcutOptions;
  a.shortcutExit=cfg.retroShortcutExit;
  a.options=sanitizeRetroOptions(game.systemId,options);
  if(game.msu1) a.options.msu1=true;
  p.autobootText=serializeAutoboot(a);
  // .cfg do Salvia: shader/controle/RA espelhados antes do boot.
  // Credencial so entra se o dono configurou; nunca vai p/ log.
  p.salviaCfgFile=resolveDevicePath(cfg.retroSalviaCfg,exists);
  p.salviaCfgText=salviaCfgLines(a.options,game.systemId)+
      raCfgLines(cfg.raUser,cfg.raToken,a.options.raEnabled);
  return p;
}
bool writeRetroLaunchPlan(IStateFiles& files,
                          const RetroLaunchPlan& plan,
                          const std::string& returnMarkerFile){
  // Fail-open: cada escrita e independente e logada; falha de
  // autoboot/salvia.cfg/retorno NUNCA impede o lancamento pela
  // launch data (regressao 2026-12-20).
  bool ok=true;
  if(plan.useAutoboot&&
     !files.writeText(plan.autobootFile,plan.autobootText)){
    std::printf("metrone: autoboot nao gravou %s\n",
                plan.autobootFile.c_str()); ok=false;
  }
  if(!returnMarkerFile.empty()&&
     !files.writeText(returnMarkerFile,plan.returnMarkerText)){
    std::printf("metrone: retorno nao gravou %s\n",
                returnMarkerFile.c_str()); ok=false;
  }
  if(!plan.salviaCfgFile.empty()&&!plan.salviaCfgText.empty()){
    std::string existing;
    files.readText(plan.salviaCfgFile,existing);
    if(!files.writeText(plan.salviaCfgFile,
                        mergeCfgLines(existing,plan.salviaCfgText))){
      std::printf("metrone: salvia.cfg nao gravou %s\n",
                  plan.salviaCfgFile.c_str()); ok=false;
    }
  }
  return ok;
}
std::vector<RetroModalField> retroModalFields(
    const std::string& systemId,const RetroGameOptions& o,
    const std::vector<std::string>& badges){
  std::vector<RetroModalField> f;
  for(const auto& b:badges) f.push_back({"selo","Selo",b});
  f.push_back({"shader","Estilo visual",shaderName(o.shader)});
  f.push_back({"proporcao","Proporcao",aspectName(o.aspect)});
  if(systemId=="genesis")
    f.push_back({"colunas","Colunas extras 16:9",
                 std::to_string(o.wideColumns)});
  if(systemId=="ps1"||systemId=="n64"){
    f.push_back({"overclock","Overclock CPU",
                 std::to_string(o.overclockPercent)+"%"});
    f.push_back({"fastboot","Fast boot",o.fastBoot?"Ligado":"Desligado"});
  }
  f.push_back({"patch","Traducao/patch",
               o.patchPath.empty()?"Nenhum":o.patchLanguage});
  f.push_back({"patch_modo","Modo do patch",patchModeName(o.patchMode)});
  f.push_back({"controle","Perfil de controle",controlName(o.control)});
  if(systemId=="snes")
    f.push_back({"msu1","MSU-1 (audio CD)",
                 o.msu1?"Detectado":"Nao detectado"});
  f.push_back({"ra","RetroAchievements",
               o.raEnabled?"Ligado":"Desligado"});
  f.push_back({"jogar","Jogar","A confirma"});
  return f;
}
template<typename E>
static E cycle(E v,int dir,int count){
  int n=((int)v+dir)%count; if(n<0) n+=count;
  return (E)n;
}
void retroModalAdjust(const std::string& systemId,
                      RetroGameOptions& o,const std::string& fieldId,
                      int dir){
  if(dir==0) return;
  dir=dir>0?1:-1;
  if(fieldId=="shader") o.shader=cycle(o.shader,dir,9);
  else if(fieldId=="proporcao") o.aspect=cycle(o.aspect,dir,3);
  else if(fieldId=="colunas") o.wideColumns+=dir*2;
  else if(fieldId=="overclock") o.overclockPercent+=dir*10;
  else if(fieldId=="fastboot") o.fastBoot=!o.fastBoot;
  else if(fieldId=="patch_modo") o.patchMode=cycle(o.patchMode,dir,4);
  else if(fieldId=="controle") o.control=cycle(o.control,dir,6);
  else if(fieldId=="ra") o.raEnabled=!o.raEnabled;
  o=sanitizeRetroOptions(systemId,o);
}
} // namespace metrone
