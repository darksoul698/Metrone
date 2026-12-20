#include "config/config.h"
#include <cstdlib>
#include <sstream>
namespace metrone {
static std::string trim(const std::string& s){
  size_t a=s.find_first_not_of(" \t\r\n"), b=s.find_last_not_of(" \t\r\n");
  return a==std::string::npos?"":s.substr(a,b-a+1); }
static bool toInt(const std::string& s,int& out){
  if(s.empty()) return false; char* e=nullptr;
  long v=std::strtol(s.c_str(),&e,10); if(e==s.c_str()) return false;
  out=(int)v; return true; }
static const char* srcName(RowSource s){
  switch(s){case RowSource::Recent:return "recent";case RowSource::Favorites:return "favorites";
  case RowSource::MostPlayed:return "most";case RowSource::Added:return "added";
  case RowSource::All:return "all";case RowSource::Hidden:return "hidden";
  case RowSource::Collection:return "collection";case RowSource::Category:return "category";
  case RowSource::Folder:return "folder";case RowSource::Platform:return "platform";
  case RowSource::Shortcuts:return "shortcuts";} return "recent"; }
static bool srcFrom(const std::string& s,RowSource& o){
  struct E{const char* n;RowSource v;};
  static const E t[]={{"recent",RowSource::Recent},{"favorites",RowSource::Favorites},
   {"most",RowSource::MostPlayed},{"added",RowSource::Added},{"all",RowSource::All},
   {"hidden",RowSource::Hidden},{"collection",RowSource::Collection},
   {"category",RowSource::Category},{"folder",RowSource::Folder},
   {"platform",RowSource::Platform},{"shortcuts",RowSource::Shortcuts}};
  for(auto& e:t) if(s==e.n){o=e.v;return true;} return false; }
// Formato de uma fileira: fonte[:chave][|titulo][|limite][|escala%][|oculta]
std::string serializeRows(const std::vector<RowConfig>& rows){
  std::string out;
  for(size_t i=0;i<rows.size();i++){ const RowConfig& r=rows[i];
    if(i) out+=";";
    out+=srcName(r.source);
    if(!r.key.empty()) out+=":"+r.key;
    out+="|"+r.title+"|"+std::to_string(r.limit)+"|"+
         std::to_string((int)(r.tileScale*100+0.5f));
    if(!r.visible) out+="|oculta";
  }
  return out;
}
bool parseRows(const std::string& csv,std::vector<RowConfig>& out){
  std::vector<RowConfig> rows; std::stringstream ss(csv); std::string item;
  while(std::getline(ss,item,';')){ item=trim(item); if(item.empty()) continue;
    std::stringstream is(item); std::string head,title,lim,scale,flag;
    std::getline(is,head,'|'); std::getline(is,title,'|');
    std::getline(is,lim,'|'); std::getline(is,scale,'|'); std::getline(is,flag,'|');
    RowConfig r; std::string src=head;
    size_t colon=head.find(':');
    if(colon!=std::string::npos){ src=head.substr(0,colon); r.key=head.substr(colon+1); }
    if(!srcFrom(trim(src),r.source)) return false;
    r.title=title; int v;
    if(toInt(trim(lim),v)&&v>=0) r.limit=v;
    if(toInt(trim(scale),v)&&v>=40&&v<=250) r.tileScale=v/100.0f;
    r.visible = trim(flag)!="oculta";
    rows.push_back(r);
    if(rows.size()>40) return false;   // teto igual ao fileiras2 extraido
  }
  if(rows.empty()) return false;
  out=rows; return true;
}
Config parseConfig(const std::string& text){
  Config c; std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){
    size_t eq=line.find('='); if(eq==std::string::npos) continue;
    std::string k=trim(line.substr(0,eq)), v=trim(line.substr(eq+1));
    int n; bool has=toInt(v,n);
    if(k=="cor"&&has) c.accentIndex=((n%6)+6)%6;
    else if(k=="fundo"&&has&&n>=0&&n<=5) c.background=(BackgroundMode)n;
    else if(k=="fundoanimado"&&has) c.animatedBackground=n!=0;
    else if(k=="apps"&&has) c.showApps=n!=0;
    else if(k=="capaquadrada"&&has) c.squareCovers=n!=0;
    else if(k=="resolucao720"&&has) c.force720p=n!=0;
    else if(k=="borda"&&has) c.overscanPercent=n<0?0:(n>20?20:n);
    else if(k=="relogio"&&has) c.clock24h=n!=0;
    else if(k=="sons"&&has) c.soundVolume=n<0?0:(n>100?100:n);
    else if(k=="protecao"&&has) c.screensaverMinutes=n<0?0:n;
    else if(k=="grade_colunas"&&has&&n>=3&&n<=14) c.home.library.columns=n;
    else if(k=="fileiras") parseRows(v,c.home.rows);
    else if(k=="ota_repo"&&v.find('/')!=std::string::npos) c.otaRepo=v;
    else if(k=="ota_canal") c.otaChannel=(v=="beta")?1:0;
    else if(k=="ota_automatico"&&has) c.otaAutomatic=n!=0;
    else if(k=="fonte"&&(v=="padrao"||v=="alternativa")) c.fontFamily=v;
    else if(k=="textocompacto"&&has) c.compactText=n!=0;
    else if(k=="fonte_hd"&&has) c.hdFont=n!=0;
    else if(k=="faixa"&&has) c.showBanner=n!=0;
    else if(k=="faixa_variante"&&(v=="auto"||v=="360"||v=="xbla"||
             v=="indie"||v=="xbox"||v=="homebrew")) c.bannerVariant=v;
    else if(k=="importar_series360") c.importSeries360=v;
    else if(k=="debug_visual"&&has) c.debugVisual=n!=0;
    else if(k=="retro_ativado"&&has) c.retroEnabled=n!=0;
    else if(k=="retro_pasta_base"&&!v.empty()) c.retroBase=v;
    else if(k=="retro_retroarch"&&!v.empty()) c.retroArch=v;
    else if(k=="retro_baixar_capas"&&has) c.retroDownloadCovers=n!=0;
    else if(k=="retro_faixa_capa"&&has) c.retroCoverBanner=n!=0;
    else if(k=="retro_modo") c.retroAutoboot=v!="launchdata";
    else if(k=="retro_cores_pasta"&&!v.empty()) c.retroCoresDir=v;
    else if(k=="retro_runner"&&!v.empty()) c.retroRunner=v;
    else if(k=="retro_retorno"&&!v.empty()) c.retroReturn=v;
    else if(k=="retro_salvia_cfg"&&!v.empty()) c.retroSalviaCfg=v;
    else if(k=="retro_biblioteca"&&!v.empty()) c.retroLibrary=v;
    else if(k=="retro_saida"&&!v.empty()) c.retroOutputDir=v;
    else if(k=="retro_stub"&&!v.empty()) c.retroStubTemplate=v;
    else if(k=="retro_atalho_opcoes"&&!v.empty()) c.retroShortcutOptions=v;
    else if(k=="retro_atalho_sair"&&!v.empty()) c.retroShortcutExit=v;
    else if(k=="ra_usuario") c.raUser=v;
    else if(k=="ra_token") c.raToken=v;
    else if(k.rfind("retro_runner_",0)==0&&!v.empty()){
      std::string id=k.substr(13); bool ok=!id.empty();
      for(char ch:id) ok=ok&&((ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='_');
      if(ok) c.retroRunners[id]=v;
    }
    else if(k.rfind("retro_core_",0)==0&&!v.empty()){
      std::string id=k.substr(11); bool ok=!id.empty();
      for(char ch:id) ok=ok&&((ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='_');
      if(ok) c.retroCores[id]=v;
    }
    // chave desconhecida: ignorada de proposito (compatibilidade)
  }
  return c;
}
std::string serializeConfig(const Config& c){
  std::ostringstream o;
  o<<"cor="<<c.accentIndex<<"\n";
  o<<"fundo="<<(int)c.background<<"\n";
  o<<"fundoanimado="<<(c.animatedBackground?1:0)<<"\n";
  o<<"apps="<<(c.showApps?1:0)<<"\n";
  o<<"capaquadrada="<<(c.squareCovers?1:0)<<"\n";
  o<<"resolucao720="<<(c.force720p?1:0)<<"\n";
  o<<"borda="<<c.overscanPercent<<"\n";
  o<<"relogio="<<(c.clock24h?1:0)<<"\n";
  o<<"sons="<<c.soundVolume<<"\n";
  o<<"protecao="<<c.screensaverMinutes<<"\n";
  o<<"grade_colunas="<<c.home.library.columns<<"\n";
  o<<"fileiras="<<serializeRows(c.home.rows)<<"\n";
  o<<"ota_repo="<<c.otaRepo<<"\n";
  o<<"ota_canal="<<(c.otaChannel==1?"beta":"stable")<<"\n";
  o<<"ota_automatico="<<(c.otaAutomatic?1:0)<<"\n";
  o<<"fonte="<<c.fontFamily<<"\n";
  o<<"textocompacto="<<(c.compactText?1:0)<<"\n";
  o<<"fonte_hd="<<(c.hdFont?1:0)<<"\n";
  o<<"faixa="<<(c.showBanner?1:0)<<"\n";
  o<<"faixa_variante="<<c.bannerVariant<<"\n";
  o<<"importar_series360="<<c.importSeries360<<"\n";
  o<<"debug_visual="<<(c.debugVisual?1:0)<<"\n";
  o<<"retro_ativado="<<(c.retroEnabled?1:0)<<"\n";
  o<<"retro_pasta_base="<<c.retroBase<<"\n";
  o<<"retro_retroarch="<<c.retroArch<<"\n";
  o<<"retro_baixar_capas="<<(c.retroDownloadCovers?1:0)<<"\n";
  o<<"retro_faixa_capa="<<(c.retroCoverBanner?1:0)<<"\n";
  for(const auto& kv:c.retroCores)
    o<<"retro_core_"<<kv.first<<"="<<kv.second<<"\n";
  o<<"retro_modo="<<(c.retroAutoboot?"autoboot":"launchdata")<<"\n";
  o<<"retro_cores_pasta="<<c.retroCoresDir<<"\n";
  o<<"retro_runner="<<c.retroRunner<<"\n";
  for(const auto& kv:c.retroRunners)
    o<<"retro_runner_"<<kv.first<<"="<<kv.second<<"\n";
  o<<"retro_retorno="<<c.retroReturn<<"\n";
  o<<"retro_salvia_cfg="<<c.retroSalviaCfg<<"\n";
  o<<"retro_biblioteca="<<c.retroLibrary<<"\n";
  o<<"retro_saida="<<c.retroOutputDir<<"\n";
  o<<"retro_stub="<<c.retroStubTemplate<<"\n";
  o<<"retro_atalho_opcoes="<<c.retroShortcutOptions<<"\n";
  o<<"retro_atalho_sair="<<c.retroShortcutExit<<"\n";
  o<<"ra_usuario="<<c.raUser<<"\n";
  // Token volta p/ o config.ini do proprio console (e la que ele
  // mora); nunca para log, repo ou pacote de teste.
  o<<"ra_token="<<c.raToken<<"\n";
  return o.str();
}
} // namespace metrone
