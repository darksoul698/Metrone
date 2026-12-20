#include "net/libretro.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <ctime>
#include "net/http.h"
#include "retro/retro_tab.h"
#include "retro/systems.h"
namespace metrone {
static std::string lower(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
static std::string trim(const std::string& s){
  size_t a=0,b=s.size();
  while(a<b&&std::isspace((unsigned char)s[a])) a++;
  while(b>a&&std::isspace((unsigned char)s[b-1])) b--;
  return s.substr(a,b-a);
}
static std::string cleanTitle(const std::string& s){
  size_t p=s.find_first_of("([");
  return trim(p==std::string::npos?s:s.substr(0,p));
}
static void addUnique(std::vector<std::string>& v,
                      const std::string& s){
  if(!s.empty()&&std::find(v.begin(),v.end(),s)==v.end())
    v.push_back(s);
}
std::vector<std::string> libretroNameCandidates(
    const std::string& gameName,const std::string& romPath){
  std::vector<std::string> out;
  std::string stem=fileStem(romPath);
  // libretro-thumbnails troca &*/:<>?\| por _ no nome do arquivo.
  auto fix=[](std::string s){
    for(char& c:s)
      if(std::string("&*/:<>?\\|").find(c)!=std::string::npos)
        c='_';
    return trim(s);
  };
  addUnique(out,fix(stem));
  addUnique(out,fix(gameName));
  std::string base=cleanTitle(gameName.empty()?stem:gameName);
  static const char* regions[]={"(Brazil)","(USA)","(Europe)",
      "(USA, Europe)","(World)","(Japan)","(USA, Brazil)"};
  for(const char* r:regions) addUnique(out,fix(base+" "+r));
  addUnique(out,fix(base));
  return out;
}
std::vector<std::string> libretroNameCandidates(
    const std::string& gameName,const std::string& romPath,
    const std::string& canonical){
  // Baixar pelo nome nao exige CRC (dono 2026-12-19): variantes
  // do nome do arquivo sempre vem primeiro; o canonico do DAT,
  // quando o CRC casa, entra so como sugestao extra no fim.
  std::vector<std::string> out=
      libretroNameCandidates(gameName,romPath);
  if(!canonical.empty()) addUnique(out,canonical);
  return out;
}
static std::string repoName(const std::string& thumbSystem){
  std::string r=thumbSystem;
  for(char& c:r) if(c==' ') c='_';
  return r;
}
std::vector<std::string> libretroThumbUrls(
    const std::string& thumbSystem,const std::string& kind,
    const std::vector<std::string>& names){
  std::vector<std::string> out;
  for(const std::string& n:names){
    out.push_back(
        "https://raw.githubusercontent.com/libretro-thumbnails/"+
        repoName(thumbSystem)+"/master/"+kind+"/"+
        percentEncode(n)+".png");
    out.push_back("https://thumbnails.libretro.com/"+
        percentEncode(thumbSystem)+"/"+kind+"/"+
        percentEncode(n)+".png");
  }
  return out;
}
std::string libretroDatUrl(const std::string& kind,
                           const std::string& thumbSystem){
  return "https://raw.githubusercontent.com/libretro/"
         "libretro-database/master/metadat/"+kind+"/"+
         percentEncode(thumbSystem)+".dat";
}
std::string parseDatField(const std::string& dat,
                          const std::string& field,
                          const std::vector<std::string>& names){
  std::string best; int bestScore=-1;
  size_t pos=0;
  while(true){
    size_t g=dat.find("game (",pos);
    if(g==std::string::npos) break;
    size_t end=dat.find("\n)",g);
    if(end==std::string::npos) break;
    std::string block=dat.substr(g,end-g);
    pos=end+2;
    auto quoted=[&](const std::string& key)->std::string{
      size_t k=block.find(key+" \"");
      if(k==std::string::npos) return "";
      size_t a=k+key.size()+2;
      size_t b=block.find('"',a);
      return b==std::string::npos?"":block.substr(a,b-a);
    };
    std::string comment=quoted("comment");
    if(comment.empty()) comment=quoted("name");
    std::string value=quoted(field);
    if(comment.empty()||value.empty()) continue;
    int score=-1;
    for(size_t i=0;i<names.size();i++)
      if(lower(comment)==lower(names[i]))
        score=100-(int)i;
    if(score<0&&!names.empty()&&
       lower(cleanTitle(comment))==lower(cleanTitle(names[0])))
      score=10;
    if(score<0) continue;
    std::string lc=lower(comment);
    if(lc.find("(beta")!=std::string::npos||
       lc.find("(proto")!=std::string::npos||
       lc.find("(demo")!=std::string::npos) score-=50;
    if(score>bestScore){ bestScore=score; best=value; }
  }
  return best;
}
static bool isPng(const std::vector<std::uint8_t>& d){
  static const std::uint8_t sig[8]={0x89,'P','N','G',13,10,26,10};
  return d.size()>8&&std::equal(sig,sig+8,d.begin());
}
static std::string hexId(std::uint32_t id){
  char b[16]; std::snprintf(b,sizeof b,"%08X",id); return b;
}
LibretroArtResult downloadLibretroArt(
    IHttpClient& http,IStateFiles& files,const Paths& paths,
    const Game& game,
    const std::function<void(const std::string&)>& progress){
  LibretroArtResult r;
  auto artStart=std::chrono::steady_clock::now();
  auto elapsed=[&]{ return std::chrono::duration_cast<
      std::chrono::milliseconds>(
      std::chrono::steady_clock::now()-artStart).count(); };
  auto say=[&](const std::string& s){
    std::printf("metrone: libretro %s\n",s.c_str());
    if(progress) progress(s);
  };
  const RetroSystem* sys=findRetroSystem(game.systemId);
  if(!sys||sys->thumbSystem.empty()){
    r.message="sem sistema libretro p/ "+game.systemId;
    return r;
  }
  std::uint32_t tid=game.titleId?game.titleId
      :retroTitleId(game.systemId,game.name);
  std::string id=hexId(tid);
  r.coverPath=paths.join("capas\\"+id+".png");
  r.backgroundPath=paths.join("fundos\\"+id+".png");
  std::string descPath=paths.join("cache\\"+id+".txt");
  files.ensureDir(paths.coversDir());
  files.ensureDir(paths.backgroundsDir());
  files.ensureDir(paths.cacheDir());
  std::vector<std::string> names=
      libretroNameCandidates(game.name,game.path);
  int attemptsTotal=0;  // orcamento global, nao por tipo
  auto fetchPng=[&](const std::string& kind,
                    const std::string& dest)->bool{
    std::string have;
    if(files.exists(dest)&&files.readText(dest,have)&&
       have.size()>8&&
       isPng(std::vector<std::uint8_t>(have.begin(),have.end())))
      return true;  // cache: uma vez por jogo
    int attempt=0;
    for(const std::string& url:
          libretroThumbUrls(sys->thumbSystem,kind,names)){
      if(++attempt>4||++attemptsTotal>8||elapsed()>12000) break;
      say("buscando "+kind+" ("+std::to_string(attempt)+")...");
      std::vector<std::uint8_t> body;
      std::size_t shown=0;
      auto prog=[&](std::size_t got,std::size_t){
        if(got-shown>=64u<<10){ shown=got;
          say("baixando ("+std::to_string(got>>10)+" KB)..."); }
      };
      if(!http.get(url,body,prog,3u<<20,4)) continue;
      if(isPng(body)){
        if(files.writeText(dest,
              std::string(body.begin(),body.end()))){
          say(kind+" baixado: "+url);
          return true;
        }
        return false;
      }
      // Symlink do repo servido como texto (caminho relativo):
      // segue uma vez dentro do mesmo repo/tipo.
      std::string target=trim(
          std::string(body.begin(),body.end()));
      if(target.size()<200&&
         target.find(".png")!=std::string::npos&&
         target.find("://")==std::string::npos){
        std::string base=url.substr(0,url.rfind('/')+1);
        std::vector<std::uint8_t> body2;
        if(elapsed()<=12000&&http.get(
            base+percentEncode(target),body2,nullptr,
            3u<<20,4)&&isPng(body2))
          return files.writeText(dest,
              std::string(body2.begin(),body2.end()));
      }
    }
    return false;
  };
  say("baixando capa de "+game.name+"...");
  bool cover=fetchPng("Named_Boxarts",r.coverPath);
  if(!cover) cover=fetchPng("Named_Titles",r.coverPath);
  say("baixando fundo de "+game.name+"...");
  bool bg=fetchPng("Named_Snaps",r.backgroundPath);
  if(!bg) bg=fetchPng("Named_Titles",r.backgroundPath);
  if(!bg) r.backgroundPath.clear();
  // Descricao: cache local; senao DATs metadat (cacheados por
  // sistema em cache/dat/, ~1 MB no total, uma vez por sistema).
  std::string desc;
  if(files.exists(descPath)) files.readText(descPath,desc);
  if(desc.empty()){
    say("baixando descricao de "+game.name+"...");
    files.ensureDir(paths.join("cache\\dat"));
    std::string dev,pub,year,genre;
    struct Kind{const char* kind;std::string* out;};
    for(Kind k:std::vector<Kind>{{"developer",&dev},
        {"publisher",&pub},{"releaseyear",&year},
        {"genre",&genre}}){
      std::string datPath=paths.join(
          "cache\\dat\\"+sys->id+"-"+k.kind+".dat");
      std::string dat;
      if(!(files.exists(datPath)&&files.readText(datPath,dat))){
        std::vector<std::uint8_t> body;
        if(elapsed()<=12000&&http.get(
            libretroDatUrl(k.kind,sys->thumbSystem),body,
            nullptr,4u<<20,3)){
          dat.assign(body.begin(),body.end());
          files.writeText(datPath,dat);
        }
      }
      if(!dat.empty()) *k.out=parseDatField(dat,k.kind,names);
    }
    if(!genre.empty()) desc+=genre+". ";
    if(!year.empty()) desc+="Lancamento: "+year+". ";
    if(!dev.empty()) desc+="Desenvolvimento: "+dev+". ";
    if(!pub.empty()&&pub!=dev) desc+="Publicacao: "+pub+".";
    desc=trim(desc);
    if(!desc.empty()) files.writeText(descPath,desc);
  }
  r.description=desc;
  r.ok=cover;
  if(cover)
    r.message="arte libretro pronta (capa"+
        std::string(bg?", fundo":"")+
        (desc.empty()?"":", descricao")+")";
  else {
    r.coverPath.clear();
    r.message="libretro sem capa p/ "+game.name+
              " ("+http.lastError()+")";
  }
  std::printf("metrone: libretro arte %s total %lld ms\n",
              game.name.c_str(),(long long)elapsed());
  say(r.message);
  return r;
}
LibretroArtResult downloadLibretroBackground(
    IHttpClient& http,IStateFiles& files,const Paths& paths,
    const Game& game,
    const std::function<void(const std::string&)>& progress){
  LibretroArtResult r;
  auto say=[&](const std::string& s){
    std::printf("metrone: fundo libretro %s\n",s.c_str());
    if(progress) progress(s);
  };
  const RetroSystem* sys=findRetroSystem(game.systemId);
  if(!sys||sys->thumbSystem.empty()){
    r.message="sem sistema libretro p/ "+game.systemId;
    return r;
  }
  std::uint32_t tid=game.titleId?game.titleId
      :retroTitleId(game.systemId,game.name);
  r.backgroundPath=paths.join("fundos\\"+hexId(tid)+".png");
  files.ensureDir(paths.backgroundsDir());
  std::string have;
  if(files.exists(r.backgroundPath)&&
     files.readText(r.backgroundPath,have)&&have.size()>8&&
     isPng(std::vector<std::uint8_t>(have.begin(),have.end()))){
    r.ok=true; r.message="fundo ja em cache";
    return r;
  }
  // Cache de falha (7 dias): jogo sem snap nao segura a
  // interface a cada foco.
  std::string missPath=r.backgroundPath+".miss";
  std::string miss;
  if(files.exists(missPath)&&files.readText(missPath,miss)){
    long long when=std::atoll(miss.c_str());
    if(when>0&&(long long)std::time(nullptr)-when<7*24*3600){
      r.backgroundPath.clear();
      r.message="libretro sem fundo p/ "+game.name+
                " (cache de falha)";
      return r;
    }
  }
  std::vector<std::string> names=
      libretroNameCandidates(game.name,game.path);
  int attempt=0;
  for(const char* kind:{"Named_Snaps","Named_Titles"}){
    for(size_t i=0;i<names.size()&&i<4;i++){
      if(++attempt>4) break;
      std::vector<std::string> urls=libretroThumbUrls(
          sys->thumbSystem,kind,{names[i]});
      if(urls.empty()) continue;
      say("baixando fundo de "+game.name+" ("+
          std::to_string(attempt)+")...");
      std::vector<std::uint8_t> body;
      std::size_t shown=0;
      auto prog=[&](std::size_t got,std::size_t){
        if(got-shown>=64u<<10){ shown=got;
          say("baixando fundo ("+
              std::to_string(got>>10)+" KB)..."); } };
      if(!http.get(urls[0],body,prog,3u<<20,4)) continue;
      if(isPng(body)&&files.writeText(r.backgroundPath,
          std::string(body.begin(),body.end()))){
        r.ok=true;
        r.message="fundo libretro pronto: "+game.name;
        say(r.message);
        return r;
      }
    }
    if(attempt>4) break;
  }
  files.writeText(missPath,
      std::to_string((long long)std::time(nullptr)));
  r.backgroundPath.clear();
  r.message="libretro sem fundo p/ "+game.name+
            " ("+http.lastError()+")";
  say(r.message);
  return r;
}
} // namespace metrone
