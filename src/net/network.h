#pragma once
// Tela de rede NOVA (o Series360 nao configura rede). Modelo portavel;
// a aplicacao no console usa XnpLoad/SaveConfigParams + XnpConfig via
// imports XAM por ordinal no xsdk (ver platform/xsdk, TODO M4).
#include <string>
namespace metrone {
struct Ipv4 { int a=0,b=0,c=0,d=0; bool valid=false; };
Ipv4 parseIpv4(const std::string& s);
std::string formatIpv4(const Ipv4& ip);
struct NetworkConfig {
  bool automatic=true;          // DHCP
  Ipv4 address, mask, gateway, dns1, dns2;
  bool pppoe=false;
  std::string pppoeUser;        // senha nunca em config/log
  std::string wifiSsid;         // vazio = cabo
  bool validate(std::string& error) const;
};
struct NetworkStatus {
  bool linkActive=false;
  Ipv4 address;
  std::string summary() const;
};
// Implementado na camada platform (xsdk/XAM). Aqui so a interface.
struct INetworkBackend {
  virtual ~INetworkBackend()=default;
  virtual bool load(NetworkConfig& out)=0;        // XnpLoadConfigParams
  virtual bool save(const NetworkConfig& cfg)=0;  // XnpSaveConfigParams
  virtual bool apply()=0;                          // XnpConfig
  virtual NetworkStatus status()=0;
  virtual bool testConnection(std::string& detail)=0;
};
} // namespace metrone
