// Testes do OTA: semver, JSON de releases, SHA-256, maquina de
// estados com falha e rollback. Fakes em memoria, sem rede/xsdk.
#include <cstdio>
#include <map>
#include "config/config.h"
#include "update/ota.h"
#include "update/version.h"
using namespace metrone;
static int failures=0;
#define CHECK(c) do{ if(!(c)){ std::printf("FALHOU %s:%d %s\n",__FILE__,__LINE__,#c); failures++; } }while(0)

struct FakeHttp : IHttpClient {
  std::map<std::string,std::vector<std::uint8_t>> routes;
  bool get(const std::string& url,std::vector<std::uint8_t>& out,
           const HttpProgress&,std::size_t,int,
           const HttpCancel&) override {
    auto it=routes.find(url); if(it==routes.end()) return false;
    out=it->second; return true;
  }
};
struct FakeFiles : IFileStore {
  std::map<std::string,std::vector<std::uint8_t>> fs;
  bool read(const std::string& p,std::vector<std::uint8_t>& o) override {
    auto it=fs.find(p); if(it==fs.end()) return false; o=it->second; return true; }
  bool write(const std::string& p,const std::vector<std::uint8_t>& d) override {
    fs[p]=d; return true; }
  bool rename(const std::string& a,const std::string& b) override {
    auto it=fs.find(a); if(it==fs.end()) return false;
    fs[b]=it->second; fs.erase(it); return true; }
  bool remove(const std::string& p) override { return fs.erase(p)>0; }
  bool exists(const std::string& p) override { return fs.count(p)>0; }
};
struct FakeLauncher : ILauncher {
  std::string last;
  bool launch(const std::string& p) override { last=p; return true; }
};
static std::vector<std::uint8_t> bytes(const std::string& s){
  return std::vector<std::uint8_t>(s.begin(),s.end()); }

int main(){
  // Semver
  CHECK(isNewer("v0.2.0","0.1.0"));
  CHECK(!isNewer("0.1.0","0.1.0"));
  CHECK(!isNewer("0.1.0-beta.1","0.1.0"));
  CHECK(isNewer("0.2.0-beta.2","0.2.0-beta.1"));
  CHECK(isNewer("1.0.0","0.9.9"));
  CHECK(!parseVersion("lixo").valid);
  // SHA-256 conhecido ("abc")
  Sha256Hasher hasher;
  CHECK(hasher.hexDigest(bytes("abc"))==
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  CHECK(parseSha256File("BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD  Metrone.xex\n")
        =="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  // JSON de releases realista (formato da API do GitHub)
  std::string payload="XEX-NOVO";
  std::string sha=hasher.hexDigest(bytes(payload))+"  Metrone.xex\n";
  std::string json=
    "[{\"tag_name\":\"v0.3.0-beta.1\",\"name\":\"beta\",\"body\":\"teste\","
    "\"draft\":false,\"prerelease\":true,\"assets\":["
    "{\"name\":\"Metrone.xex\",\"size\":8,\"browser_download_url\":\"https://x/beta.xex\"},"
    "{\"name\":\"Metrone.xex.sha256\",\"size\":80,\"browser_download_url\":\"https://x/beta.sha\"}]},"
    "{\"tag_name\":\"v0.2.0\",\"name\":\"Metrone 0.2.0\",\"body\":\"estante\\nzoom\","
    "\"draft\":false,\"prerelease\":false,\"assets\":["
    "{\"name\":\"Metrone.xex\",\"size\":8,\"browser_download_url\":\"https://x/Metrone.xex\"},"
    "{\"name\":\"Metrone.xex.sha256\",\"size\":80,\"browser_download_url\":\"https://x/Metrone.xex.sha256\"}]}]";
  auto releases=parseReleasesJson(json);
  CHECK(releases.size()==2);
  CHECK(releases[1].tag=="v0.2.0"&&releases[1].assets.size()==2);
  CHECK(releases[1].notes=="estante\nzoom");
  CHECK(pickRelease(releases,OtaChannel::Stable,"0.1.0")==1);
  CHECK(pickRelease(releases,OtaChannel::Beta,"0.1.0")==0);
  CHECK(pickRelease(releases,OtaChannel::Stable,"0.2.0")==-1);
  // Config OTA
  Config cfg=parseConfig("ota_canal=beta\nota_automatico=1\nota_repo=eu/Metrone\n");
  CHECK(cfg.otaChannel==1&&cfg.otaAutomatic&&cfg.otaRepo=="eu/Metrone");
  CHECK(parseConfig(serializeConfig(cfg)).otaRepo=="eu/Metrone");
  // Fluxo feliz: check -> download -> apply -> boot ok
  FakeHttp http; FakeFiles files; FakeLauncher launcher;
  http.routes[releasesApiUrl("darksoul698/Metrone")]=bytes(json);
  http.routes["https://x/Metrone.xex"]=bytes(payload);
  http.routes["https://x/Metrone.xex.sha256"]=bytes(sha);
  files.fs["game:/default.xex"]=bytes("XEX-VELHO");
  OtaUpdater ota(http,files,launcher,hasher,OtaConfig{});
  CHECK(ota.check("0.1.0")&&ota.state()==OtaState::Available);
  CHECK(ota.available()&&ota.available()->tag=="v0.2.0");
  CHECK(!ota.download(false));            // sem confirmacao nao baixa
  ota.reset();
  CHECK(ota.check("0.1.0"));
  CHECK(ota.download(true)&&ota.state()==OtaState::Ready);
  CHECK(!ota.apply(true,true));           // durante jogo, nunca
  ota.reset(); CHECK(ota.check("0.1.0")); CHECK(ota.download(true));
  CHECK(ota.apply(true,false)&&ota.state()==OtaState::Done);
  CHECK(files.fs["game:/default.xex"]==bytes(payload));
  CHECK(files.fs["game:/default.xex.bak"]==bytes("XEX-VELHO"));
  CHECK(ota.bootPending());
  ota.markBootOk(); CHECK(!ota.bootPending());
  // Hash errado: descarta e nao aplica
  http.routes["https://x/Metrone.xex"]=bytes("ADULTERADO");
  OtaUpdater ota2(http,files,launcher,hasher,OtaConfig{});
  CHECK(ota2.check("0.1.0"));
  CHECK(!ota2.download(true)&&ota2.state()==OtaState::Failed);
  CHECK(files.fs["game:/default.xex"]==bytes(payload));
  // Rollback: marcador pendente + backup restaura a versao anterior
  files.fs["game:/ota_boot_pending.txt"]=bytes("v0.2.0\n");
  OtaUpdater ota3(http,files,launcher,hasher,OtaConfig{});
  CHECK(ota3.rollbackIfNeeded());
  CHECK(files.fs["game:/default.xex"]==bytes("XEX-VELHO"));
  CHECK(!ota3.bootPending());
  if(failures){ std::printf("%d teste(s) OTA falharam\n",failures); return 1; }
  std::printf("testes OTA passaram\n");
  return 0;
}
