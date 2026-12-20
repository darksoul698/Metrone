#include "retro/library_scan.h"
#include <cstdlib>
#include <sstream>
#include "retro/retro.h"
// Indice da biblioteca (cache\biblioteca-index.txt): abertura
// rapida sem revarrer as pastas. Extraido de library_scan.cpp
// em 2026-12-19 (regra das 600 linhas).
namespace metrone {
static std::string trim(const std::string& s){
  size_t a=0,b=s.size();
  while(a<b&&(s[a]==' '||s[a]=='\t'||s[a]=='\r')) a++;
  while(b>a&&(s[b-1]==' '||s[b-1]=='\t'||s[b-1]=='\r')) b--;
  return s.substr(a,b-a);
}
static std::string field(std::string s){
  for(char& c:s) if(c=='|'||c=='\n'||c=='\r') c=' ';
  return s;
}
std::string serializeRetroLibraryIndex(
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
std::vector<RetroTabSystem> parseRetroLibraryIndex(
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
} // namespace metrone
