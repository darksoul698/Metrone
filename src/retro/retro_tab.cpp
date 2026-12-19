#include "retro/retro_tab.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <sstream>
#include "retro/autoboot.h"
namespace metrone {
static std::string trim2(const std::string& s){
  size_t a=0,b=s.size();
  while(a<b&&std::isspace((unsigned char)s[a])) a++;
  while(b>a&&std::isspace((unsigned char)s[b-1])) b--;
  return s.substr(a,b-a);
}
static std::string lower2(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
std::string retroRomFolder(const std::string& systemId){
  // Pastas reais do dono (foto 2026-12-19): Genesis com G maiusculo.
  if(systemId=="genesis"||systemId=="megadrive") return "Genesis";
  return systemId;
}
std::vector<RetroTabSystem> parseRetroLibrary(const std::string& text,
                                              const Config& cfg){
  std::vector<RetroTabSystem> out;
  std::stringstream ss(text); std::string line;
  while(std::getline(ss,line)){
    line=trim2(line); if(line.empty()||line[0]=='#') continue;
    std::vector<std::string> tok; size_t pos=0;
    while(true){ size_t p=line.find('|',pos);
      tok.push_back(trim2(line.substr(pos,p==std::string::npos
                                      ?std::string::npos:p-pos)));
      if(p==std::string::npos) break; pos=p+1; }
    if(tok.size()<4||tok[0].empty()||tok[2].empty()||tok[3].empty())
      continue;
    std::string id=lower2(tok[0]);
    RetroTabSystem* sys=nullptr;
    for(auto& s:out) if(s.id==id){ sys=&s; break; }
    if(!sys){ out.push_back({id,tok[1].empty()?id:tok[1],{}});
              sys=&out.back(); }
    Game g; g.name=tok[2]; g.platform=Platform::Retro;
    g.systemId=id; g.titleId=retroTitleId(id,tok[2]);
    g.path=cfg.retroCoresDir+"\\roms\\"+retroRomFolder(id)+"\\"+tok[3];
    g.hasCover=tok.size()>5&&tok[5]=="capa";
    sys->games.push_back(g);
  }
  for(auto& s:out)
    std::sort(s.games.begin(),s.games.end(),
              [](const Game& a,const Game& b){return a.name<b.name;});
  return out;
}
std::uint32_t retroTitleId(const std::string& systemId,
                           const std::string& name){
  std::string key=lower2(systemId+"/"+name);
  std::uint32_t h=0x811C9DC5u;
  for(char c:key){ h^=(std::uint8_t)c; h*=0x01000193u; }
  return 0x4D540000u|(h&0xFFFFu);
}
// SHA-1 minimo (implementacao propria, mesma do Salvia Config)
// p/ recalcular o header digest do XEX2 ao remendar o TitleID.
struct Sha1 { std::uint32_t h[5]; std::uint64_t len=0;
              std::uint8_t buf[64]; int n=0;
  Sha1(){ h[0]=0x67452301;h[1]=0xEFCDAB89;h[2]=0x98BADCFE;
          h[3]=0x10325476;h[4]=0xC3D2E1F0; }
  static std::uint32_t rol(std::uint32_t v,int b){
    return (v<<b)|(v>>(32-b)); }
  void block(const std::uint8_t* p){
    std::uint32_t w[80];
    for(int i=0;i<16;i++)
      w[i]=(p[i*4]<<24)|(p[i*4+1]<<16)|(p[i*4+2]<<8)|p[i*4+3];
    for(int i=16;i<80;i++)
      w[i]=rol(w[i-3]^w[i-8]^w[i-14]^w[i-16],1);
    std::uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4];
    for(int i=0;i<80;i++){
      std::uint32_t f,k;
      if(i<20){ f=(b&c)|(~b&d); k=0x5A827999; }
      else if(i<40){ f=b^c^d; k=0x6ED9EBA1; }
      else if(i<60){ f=(b&c)|(b&d)|(c&d); k=0x8F1BBCDC; }
      else { f=b^c^d; k=0xCA62C1D6; }
      std::uint32_t t=rol(a,5)+f+e+k+w[i];
      e=d; d=c; c=rol(b,30); b=a; a=t;
    }
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;
  }
  void update(const std::uint8_t* p,size_t len2){
    len+=len2;
    while(len2){ int take=std::min(64-n,(int)len2);
      std::copy(p,p+take,buf+n); n+=take; p+=take; len2-=take;
      if(n==64){ block(buf); n=0; } }
  }
  void final(std::uint8_t out[20]){
    std::uint64_t bits=len*8; std::uint8_t pad=0x80;
    update(&pad,1); std::uint8_t zero=0;
    while(n!=56) update(&zero,1);
    for(int i=0;i<8;i++) buf[56+i]=(std::uint8_t)(bits>>(56-8*i));
    block(buf);
    for(int i=0;i<5;i++) for(int j=0;j<4;j++)
      out[i*4+j]=(std::uint8_t)(h[i]>>(24-8*j));
  }
};
static std::uint32_t be32(const std::uint8_t* p){
  return (p[0]<<24)|(p[1]<<16)|(p[2]<<8)|p[3]; }
bool patchXexTitleId(std::vector<std::uint8_t>& xex,
                     std::uint32_t titleId){
  size_t size=xex.size();
  if(size<0x200||std::string((char*)xex.data(),4)!="XEX2")
    return false;
  std::uint32_t headerSize=be32(&xex[8]), security=be32(&xex[16]);
  std::uint32_t count=be32(&xex[20]);
  if(headerSize>size||security+0x17C>size) return false;
  bool found=false;
  for(std::uint32_t i=0;i<count;i++){
    std::uint32_t key=be32(&xex[0x18+8*i]);
    std::uint32_t value=be32(&xex[0x1C+8*i]);
    if(key==0x00040006&&value+16<=size){
      xex[value+12]=(std::uint8_t)(titleId>>24);
      xex[value+13]=(std::uint8_t)(titleId>>16);
      xex[value+14]=(std::uint8_t)(titleId>>8);
      xex[value+15]=(std::uint8_t)titleId; found=true;
    }
  }
  if(!found) return false;
  Sha1 s;
  s.update(&xex[security+0x17C],headerSize-(security+0x17C));
  s.update(xex.data(),security+8);
  std::uint8_t digest[20]; s.final(digest);
  std::copy(digest,digest+20,&xex[security+0x164]);
  return true;
}
RetroGenerateResult generateRetroShortcut(
    IStateFiles& files,const Config& cfg,const Game& game,
    const std::string& display){
  RetroGenerateResult r;
  r.dir=cfg.retroOutputDir+"\\"+display+"\\"+game.name;
  std::string devDir=auroraAliasToDevicePath(r.dir);
  std::string xexPath=devDir+"\\default.xex";
  std::string txtPath=devDir+"\\rom.txt";
  bool xexExists=files.exists(xexPath);
  bool txtExists=files.exists(txtPath);
  if(xexExists&&txtExists){
    r.ok=true; r.message="ja existia: "+r.dir; return r;
  }
  std::string stub;
  if(!xexExists&&!files.readText(cfg.retroStubTemplate,stub)){
    r.message="sem stub template em "+cfg.retroStubTemplate+
              " (copie rom-stub.xex ao lado da dash)";
    return r;
  }
  if(!files.ensureDir(devDir)){
    r.message="nao criou a pasta "+r.dir; return r;
  }
  if(!xexExists){
    std::vector<std::uint8_t> bytes(stub.begin(),stub.end());
    if(!patchXexTitleId(bytes,retroTitleId(game.systemId,game.name))){
      r.message="stub template invalido (nao e XEX2 remendavel)";
      return r;
    }
    if(!files.writeText(xexPath,
                        std::string(bytes.begin(),bytes.end()))){
      r.message="nao gravou default.xex em "+r.dir; return r;
    }
    r.created=true;
  }
  if(!txtExists){
    char tid[16];
    std::snprintf(tid,sizeof tid,"%08X",
                  retroTitleId(game.systemId,game.name));
    std::ostringstream o;
    o<<"# Gerado na aba Retro do Metrone.\n"
     <<"nome="<<game.name<<"\nsistema="<<game.systemId<<"\n"
     <<"runner="<<resolveRunnerPath(cfg,game.systemId)<<"\n"
     <<"rom="<<game.path<<"\n"
     <<"titleid="<<tid<<"\nmodo="
     <<(cfg.retroAutoboot?"autoboot":"launchdata")<<"\n"
     <<"retorno="<<cfg.retroReturn<<"\n"
     <<"shader=1\nproporcao=0\ncolunas_wide=0\noverclock=100\n"
     <<"fastboot=0\npatch=\npatch_crc32=\npatch_idioma=pt-BR\n"
     <<"patch_modo=0\ncontrole=0\nmsu1=0\nra=1\n"
     <<"atalho_opcoes="<<cfg.retroShortcutOptions<<"\n"
     <<"atalho_sair="<<cfg.retroShortcutExit<<"\n";
    if(!files.writeText(txtPath,o.str())){
      r.message="nao gravou rom.txt em "+r.dir; return r;
    }
    r.created=true;
  }
  r.ok=true; r.message="executavel gerado: "+r.dir;
  return r;
}
} // namespace metrone
