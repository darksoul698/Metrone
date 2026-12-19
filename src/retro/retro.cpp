#include "retro/retro.h"
#include "retro/autoboot.h"
#include <algorithm>
#include <cctype>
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
std::string cleanRomTitle(const std::string& fileName){
  std::string s=fileStem(fileName), out;
  for(size_t i=0;i<s.size();){
    char c=s[i];
    if(c=='('||c=='['||c=='{'){
      char close=c=='('?')':(c=='['?']':'}');
      size_t e=s.find(close,i);
      if(e==std::string::npos) break;
      std::string inside=lower(trim(s.substr(i+1,e-i-1)));
      // Disco faz parte do titulo; regiao/revisao/tag, nao.
      if(inside.rfind("disc",0)==0||inside.rfind("disk",0)==0)
        out+=" ("+trim(s.substr(i+1,e-i-1))+")";
      i=e+1;
    } else if(c=='_'){ out+=' '; i++; }
    else { out+=c; i++; }
  }
  std::string clean; bool space=false;
  for(char c:out){
    if(c==' '||c=='\t'){ if(!space&&!clean.empty()) clean+=' ';
      space=true; }
    else { clean+=c; space=false; }
  }
  clean=trim(clean);
  while(!clean.empty()&&(clean.back()=='-'||clean.back()==','))
    clean=trim(clean.substr(0,clean.size()-1));
  return clean.empty()?fileStem(fileName):clean;
}
std::string resolveCorePath(const Config& cfg,const RetroSystem& sys){
  auto it=cfg.retroCores.find(sys.id);
  std::string core=it!=cfg.retroCores.end()?it->second:sys.defaultCore;
  if(core.find('/')!=std::string::npos||
     core.find('\\')!=std::string::npos||
     core.find(':')!=std::string::npos) return core;  // caminho pronto
  return joinPath(joinPath(cfg.retroBase,"cores"),core);
}
std::string retroThumbPath(const Config& cfg,const RetroSystem& sys,
                           const std::string& romFileName,
                           const std::string& kind){
  // libretro-thumbnails troca & * / : < > ? \ | por _ no nome.
  std::string name=fileStem(romFileName);
  for(char& c:name)
    if(std::string("&*/:<>?\\|").find(c)!=std::string::npos) c='_';
  return joinPath(joinPath(joinPath(joinPath(cfg.retroBase,"thumbnails"),
      sys.thumbSystem),"Named_"+kind),name+".png");
}
char retroFallbackInitial(const std::string& title){
  for(char c:title)
    if(std::isalnum((unsigned char)c))
      return (char)std::toupper((unsigned char)c);
  return '?';
}
static bool isJunk(const std::string& name){
  std::string n=lower(name);
  if(n.empty()||n[0]=='.') return true;
  if(n.find("[bios]")!=std::string::npos) return true;
  static const char* junk[]={"txt","png","jpg","jpeg","srm","state",
    "cfg","ini","log","nfo","dat","xml","sav","mem","mcr",
    "msu","pcm","ips","bps","ups","ppf","opt","cht"};  // auxiliares
  std::string e=fileExtension(name);
  for(const char* j:junk) if(e==j) return true;
  return false;
}
static void scanDir(const Config& cfg,const RetroSystem& sys,
                    const std::string& dir,int depth,
                    const DirLister& list,const FileExists& exists,
                    GameList& out,std::set<std::string>& seen){
  std::vector<DirEntry> entries=list(dir);
  std::set<std::string> cueStems;
  for(const auto& e:entries)
    if(!e.isDir&&fileExtension(e.name)=="cue")
      cueStems.insert(lower(fileStem(e.name)));
  for(const auto& e:entries){
    std::string path=joinPath(dir,e.name);
    if(e.isDir){
      if(depth<1&&e.name[0]!='.')
        scanDir(cfg,sys,path,depth+1,list,exists,out,seen);
      continue;
    }
    if(isJunk(e.name)||!retroAccepts(sys,fileExtension(e.name)))
      continue;
    // .bin com .cue do mesmo nome e a trilha, nao um jogo a parte.
    if(fileExtension(e.name)=="bin"&&
       cueStems.count(lower(fileStem(e.name)))) continue;
    if(!seen.insert(lower(path)).second) continue;
    Game g;
    g.name=cleanRomTitle(e.name);
    g.path=path;
    g.platform=Platform::Retro;
    g.systemId=sys.id;
    g.corePath=resolveCorePath(cfg,sys);
    g.sizeBytes=e.sizeBytes;
    g.coverPath=retroThumbPath(cfg,sys,e.name,"Boxarts");
    g.backgroundPath=retroThumbPath(cfg,sys,e.name,"Snaps");
    g.hasCover=exists&&exists(g.coverPath);
    g.hasBackground=exists&&exists(g.backgroundPath);
    if(!g.hasCover) g.coverPath.clear();
    if(!g.hasBackground) g.backgroundPath.clear();
    if(sys.id=="snes") g.msu1=detectMsu1(path,exists);
    out.push_back(g);
  }
}
GameList scanRetroRoms(const Config& cfg,const DirLister& list,
                       const FileExists& exists){
  GameList out;
  if(!cfg.retroEnabled||!list) return out;
  for(const auto& sys:retroSystems()){
    std::set<std::string> seen;
    scanDir(cfg,sys,joinPath(joinPath(cfg.retroBase,"roms"),sys.romFolder),
            0,list,exists,out,seen);
  }
  std::sort(out.begin(),out.end(),[](const Game& a,const Game& b){
    if(a.systemId!=b.systemId) return a.systemId<b.systemId;
    return lower(a.name)<lower(b.name);
  });
  return out;
}
std::vector<RowConfig> retroCollections(const GameList& games){
  std::vector<RowConfig> rows;
  std::set<std::string> present;
  for(const Game& g:games)
    if(g.platform==Platform::Retro) present.insert(g.systemId);
  if(present.empty()) return rows;
  RowConfig all; all.source=RowSource::Collection; all.key="retro";
  all.title="Retrogames"; all.sort=SortMode::Name;
  rows.push_back(all);
  for(const auto& sys:retroSystems()){
    if(!present.count(sys.id)) continue;
    RowConfig r; r.source=RowSource::Collection;
    r.key="retro:"+sys.id; r.title=sys.name; r.sort=SortMode::Name;
    rows.push_back(r);
  }
  return rows;
}
std::string quoteArg(const std::string& arg){
  if(arg.find_first_of(" \t\"") == std::string::npos) return arg;
  std::string out="\"";
  for(char c:arg){ if(c=='"') out+='\\'; out+=c; }
  return out+'"';
}
RetroCommand buildRetroCommand(const Config& cfg,const Game& game,
                               const std::string& configPath){
  RetroCommand cmd;
  cmd.program=cfg.retroArch;
  cmd.args={"-L",game.corePath};
  if(!configPath.empty()){ cmd.args.push_back("--config");
                           cmd.args.push_back(configPath); }
  cmd.args.push_back(game.path);
  cmd.quoted=quoteArg(cmd.program);
  for(const auto& a:cmd.args) cmd.quoted+=" "+quoteArg(a);
  return cmd;
}
std::string serializeReturnMarker(const ReturnMarker& m){
  std::ostringstream o;
  o<<"tela="<<m.screen<<"\ncategoria="<<m.category<<"\nfileira="<<m.row<<"\nfoco="<<m.focus
   <<"\nsistema="<<m.systemId<<"\njogo="<<m.game
   <<"\nrolagem="<<m.scroll<<"\n";
  return o.str();
}
bool parseReturnMarker(const std::string& text,ReturnMarker& out){
  ReturnMarker m; bool any=false;
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){
    size_t eq=line.find('='); if(eq==std::string::npos) continue;
    std::string k=trim(line.substr(0,eq)),v=trim(line.substr(eq+1));
    if(k=="tela"&&!v.empty()){ m.screen=v; any=true; }
    else if(k=="categoria"){ m.category=v; any=true; }
    else if(k=="sistema"){ m.systemId=v; any=true; }
    else if(k=="jogo"){ m.game=v; any=true; }
    else if(k=="fileira"||k=="foco"||k=="rolagem"){
      try{ int n=std::stoi(v);
        if(k=="fileira") m.row=n<0?0:n;
        else if(k=="foco") m.focus=n<0?0:n;
        else m.scroll=n<0?0:n;
        any=true;
      }catch(...){}
    }
  }
  if(any) out=m;
  return any;
}
} // namespace metrone
