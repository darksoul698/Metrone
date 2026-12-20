#include "retro/cheats.h"
#include <algorithm>
#include <cctype>
#include <map>
#include <sstream>
#include "retro/systems.h"
namespace metrone {
static std::string trim(const std::string& s){
  size_t a=0,b=s.size();
  while(a<b&&std::isspace((unsigned char)s[a])) a++;
  while(b>a&&std::isspace((unsigned char)s[b-1])) b--;
  return s.substr(a,b-a);
}
static std::string lower(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
static std::string unquote(std::string v){
  v=trim(v);
  if(v.size()>=2&&v.front()=='"'&&v.back()=='"')
    v=v.substr(1,v.size()-2);
  return v;
}
// "cheat12_desc" -> index 12, campo "desc"; false se nao casa.
static bool cheatKey(const std::string& key,int& index,
                     std::string& field){
  if(key.rfind("cheat",0)!=0) return false;
  size_t i=5;
  if(i>=key.size()||!std::isdigit((unsigned char)key[i]))
    return false;
  index=0;
  while(i<key.size()&&std::isdigit((unsigned char)key[i])){
    index=index*10+(key[i]-'0'); i++;
  }
  if(i>=key.size()||key[i]!='_') return false;
  field=key.substr(i+1);
  return !field.empty();
}
std::vector<CheatEntry> parseCheats(const std::string& text){
  std::map<int,CheatEntry> byIndex;
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){
    std::string t=trim(line);
    if(t.empty()||t[0]=='#'||t[0]==';') continue;
    size_t eq=t.find('=');
    if(eq==std::string::npos) continue;
    std::string key=lower(trim(t.substr(0,eq)));
    std::string value=unquote(t.substr(eq+1));
    int index=0; std::string field;
    if(!cheatKey(key,index,field)) continue;
    CheatEntry& e=byIndex[index]; e.index=index;
    if(field=="desc") e.desc=value;
    else if(field=="code") e.code=value;
    else if(field=="enable"){
      std::string v=lower(value);
      e.enabled=(v=="true"||v=="1"||v=="on"||v=="yes");
    }
  }
  std::vector<CheatEntry> out;
  for(auto& kv:byIndex)
    if(!kv.second.desc.empty()||!kv.second.code.empty())
      out.push_back(kv.second);
  return out;
}
std::string setCheatEnabled(const std::string& text,int index,
                            bool enabled){
  std::string want="cheat"+std::to_string(index)+"_enable = "+
                   (enabled?"true":"false");
  std::vector<std::string> lines;
  std::stringstream ss(text); std::string line;
  int insertAfter=-1; bool replaced=false;
  while(std::getline(ss,line)){
    std::string t=trim(line);
    size_t eq=t.find('=');
    if(eq!=std::string::npos){
      std::string key=lower(trim(t.substr(0,eq)));
      int idx=0; std::string field;
      if(cheatKey(key,idx,field)&&idx==index){
        if(field=="enable"){ line=want; replaced=true; }
        else if(field=="code"||field=="desc")
          insertAfter=(int)lines.size();
      }
    }
    lines.push_back(line);
  }
  if(!replaced){
    if(insertAfter>=0)
      lines.insert(lines.begin()+insertAfter+1,want);
    else lines.push_back(want);
  }
  std::string out;
  for(const std::string& l:lines) out+=l+"\n";
  return out;
}
std::string cheatFilePath(const Config& cfg,const Game& game){
  auto c=cheatFileCandidates(cfg,game);
  return c.empty()?"":c[0];
}
std::vector<std::string> cheatFileCandidates(
    const Config& cfg,const Game& game,
    const std::string& coreFile){
  std::vector<std::string> out;
  if(game.path.empty()) return out;
  const RetroSystem* rs=findRetroSystem(game.systemId);
  std::string dir=cfg.retroCoresDir;
  while(!dir.empty()&&(dir.back()=='\\'||dir.back()=='/'))
    dir.pop_back();
  auto add=[&](const std::string& p){
    if(!p.empty()&&std::find(out.begin(),out.end(),p)==out.end())
      out.push_back(p); };
  std::vector<std::string> cores,names;
  auto addTo=[&](std::vector<std::string>& v,const std::string& x){
    if(!x.empty()&&std::find(v.begin(),v.end(),x)==v.end())
      v.push_back(x); };
  if(rs){ addTo(cores,rs->coreName);
          addTo(cores,fileStem(rs->defaultCore)); }
  // library_name exato de builds conhecidos (Salvia): a pasta
  // data/cheats/<library_name> e a mesma dos saves.
  if(game.systemId=="fbneo"||game.systemId=="neogeo"||
     game.systemId=="msx"||game.systemId=="spectrum")
    addTo(cores,"FinalBurn Neo"); addTo(cores,"FBNeo");
  if(game.systemId=="psx") addTo(cores,"PCSXR-360");
  if(game.systemId=="arcade"||game.systemId=="mame2003")
    addTo(cores,"MAME 2003-Plus");
  addTo(cores,fileStem(coreFile));
  addTo(cores,game.systemId);
  if(rs) addTo(cores,rs->romFolder);
  std::string stem=fileStem(game.path);
  addTo(names,stem); addTo(names,game.name);
  for(const char* r:{" (USA)"," (USA, Europe)"," (Europe)",
                     " (Brazil)"," (World)"," (Japan)"}){
    addTo(names,stem+r); addTo(names,game.name+r); }
  // Ordem: caminho documentado primeiro, variantes depois.
  for(const std::string& core:cores)
    for(const std::string& n:names)
      add(dir+"\\data\\cheats\\"+core+"\\"+n+".cht");
  for(const std::string& n:names){
    add(dir+"\\data\\cheats\\"+n+".cht");
    add(dir+"\\cheats\\"+n+".cht");
    add(dir+"\\system\\cheats\\"+n+".cht");
  }
  return out;
}
int cheatsEnabledCount(const std::vector<CheatEntry>& cheats){
  int n=0;
  for(const CheatEntry& c:cheats) if(c.enabled) n++;
  return n;
}
// Dicionario local EN->PT dos termos que aparecem nas descricoes
// da libretro-database. Frases primeiro (mais longas vencem),
// depois palavras soltas com fronteira de palavra. Sem acento,
// como o resto da interface (fonte .bin).
static const std::pair<const char*,const char*> kPhrases[]={
  {"infinite health","vida infinita"},
  {"unlimited health","vida infinita"},
  {"infinite lives","vidas infinitas"},
  {"unlimited lives","vidas infinitas"},
  {"infinite life","vida infinita"},
  {"infinite ammo","municao infinita"},
  {"unlimited ammo","municao infinita"},
  {"infinite energy","energia infinita"},
  {"infinite time","tempo infinito"},
  {"infinite money","dinheiro infinito"},
  {"infinite continues","continues infinitos"},
  {"infinite credits","creditos infinitos"},
  {"infinite bombs","bombas infinitas"},
  {"infinite missiles","misseis infinitos"},
  {"infinite magic","magia infinita"},
  {"infinite rings","aneis infinitos"},
  {"infinite stars","estrelas infinitas"},
  {"infinite coins","moedas infinitas"},
  {"infinite power","poder infinito"},
  {"infinite fuel","combustivel infinito"},
  {"infinite oxygen","oxigenio infinito"},
  {"infinite armor","armadura infinita"},
  {"infinite weapons","armas infinitas"},
  {"infinite items","itens infinitos"},
  {"infinite score","pontos infinitos"},
  {"infinite points","pontos infinitos"},
  {"infinite jumps","pulos infinitos"},
  {"infinite air","ar infinito"},
  {"level select","selecionar fase"},
  {"stage select","selecionar fase"},
  {"sound test","teste de som"},
  {"all weapons","todas as armas"},
  {"all items","todos os itens"},
  {"all levels","todas as fases"},
  {"all stages","todas as fases"},
  {"all characters","todos os personagens"},
  {"unlock all","liberar tudo"},
  {"one hit kill","matar com um golpe"},
  {"one-hit kill","matar com um golpe"},
  {"super jump","pulo alto"},
  {"high jump","pulo alto"},
  {"moon jump","pulo lunar"},
  {"double jump","pulo duplo"},
  {"walk through walls","atravessar paredes"},
  {"no damage","sem dano"},
  {"take no damage","nao recebe dano"},
  {"max health","vida maxima"},
  {"full health","vida cheia"},
  {"max lives","vidas no maximo"},
  {"max money","dinheiro no maximo"},
  {"max score","pontos no maximo"},
  {"max power","poder maximo"},
  {"max level","nivel maximo"},
  {"start with","comecar com"},
  {"player 1","jogador 1"},
  {"player 2","jogador 2"},
  {"player one","jogador 1"},
  {"player two","jogador 2"},
  {"invincibility","invencibilidade"},
  {"invincible","invencivel"},
  {"invulnerability","invulnerabilidade"},
  {"invulnerable","invulneravel"},
};
static const std::pair<const char*,const char*> kWords[]={
  {"infinite","infinito"},{"unlimited","ilimitado"},
  {"health","vida"},{"lives","vidas"},{"life","vida"},
  {"ammo","municao"},{"energy","energia"},{"time","tempo"},
  {"money","dinheiro"},{"score","pontos"},{"points","pontos"},
  {"weapon","arma"},{"weapons","armas"},{"item","item"},
  {"items","itens"},{"level","fase"},{"levels","fases"},
  {"stage","fase"},{"stages","fases"},{"boss","chefe"},
  {"enemy","inimigo"},{"enemies","inimigos"},
  {"speed","velocidade"},{"jump","pulo"},{"power","poder"},
  {"magic","magia"},{"armor","armadura"},{"shield","escudo"},
  {"bomb","bomba"},{"bombs","bombas"},{"missile","missel"},
  {"missiles","misseis"},{"ring","anel"},{"rings","aneis"},
  {"star","estrela"},{"stars","estrelas"},{"coin","moeda"},
  {"coins","moedas"},{"key","chave"},{"keys","chaves"},
  {"door","porta"},{"doors","portas"},{"character","personagem"},
  {"characters","personagens"},{"continue","continue"},
  {"continues","continues"},{"credit","credito"},
  {"credits","creditos"},{"fuel","combustivel"},
  {"oxygen","oxigenio"},{"air","ar"},{"damage","dano"},
  {"attack","ataque"},{"defense","defesa"},{"strength","forca"},
  {"always","sempre"},{"never","nunca"},{"press","aperte"},
  {"hold","segure"},{"button","botao"},{"max","maximo"},
  {"full","cheio"},{"all","todos"},{"unlock","liberar"},
  {"unlocked","liberado"},{"select","selecionar"},
  {"start","comecar"},{"with","com"},{"and","e"},
  {"the","o"},{"of","de"},{"to","para"},{"in","em"},
};
static bool wordChar(char c){
  return std::isalnum((unsigned char)c)||c=='-';
}
// Substitui ocorrencias com fronteira de palavra (texto ja em
// minusculas). Devolve true se trocou alguma.
static bool replacePhrase(std::string& text,const std::string& from,
                          const std::string& to){
  bool changed=false; size_t pos=0;
  while((pos=text.find(from,pos))!=std::string::npos){
    bool leftOk=pos==0||!wordChar(text[pos-1]);
    size_t end=pos+from.size();
    bool rightOk=end>=text.size()||!wordChar(text[end]);
    if(leftOk&&rightOk){
      text.replace(pos,from.size(),to);
      pos+=to.size(); changed=true;
    } else pos=end;
  }
  return changed;
}
std::string translateCheatDesc(const std::string& desc){
  std::string out=lower(trim(desc));
  if(out.empty()) return desc;
  bool changed=false;
  for(const auto& p:kPhrases)
    changed=replacePhrase(out,p.first,p.second)||changed;
  for(const auto& w:kWords)
    changed=replacePhrase(out,w.first,w.second)||changed;
  if(!changed) return desc;  // sem traducao conhecida: original
  if(!out.empty())
    out[0]=(char)std::toupper((unsigned char)out[0]);
  return out;
}
} // namespace metrone
