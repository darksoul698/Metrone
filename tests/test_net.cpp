// Rede: parse HTTP/URL, candidatos/URLs libretro, DAT e download
// com HTTP fake (mock). O transporte TLS real e testado contra
// servidor local fora da suite (docs/REDE.md).
#include <cstdio>
#include <map>
#include "net/http.h"
#include "net/libretro.h"
using namespace metrone;
static int failures=0;
#define CHECK(c) do{ if(!(c)){ std::printf("FALHOU %s:%d %s\n",__FILE__,__LINE__,#c); failures++; } }while(0)
struct FakeHttp : IHttpClient {
  std::map<std::string,std::vector<std::uint8_t>> routes;
  int calls=0;
  bool get(const std::string& url,std::vector<std::uint8_t>& out,
           const HttpProgress&,std::size_t,int,
           const HttpCancel&) override {
    calls++;
    auto it=routes.find(url);
    if(it==routes.end()){ err_="HTTP 404"; status_=404; return false; }
    out=it->second; status_=200; return true;
  }
  std::string lastError() const override { return err_; }
  int lastStatus() const override { return status_; }
  std::string err_; int status_=0;
};
struct FakeFiles : IStateFiles {
  std::map<std::string,std::string> fs;
  bool readText(const std::string& p,std::string& o) override {
    auto it=fs.find(p); if(it==fs.end()) return false;
    o=it->second; return true; }
  bool writeText(const std::string& p,const std::string& t) override {
    fs[p]=t; return true; }
  bool exists(const std::string& p) override { return fs.count(p)>0; }
  bool ensureDir(const std::string&) override { return true; }
};
static std::vector<std::uint8_t> bytes(const std::string& s){
  return {s.begin(),s.end()}; }
static std::vector<std::uint8_t> png(){
  std::vector<std::uint8_t> d={0x89,'P','N','G',13,10,26,10};
  d.resize(64,7); return d; }
int main(){
  // URL/redirect/encode
  HttpUrl u=parseHttpUrl("https://raw.githubusercontent.com/a/b.png?x=1");
  CHECK(u.valid&&u.tls&&u.host=="raw.githubusercontent.com"&&
        u.port==443&&u.path=="/a/b.png?x=1");
  CHECK(!parseHttpUrl("ftp://x/y").valid);
  CHECK(resolveRedirect("https://github.com/a/b","/c/d")==
        "https://github.com/c/d");
  CHECK(resolveRedirect("https://github.com/a/b","c")==
        "https://github.com/a/c");
  CHECK(percentEncode("Vectorman (USA, Europe)")==
        "Vectorman%20%28USA%2C%20Europe%29");
  // Parser: content-length, chunked, redirect, truncado
  {
    HttpResponseParser p;
    std::string r="HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello";
    CHECK(p.feed((const std::uint8_t*)r.data(),r.size()));
    CHECK(p.done()&&p.status()==200&&p.body().size()==5);
  }
  {
    HttpResponseParser p;
    std::string r="HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n"
                  "5\r\nhello\r\n6\r\n world\r\n0\r\n\r\n";
    for(char c:r) p.feed((const std::uint8_t*)&c,1);
    CHECK(p.done()&&std::string(p.body().begin(),p.body().end())==
          "hello world");
  }
  {
    HttpResponseParser p;
    std::string r="HTTP/1.1 302 Found\r\nLocation: https://x/y\r\n"
                  "Content-Length: 0\r\n\r\n";
    p.feed((const std::uint8_t*)r.data(),r.size());
    CHECK(p.status()==302&&p.location()=="https://x/y"&&p.done());
  }
  {
    HttpResponseParser p(4);
    std::string r="HTTP/1.1 200 OK\r\nContent-Length: 99\r\n\r\n";
    CHECK(!p.feed((const std::uint8_t*)r.data(),r.size())&&p.error());
  }
  // Candidatos/URLs libretro (Vectorman.SMD -> USA, Europe)
  auto names=libretroNameCandidates(
      "Vectorman","Hdd1:\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD");
  CHECK(names.size()>=3&&names[0]=="Vectorman");
  bool hasUsaEu=false;
  for(auto& n:names) if(n=="Vectorman (USA, Europe)") hasUsaEu=true;
  CHECK(hasUsaEu);
  auto urls=libretroThumbUrls("Sega - Mega Drive - Genesis",
                              "Named_Boxarts",names);
  bool rawOk=false;
  for(auto& x:urls)
    if(x=="https://raw.githubusercontent.com/libretro-thumbnails/"
          "Sega_-_Mega_Drive_-_Genesis/master/Named_Boxarts/"
          "Vectorman%20%28USA%2C%20Europe%29.png") rawOk=true;
  CHECK(rawOk);
  // DAT metadat
  std::string dat=
    "game (\n\tcomment \"Vectorman (USA, Europe) (Beta 1)\"\n"
    "\tdeveloper \"Errado\"\n\trom ( crc 1 )\n)\n\n"
    "game (\n\tcomment \"Vectorman (USA, Europe)\"\n"
    "\tdeveloper \"BlueSky Software\"\n\trom ( crc 2 )\n)\n";
  CHECK(parseDatField(dat,"developer",names)=="BlueSky Software");
  // Download completo com mock + cache (2a vez nao baixa capa)
  FakeHttp http; FakeFiles files; Paths paths("game:\\");
  Game g; g.name="Vectorman"; g.systemId="genesis";
  g.path="Hdd1:\\Apps\\Salvia360\\roms\\Genesis\\Vectorman.SMD";
  g.titleId=0x4D5469DB;
  for(auto& x:urls) http.routes[x]=png();
  for(const char* kind:{"Named_Snaps","Named_Titles"})
    for(auto& x:libretroThumbUrls("Sega - Mega Drive - Genesis",
                                  kind,names))
      http.routes[x]=png();
  http.routes[libretroDatUrl("developer",
      "Sega - Mega Drive - Genesis")]=bytes(dat);
  http.routes[libretroDatUrl("publisher",
      "Sega - Mega Drive - Genesis")]=bytes(
      "game (\n\tcomment \"Vectorman (USA, Europe)\"\n"
      "\tpublisher \"Sega\"\n)\n");
  http.routes[libretroDatUrl("releaseyear",
      "Sega - Mega Drive - Genesis")]=bytes(
      "game (\n\tcomment \"Vectorman (USA, Europe)\"\n"
      "\treleaseyear \"1995\"\n)\n");
  http.routes[libretroDatUrl("genre",
      "Sega - Mega Drive - Genesis")]=bytes(
      "game (\n\tcomment \"Vectorman (USA, Europe)\"\n"
      "\tgenre \"Platform\"\n)\n");
  LibretroArtResult r=downloadLibretroArt(http,files,paths,g);
  CHECK(r.ok&&!r.coverPath.empty()&&!r.backgroundPath.empty());
  CHECK(r.description.find("BlueSky")!=std::string::npos&&
        r.description.find("1995")!=std::string::npos);
  CHECK(files.exists(r.coverPath));
  int calls1=http.calls;
  LibretroArtResult r2=downloadLibretroArt(http,files,paths,g);
  CHECK(r2.ok&&http.calls==calls1);  // tudo em cache
  // Falha honesta sem rede
  FakeHttp dead; FakeFiles files2;
  LibretroArtResult r3=downloadLibretroArt(dead,files2,paths,g);
  CHECK(!r3.ok&&r3.coverPath.empty());
  // Fundo sob demanda: snaps pelo nome, cache fundos/<tid>.png,
  // 2a vez sem rede; sem arte grava cache de falha.
  {
    FakeHttp h2; FakeFiles f2;
    for(auto& x:libretroThumbUrls("Sega - Mega Drive - Genesis",
                                  "Named_Snaps",names))
      h2.routes[x]=png();
    LibretroArtResult bg=downloadLibretroBackground(
        h2,f2,paths,g);
    CHECK(bg.ok&&bg.backgroundPath.find("fundos")!=
          std::string::npos);
    int c2=h2.calls;
    LibretroArtResult bg2=downloadLibretroBackground(
        h2,f2,paths,g);
    CHECK(bg2.ok&&h2.calls==c2);
    FakeHttp dead2; FakeFiles f3;
    LibretroArtResult bg3=downloadLibretroBackground(
        dead2,f3,paths,g);
    CHECK(!bg3.ok&&bg3.backgroundPath.empty());
    int c3=dead2.calls;
    LibretroArtResult bg4=downloadLibretroBackground(
        dead2,f3,paths,g);
    CHECK(!bg4.ok&&dead2.calls==c3);  // cache de falha
    CHECK(c3<=4);  // teto de tentativas do fundo
    // Arte completa sem rede: orcamento global de tentativas
    // (antes: 8/tipo x 4 tipos + DATs = minutos de interface).
    FakeHttp dead3; FakeFiles f4;
    LibretroArtResult rr=downloadLibretroArt(dead3,f4,paths,g);
    CHECK(!rr.ok&&dead3.calls<=12);
  }
  if(failures){ std::printf("%d falha(s)\n",failures); return 1; }
  std::printf("test_net OK\n");
  return 0;
}
