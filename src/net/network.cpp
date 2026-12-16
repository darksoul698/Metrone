#include "net/network.h"
#include <cstdio>
namespace metrone {
Ipv4 parseIpv4(const std::string& s){
  Ipv4 ip; int a,b,c,d; char tail;
  if(std::sscanf(s.c_str(),"%d.%d.%d.%d%c",&a,&b,&c,&d,&tail)!=4) return ip;
  int v[4]={a,b,c,d};
  for(int x:v) if(x<0||x>255) return ip;
  ip.a=a;ip.b=b;ip.c=c;ip.d=d;ip.valid=true; return ip;
}
std::string formatIpv4(const Ipv4& ip){
  char buf[16]; std::snprintf(buf,sizeof buf,"%d.%d.%d.%d",ip.a,ip.b,ip.c,ip.d);
  return buf;
}
bool NetworkConfig::validate(std::string& error) const {
  if(automatic&&!pppoe) return true;
  if(pppoe&&pppoeUser.empty()){error="PPPoE sem usuario";return false;}
  if(!automatic){
    if(!address.valid){error="IP invalido";return false;}
    if(!mask.valid){error="Mascara invalida";return false;}
    if(!gateway.valid){error="Gateway invalido";return false;}
    if(!dns1.valid){error="DNS invalido";return false;}
  }
  return true;
}
std::string NetworkStatus::summary() const {
  if(!linkActive) return "sem rede";
  return address.valid?formatIpv4(address):"obtendo endereco...";
}
} // namespace metrone
