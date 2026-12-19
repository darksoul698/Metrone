#include "paths/state.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <dirent.h>
#include <sys/stat.h>
namespace metrone {
static std::string trim(const std::string& s){
  size_t a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");
  return a==std::string::npos?"":s.substr(a,b-a+1); }
static std::string lower(std::string s){
  for(char& c:s){ if(c=='/') c='\\';
    c=(char)std::tolower((unsigned char)c); } return s; }
static bool parseU64(const std::string& s,std::uint64_t& out,int base=10){
  if(s.empty()) return false; char* e=nullptr;
  unsigned long long v=std::strtoull(s.c_str(),&e,base);
  if(e==s.c_str()) return false; out=v; return true; }
static bool parseId(const std::string& s,std::uint32_t& out){
  std::uint64_t v; if(!parseU64(trim(s),v,16)||v>0xFFFFFFFFull)
    return false; out=(std::uint32_t)v; return true; }
static std::string hex8(std::uint32_t v){
  char b[16]; std::snprintf(b,sizeof b,"%08X",v); return b; }
std::string Paths::join(const std::string& rel) const {
  if(root.empty()) return rel;
  char last=root[root.size()-1];
  if(last=='\\'||last=='/') return root+rel;
  return root+"\\"+rel; }
std::string Paths::coverFor(std::uint32_t id) const {
  return join("capas\\"+hex8(id)+".bin"); }
std::string Paths::backgroundFor(std::uint32_t id) const {
  return join("fundos\\"+hex8(id)+".bin"); }
bool StdStateFiles::readText(const std::string& p,std::string& out){
  std::ifstream in(p,std::ios::binary); if(!in) return false;
  std::ostringstream ss; ss<<in.rdbuf(); out=ss.str(); return true; }
bool StdStateFiles::writeText(const std::string& p,
                              const std::string& text){
  std::ofstream out(p,std::ios::binary|std::ios::trunc);
  if(!out) return false; out<<text; return (bool)out; }
bool StdStateFiles::exists(const std::string& p){
  std::ifstream in(p,std::ios::binary); return (bool)in; }
bool StdStateFiles::listDir(const std::string& p,
                            std::vector<StateDirEntry>& out){
  out.clear();
  DIR* dir=opendir(p.c_str());
  if(!dir) return false;
  while(dirent* e=readdir(dir)){
    std::string name=e->d_name;
    if(name=="."||name=="..") continue;
    StateDirEntry entry;
    entry.name=name;
#ifdef DT_DIR
    entry.isDir=e->d_type==DT_DIR;
    bool known=e->d_type==DT_DIR||e->d_type==DT_REG;
#else
    bool known=false;
#endif
    if(!known||!entry.isDir){
      std::string full=p;
      if(!full.empty()&&full.back()!='\\'&&full.back()!='/')
        full+="\\";
      full+=name;
      struct stat st;
      if(stat(full.c_str(),&st)==0){
        if(!known) entry.isDir=S_ISDIR(st.st_mode);
        if(!entry.isDir&&st.st_size>0)
          entry.sizeBytes=(std::uint64_t)st.st_size;
      }
    }
    out.push_back(entry);
  }
  closedir(dir);
  return true;
}
bool StdStateFiles::ensureDir(const std::string& p){
  // Cria componente a componente; "game:" e raiz do titulo, nao pasta.
  std::string cur;
  for(size_t i=0;i<=p.size();i++){
    if(i<p.size()&&p[i]!='\\'&&p[i]!='/'){ cur+=p[i]; continue; }
    if(!cur.empty()&&cur.back()!=':') mkdir(cur.c_str(),0777);
    if(i<p.size()) cur+=p[i];
  }
  struct stat st; return stat(p.c_str(),&st)==0; }
std::vector<Collection> parseCollections(const std::string& text){
  std::vector<Collection> out; std::stringstream ss(text);
  std::string line; Collection* cur=nullptr;
  while(std::getline(ss,line)){ line=trim(line); if(line.empty()) continue;
    if(line[0]=='#'){ std::stringstream hs(line.substr(1));
      Collection c; if(!(hs>>c.id)) { cur=nullptr; continue; }
      std::string rest; std::getline(hs,rest); c.name=trim(rest);
      out.push_back(c); cur=&out.back(); }
    else if(cur) cur->members.push_back(line); }
  return out; }
std::string serializeCollections(const std::vector<Collection>& v){
  std::ostringstream o;
  for(const auto& c:v){ o<<"#"<<c.id; if(!c.name.empty()) o<<" "<<c.name;
    o<<"\n"; for(const auto& m:c.members) o<<m<<"\n"; }
  return o.str(); }
std::vector<RecentEntry> parseRecents(const std::string& text){
  std::vector<RecentEntry> out; std::stringstream ss(text);
  std::string line;
  while(std::getline(ss,line)){ std::stringstream ls(trim(line));
    std::string tag,id,ts;
    if(!(ls>>tag>>id>>ts)||tag!="K") continue;
    RecentEntry r; std::uint64_t t;
    if(parseId(id,r.id)&&parseU64(ts,t)){ r.timestamp=t;
      out.push_back(r); } }
  return out; }
std::string serializeRecents(const std::vector<RecentEntry>& v){
  std::ostringstream o;
  for(const auto& r:v) o<<"K "<<hex8(r.id)<<" "<<r.timestamp<<"\n";
  return o.str(); }
std::map<std::uint32_t,std::uint64_t> parsePlayTime(
    const std::string& text){
  std::map<std::uint32_t,std::uint64_t> out;
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){ std::stringstream ls(trim(line));
    std::string id,sec; if(!(ls>>id>>sec)) continue;
    std::uint32_t k; std::uint64_t v;
    if(parseId(id,k)&&parseU64(sec,v)) out[k]+=v; }  // soma repetidos
  return out; }
std::string serializePlayTime(
    const std::map<std::uint32_t,std::uint64_t>& v){
  std::ostringstream o;
  for(const auto& kv:v) o<<hex8(kv.first)<<" "<<kv.second<<"\n";
  return o.str(); }
std::vector<ScanFolder> parseScanFolders(const std::string& text){
  std::vector<ScanFolder> out; std::stringstream ss(text);
  std::string line;
  while(std::getline(ss,line)){ line=trim(line); if(line.empty()) continue;
    std::stringstream ls(line); ScanFolder f; std::string t,d;
    if(!std::getline(ls,f.path,'|')||trim(f.path).empty()) continue;
    f.path=trim(f.path);
    if(std::getline(ls,t,'|')) f.type=std::atoi(t.c_str());
    if(std::getline(ls,d,'|')) f.depth=std::atoi(d.c_str());
    out.push_back(f); }
  return out; }
std::string serializeScanFolders(const std::vector<ScanFolder>& v){
  std::ostringstream o;
  for(const auto& f:v) o<<f.path<<"|"<<f.type<<"|"<<f.depth<<"\n";
  return o.str(); }
std::map<std::uint32_t,std::string> parseNames(
    const std::string& text){
  std::map<std::uint32_t,std::string> out;
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){ size_t bar=line.find('|');
    if(bar==std::string::npos) continue;
    std::uint32_t id; std::string name=trim(line.substr(bar+1));
    if(parseId(line.substr(0,bar),id)&&!name.empty()) out[id]=name; }
  return out; }
std::string serializeNames(
    const std::map<std::uint32_t,std::string>& v){
  std::ostringstream o;
  for(const auto& kv:v) o<<hex8(kv.first)<<"|"<<kv.second<<"\n";
  return o.str(); }
void applyState(GameList& games,const UserState& st){
  for(Game& g:games){
    auto nm=st.names.find(g.titleId);
    if(nm!=st.names.end()) g.name=nm->second;
    auto pt=st.playSeconds.find(g.titleId);
    if(pt!=st.playSeconds.end()) g.playSeconds=pt->second;
    std::string gp=lower(g.path), id=lower(hex8(g.titleId));
    for(const Collection& c:st.collections)
      for(const std::string& m:c.members){
        std::string mm=lower(m);
        bool match=(!gp.empty()&&(mm==gp||
          mm.rfind(gp+"\\",0)==0))||
          mm.find("\\"+id+"\\")!=std::string::npos;
        if(!match) continue;
        if(std::find(g.collectionIds.begin(),g.collectionIds.end(),
                     c.id)==g.collectionIds.end())
          g.collectionIds.push_back(c.id);
        if(c.id==0) g.favorite=true;
        if(c.id==999) g.hidden=true;
      }
  }
  // Recentes: ultima ocorrencia manda; rank 1 = mais recente.
  std::map<std::uint32_t,std::uint64_t> last;
  for(const auto& r:st.recents) last[r.id]=std::max(last[r.id],r.timestamp);
  std::vector<std::pair<std::uint64_t,std::uint32_t>> order;
  for(const auto& kv:last) order.push_back({kv.second,kv.first});
  std::sort(order.begin(),order.end(),
            [](const auto& a,const auto& b){return a.first>b.first;});
  for(size_t i=0;i<order.size();i++)
    for(Game& g:games)
      if(g.titleId==order[i].second) g.lastPlayedRank=(int)i+1;
}
UserState StateStore::load() const {
  UserState s; std::string text;
  if(files_.readText(paths_.collections(),text))
    s.collections=parseCollections(text);
  if(files_.readText(paths_.recents(),text))
    s.recents=parseRecents(text);
  if(files_.readText(paths_.playTime(),text))
    s.playSeconds=parsePlayTime(text);
  if(files_.readText(paths_.scanFolders(),text))
    s.scanFolders=parseScanFolders(text);
  if(files_.readText(paths_.names(),text)) s.names=parseNames(text);
  return s; }
bool StateStore::saveCollections(const UserState& s){
  return files_.writeText(paths_.collections(),
                          serializeCollections(s.collections)); }
bool StateStore::saveRecents(const UserState& s){
  return files_.writeText(paths_.recents(),
                          serializeRecents(s.recents)); }
bool StateStore::savePlayTime(const UserState& s){
  return files_.writeText(paths_.playTime(),
                          serializePlayTime(s.playSeconds)); }
bool StateStore::saveScanFolders(const UserState& s){
  return files_.writeText(paths_.scanFolders(),
                          serializeScanFolders(s.scanFolders)); }
bool StateStore::saveNames(const UserState& s){
  return files_.writeText(paths_.names(),serializeNames(s.names)); }
bool StateStore::saveAll(const UserState& s){
  return saveCollections(s)&&saveRecents(s)&&savePlayTime(s)&&
         saveScanFolders(s)&&saveNames(s); }
bool StateStore::ensureCacheDirs(){
  return files_.ensureDir(paths_.coversDir())&&
         files_.ensureDir(paths_.backgroundsDir())&&
         files_.ensureDir(paths_.cacheDir()); }
bool StateStore::ensureAssetDirs(){
  bool ok=files_.ensureDir(paths_.assetsDir());
  for(const char* d:{"fontes","faixas","icones","sons"})
    ok=files_.ensureDir(paths_.join(std::string("assets\\")+d))&&ok;
  return ok; }
bool otaMayReplacePath(const std::string& rel){
  std::string p=lower(trim(rel));
  if(p=="default.xex"||p=="default.xex.new"||p=="default.xex.bak"||
     p=="ota_boot_pending.txt") return true;
  return p.rfind("assets\\",0)==0;  // resto: estado/config/cache nao
}
static std::map<std::string,std::string> rawConfig(
    const std::string& text){
  std::map<std::string,std::string> out; std::stringstream ss(text);
  std::string line;
  while(std::getline(ss,line)){ size_t eq=line.find('=');
    if(eq!=std::string::npos)
      out[trim(line.substr(0,eq))]=trim(line.substr(eq+1)); }
  return out; }
bool importSeries360(IStateFiles& files,const Paths& ours,
                     const std::string& seriesDir,UserState& st,
                     Config& cfg){
  if(trim(seriesDir).empty()) return false;
  Paths src(seriesDir);
  std::string marker;
  if(files.readText(ours.importMarker(),marker)&&
     trim(marker)==trim(seriesDir)) return false;  // ja importado
  bool changed=false; std::string text;
  if(files.readText(src.collections(),text))
    for(const Collection& c:parseCollections(text)){
      Collection* dst=nullptr;
      for(Collection& o:st.collections) if(o.id==c.id) dst=&o;
      if(!dst){ st.collections.push_back(c); changed=true; continue; }
      if(dst->name.empty()&&!c.name.empty()) dst->name=c.name;
      std::set<std::string> have;
      for(const auto& m:dst->members) have.insert(lower(m));
      for(const auto& m:c.members)
        if(!have.count(lower(m))){ dst->members.push_back(m);
          changed=true; } }
  if(files.readText(src.recents(),text)){
    std::set<std::pair<std::uint32_t,std::uint64_t>> have;
    for(const auto& r:st.recents) have.insert({r.id,r.timestamp});
    for(const auto& r:parseRecents(text))
      if(!have.count({r.id,r.timestamp})){
        st.recents.push_back(r); changed=true; }
    std::sort(st.recents.begin(),st.recents.end(),
      [](const RecentEntry& a,const RecentEntry& b){
        return a.timestamp<b.timestamp; }); }
  if(files.readText(src.playTime(),text))
    for(const auto& kv:parsePlayTime(text)){
      auto it=st.playSeconds.find(kv.first);
      if(it==st.playSeconds.end()||kv.second>it->second){
        st.playSeconds[kv.first]=kv.second; changed=true; } }
  if(files.readText(src.scanFolders(),text)){
    std::set<std::string> have;
    for(const auto& f:st.scanFolders) have.insert(lower(f.path));
    for(const auto& f:parseScanFolders(text))
      if(!have.count(lower(f.path))){
        st.scanFolders.push_back(f); changed=true; } }
  if(files.readText(src.names(),text))
    for(const auto& kv:parseNames(text))
      if(!st.names.count(kv.first)){ st.names[kv.first]=kv.second;
        changed=true; }
  if(files.readText(src.config(),text)){
    // So o subconjunto equivalente; segredo (ftpsenha/linkchave) nunca.
    auto raw=rawConfig(text); auto get=[&](const char* k){
      auto it=raw.find(k); return it==raw.end()?"":it->second; };
    auto flag=[&](const char* k,bool& dst){
      std::string v=get(k); if(v=="0"||v=="1"){
        dst=v=="1"; changed=true; } };
    flag("faixa",cfg.showBanner);
    flag("fundoanimado",cfg.animatedBackground);
    flag("resolucao720",cfg.force720p);
    flag("textocompacto",cfg.compactText);
    std::string cor=get("cor");
    if(!cor.empty()){ int n=std::atoi(cor.c_str());
      cfg.accentIndex=((n%6)+6)%6; changed=true; }
    std::string fonte=get("fonte");
    if(fonte=="0"){ cfg.fontFamily="padrao"; changed=true; }
    else if(fonte=="1"){ cfg.fontFamily="alternativa";
      changed=true; } }
  if(changed)
    files.writeText(ours.importMarker(),trim(seriesDir)+"\n");
  return changed; }
} // namespace metrone
