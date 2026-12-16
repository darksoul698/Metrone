#include "data/catalog.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
namespace metrone {
GameList sortGames(GameList g,SortMode m){
  std::sort(g.begin(),g.end(),[m](const Game& a,const Game& b){
    switch(m){
      case SortMode::Recent: return a.lastPlayedRank<b.lastPlayedRank;
      case SortMode::MostPlayed: return a.playCount>b.playCount;
      case SortMode::Size: return a.sizeBytes>b.sizeBytes;
      case SortMode::Platform:
        if(a.platform!=b.platform) return a.platform<b.platform;
        return a.name<b.name;
      case SortMode::Name: default: return a.name<b.name;
    }});
  return g;
}
GameList selectRow(const GameList& all,const RowConfig& cfg){
  GameList out;
  for(const Game& g:all){
    bool keep=false;
    switch(cfg.source){
      case RowSource::Recent: keep=g.lastPlayedRank>0&&!g.hidden; break;
      case RowSource::Favorites: keep=g.favorite&&!g.hidden; break;
      case RowSource::MostPlayed: keep=g.playCount>0&&!g.hidden; break;
      case RowSource::Hidden: keep=g.hidden; break;
      case RowSource::All: case RowSource::Added: keep=!g.hidden; break;
      case RowSource::Platform:
        keep=!g.hidden&&cfg.key==std::to_string((int)g.platform); break;
      case RowSource::Collection:
        // "retro[:<sistema>]" ou id numerico de colecoes.txt.
        if(cfg.key=="retro"||cfg.key.rfind("retro:",0)==0)
          keep=!g.hidden&&g.platform==Platform::Retro&&
               (cfg.key=="retro"||cfg.key=="retro:"+g.systemId);
        else {
          int id=std::atoi(cfg.key.c_str());
          keep=(id==999||!g.hidden)&&
               std::find(g.collectionIds.begin(),
                         g.collectionIds.end(),id)!=
                   g.collectionIds.end();
        }
        break;
      default: keep=!g.hidden; break; // categoria/pasta: M3
    }
    if(keep) out.push_back(g);
  }
  out=sortGames(out,cfg.sort);
  if(cfg.limit>0&&(int)out.size()>cfg.limit) out.resize(cfg.limit);
  return out;
}
GameList fakeCatalog(){
  GameList g; const char* names[]={"Halo 3","Forza Motorsport 4","Gears of War 3",
    "Red Dead Redemption","Fable II","Alan Wake","Crackdown","Viva Pinata",
    "Geometry Wars","Limbo","Fez","Castle Crashers"};
  for(int i=0;i<12;i++){ Game x; x.titleId=0x4D530000+i; x.name=names[i];
    x.lastPlayedRank=i+1; x.playCount=12-i; x.favorite=(i%3==0);
    x.platform=i<8?Platform::Xbox360:Platform::Xbla;
    x.hasCover=true; x.hasBackground=true; g.push_back(x); }
  return g;
}
static std::string lower(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
GameList searchGames(const GameList& all,const std::string& query){
  GameList out; std::string q=lower(query);
  if(q.empty()) return out;
  for(const Game& g:all)
    if(!g.hidden&&lower(g.name).find(q)!=std::string::npos)
      out.push_back(g);
  return sortGames(out,SortMode::Name);
}
} // namespace metrone
