#include "retro/rom_id.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>
namespace metrone {
std::uint32_t crc32Rom(const std::string& bytes){
  static std::uint32_t table[256];
  static bool ready=false;
  if(!ready){
    for(std::uint32_t i=0;i<256;i++){
      std::uint32_t c=i;
      for(int k=0;k<8;k++) c=c&1?0xEDB88320u^(c>>1):c>>1;
      table[i]=c;
    }
    ready=true;
  }
  std::uint32_t crc=0xFFFFFFFFu;
  for(unsigned char b:bytes) crc=table[(crc^b)&0xFF]^(crc>>8);
  return crc^0xFFFFFFFFu;
}
std::string RomIdentity::label() const{
  char buf[256];
  if(matched)
    std::snprintf(buf,sizeof buf,"%s (CRC %08X, confianca %d%%)",
                  canonical.c_str(),crc,confidence);
  else
    std::snprintf(buf,sizeof buf,
                  "sem casamento no DAT (CRC %08X) - por nome",crc);
  return buf;
}
static std::string quotedField(const std::string& block,
                               const std::string& key){
  size_t k=block.find(key+" \"");
  if(k==std::string::npos) return "";
  size_t a=k+key.size()+2, b=block.find('"',a);
  return b==std::string::npos?"":block.substr(a,b-a);
}
static bool numberField(const std::string& block,
                        const std::string& key,
                        unsigned long long& out,int base){
  size_t k=block.find(key+" ");
  if(k==std::string::npos) return false;
  const char* p=block.c_str()+k+key.size()+1;
  char* e=nullptr;
  out=std::strtoull(p,&e,base);
  return e!=p;
}
RomIdentity identifyRomInDat(const std::string& dat,
                             std::uint32_t crc,std::uint64_t size){
  RomIdentity best; best.crc=crc; best.size=size;
  size_t pos=0;
  while(true){
    size_t g=dat.find("game (",pos);
    if(g==std::string::npos) break;
    size_t end=dat.find("\n)",g);
    if(end==std::string::npos) break;
    std::string block=dat.substr(g,end-g);
    pos=end+2;
    unsigned long long dcrc=0,dsize=0;
    if(!numberField(block,"crc",dcrc,16)||dcrc!=crc) continue;
    std::string name=quotedField(block,"name");
    if(name.empty()) continue;
    bool sizeOk=numberField(block,"size",dsize,10)&&dsize==size;
    int conf=sizeOk?100:80;
    if(conf>best.confidence){
      best.matched=true; best.canonical=name;
      best.confidence=conf;
      if(conf==100) break;
    }
  }
  return best;
}
std::string noIntroDatUrl(const std::string& thumbSystem){
  std::string enc;
  for(unsigned char c:thumbSystem){
    if(std::isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~') enc+=(char)c;
    else { char b[4]; std::snprintf(b,sizeof b,"%%%02X",c); enc+=b; }
  }
  return "https://raw.githubusercontent.com/libretro/"
         "libretro-database/master/dat/"+enc+".dat";
}
} // namespace metrone
