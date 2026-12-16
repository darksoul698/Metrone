#include "update/release.h"
#include "update/version.h"
#include <cstdlib>
namespace metrone {
// Extratores pequenos sobre o texto JSON. Nao e um parser JSON geral:
// procura "chave": valor dentro de um trecho, respeitando strings.
static std::string unescape(const std::string& s){
  std::string out;
  for(size_t i=0;i<s.size();i++){
    if(s[i]!='\\'||i+1>=s.size()){ out+=s[i]; continue; }
    char e=s[++i];
    switch(e){ case 'n': out+='\n'; break; case 't': out+='\t'; break;
      case 'r': break; case 'u': i+=4; out+='?'; break;  // TODO: UTF-8
      default: out+=e; }
  }
  return out;
}
// Valor string de "key" a partir de pos; false se nao achar.
static bool jsonString(const std::string& j,const std::string& key,
                       size_t from,std::string& out,size_t* endPos=nullptr){
  std::string pat="\""+key+"\"";
  size_t p=j.find(pat,from); if(p==std::string::npos) return false;
  p=j.find(':',p+pat.size()); if(p==std::string::npos) return false;
  p=j.find('"',p); if(p==std::string::npos) return false;
  std::string raw;
  for(size_t i=p+1;i<j.size();i++){
    if(j[i]=='\\'&&i+1<j.size()){ raw+=j[i]; raw+=j[++i]; continue; }
    if(j[i]=='"'){ out=unescape(raw); if(endPos) *endPos=i+1; return true; }
    raw+=j[i];
  }
  return false;
}
static bool jsonBool(const std::string& j,const std::string& key,size_t from){
  std::string pat="\""+key+"\"";
  size_t p=j.find(pat,from); if(p==std::string::npos) return false;
  p=j.find(':',p+pat.size()); if(p==std::string::npos) return false;
  return j.compare(p+1,5," true")==0||j.compare(p+1,4,"true")==0;
}
static std::uint64_t jsonUint(const std::string& j,const std::string& key,
                              size_t from){
  std::string pat="\""+key+"\"";
  size_t p=j.find(pat,from); if(p==std::string::npos) return 0;
  p=j.find(':',p+pat.size()); if(p==std::string::npos) return 0;
  return (std::uint64_t)std::strtoull(j.c_str()+p+1,nullptr,10);
}
const ReleaseAsset* Release::asset(const std::string& fileName) const{
  for(const auto& a:assets) if(a.name==fileName) return &a;
  return nullptr;
}
std::vector<Release> parseReleasesJson(const std::string& json){
  std::vector<Release> out;
  size_t pos=0; std::string tag;
  while(jsonString(json,"tag_name",pos,tag,&pos)){
    Release r; r.tag=tag;
    size_t next=json.find("\"tag_name\"",pos);
    std::string scope=json.substr(pos,next==std::string::npos
                                      ?std::string::npos:next-pos);
    jsonString(scope,"name",0,r.name);
    jsonString(scope,"body",0,r.notes);
    r.prerelease=jsonBool(scope,"prerelease",0);
    r.draft=jsonBool(scope,"draft",0);
    size_t ap=scope.find("\"assets\"");
    if(ap==std::string::npos) ap=scope.size();
    std::string aname;
    while(jsonString(scope,"name",ap,aname,&ap)){
      // asset = objeto com browser_download_url logo depois do nome
      std::string url; size_t uend=0;
      if(!jsonString(scope,"browser_download_url",ap,url,&uend)) break;
      if(uend-ap>400) continue;  // url longe demais: nao e deste objeto
      ReleaseAsset a; a.name=aname; a.url=url;
      a.size=jsonUint(scope,"size",ap);
      r.assets.push_back(a); ap=uend;
    }
    out.push_back(r);
  }
  return out;
}
int pickRelease(const std::vector<Release>& releases,OtaChannel channel,
                const std::string& currentVersion){
  int best=-1;
  for(size_t i=0;i<releases.size();i++){
    const Release& r=releases[i];
    if(r.draft) continue;
    if(channel==OtaChannel::Stable&&r.prerelease) continue;
    if(!r.asset("Metrone.xex")||!r.asset("Metrone.xex.sha256")) continue;
    if(!isNewer(r.tag,currentVersion)) continue;
    if(best<0||compareVersions(parseVersion(r.tag),
                               parseVersion(releases[best].tag))>0)
      best=(int)i;
  }
  return best;
}
std::string releasesApiUrl(const std::string& repo){
  return "https://api.github.com/repos/"+repo+"/releases?per_page=10";
}
} // namespace metrone
