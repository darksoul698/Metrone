// Transporte HTTPS: BearSSL sobre socket POSIX (xsdk/XAM no
// console; libc no host p/ teste). Somente https: http puro e
// recusado (OTA/arte nunca em texto puro).
#include "update/https_bearssl.h"
#include <cstdio>
#include <cstring>
#include <ctime>
#include <vector>
#include "net/http.h"
#include "net/http_factory.h"
extern "C" {
#include "bearssl.h"
}
#include "update/trust_anchors.h"
#ifdef METRONE_XSDK
extern "C" {
#include "xsdk/kernel.h"
}
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#else
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif
namespace metrone {
namespace {
int lowRead(void* ctx,unsigned char* buf,size_t len){
  int fd=*(int*)ctx;
  for(;;){
    ssize_t r=::recv(fd,buf,len,0);
    if(r>0) return (int)r;
    return -1;  // fechou, timeout (EAGAIN) ou erro: encerra
  }
}
int lowWrite(void* ctx,const unsigned char* buf,size_t len){
  int fd=*(int*)ctx;
  ssize_t r=::send(fd,buf,len,0);
  return r>0?(int)r:-1;
}
void injectEntropy(br_ssl_engine_context* eng){
  unsigned char seed[64];
#ifdef METRONE_XSDK
  XeCryptRandom(seed,sizeof seed);
#else
  std::FILE* f=std::fopen("/dev/urandom","rb");
  if(f){ (void)std::fread(seed,1,sizeof seed,f); std::fclose(f); }
  else std::memset(seed,0xA5,sizeof seed);
#endif
  br_ssl_engine_inject_entropy(eng,seed,sizeof seed);
}
void setCertTime(br_x509_minimal_context* xc){
  std::uint64_t unixSec=0;
#ifdef METRONE_XSDK
  std::uint64_t ft=0;  // FILETIME: 100ns desde 1601-01-01
  KeQuerySystemTime(&ft);
  const std::uint64_t kEpochDiff=11644473600ull;
  unixSec=ft/10000000ull;
  unixSec=unixSec>kEpochDiff?unixSec-kEpochDiff:0;
#else
  unixSec=(std::uint64_t)std::time(nullptr);
#endif
  if(unixSec>0)
    br_x509_minimal_set_time(xc,
        (std::uint32_t)(719528+unixSec/86400),  // dias desde ano 0
                             (std::uint32_t)(unixSec%86400));
}
int connectHost(const HttpUrl& u,std::string& error,
                int timeoutSec){
  char portText[16];
  std::snprintf(portText,sizeof portText,"%d",u.port);
  addrinfo hints{}; hints.ai_family=AF_INET;
  hints.ai_socktype=SOCK_STREAM;
  addrinfo* res=nullptr;
  int gai=getaddrinfo(u.host.c_str(),portText,&hints,&res);
  if(gai!=0||!res){
    error="DNS falhou p/ "+u.host;
    if(res) freeaddrinfo(res);
    return -1;
  }
  int fd=-1;
  for(addrinfo* ai=res;ai;ai=ai->ai_next){
    fd=::socket(ai->ai_family,ai->ai_socktype,ai->ai_protocol);
    if(fd<0) continue;
    timeval tv{}; tv.tv_sec=timeoutSec>0?timeoutSec:15;
    tv.tv_usec=0;
    setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);
    setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);
    if(::connect(fd,ai->ai_addr,ai->ai_addrlen)==0) break;
    ::close(fd); fd=-1;
  }
  freeaddrinfo(res);
  if(fd<0) error="sem conexao com "+u.host+" (rede/cabo?)";
  return fd;
}
} // namespace
bool HttpsBearSsl::getOnce(const std::string& url,
                           std::vector<std::uint8_t>& out,
                           std::string& redirect,
                           const HttpProgress& progress,
                           std::size_t maxBody,int timeoutSec){
  out.clear(); redirect.clear();
  HttpUrl u=parseHttpUrl(url);
  if(!u.valid||!u.tls){
    error_="URL recusada (so https): "+url;
    return false;
  }
  std::printf("metrone: https GET %s%s\n",u.host.c_str(),
              u.path.c_str());
  int fd=connectHost(u,error_,timeoutSec);
  if(fd<0){ std::printf("metrone: %s\n",error_.c_str()); return false; }
  br_ssl_client_context sc;
  br_x509_minimal_context xc;
  br_ssl_client_init_full(&sc,&xc,TAs,TAs_NUM);
  setCertTime(&xc);
  unsigned char iobuf[BR_SSL_BUFSIZE_BIDI];
  br_ssl_engine_set_buffer(&sc.eng,iobuf,sizeof iobuf,1);
  injectEntropy(&sc.eng);
  if(!br_ssl_client_reset(&sc,u.host.c_str(),0)){
    error_="TLS nao iniciou p/ "+u.host;
    ::close(fd); return false;
  }
  br_sslio_context io;
  br_sslio_init(&io,&sc.eng,lowRead,&fd,lowWrite,&fd);
  std::string req="GET "+u.path+" HTTP/1.1\r\nHost: "+u.host+
      "\r\nUser-Agent: Metrone/0.1 (Xbox 360; uso pessoal)\r\n"
      "Accept: */*\r\nAccept-Encoding: identity\r\n"
      "Connection: close\r\n\r\n";
  bool ok=br_sslio_write_all(&io,req.data(),req.size())==0&&
          br_sslio_flush(&io)==0;
  HttpResponseParser parser(maxBody);
  if(ok){
    unsigned char buf[8192];
    for(;;){
      int r=br_sslio_read(&io,buf,sizeof buf);
      if(r<0) break;
      if(!parser.feed(buf,(std::size_t)r)) break;
      if(progress)
        progress(parser.body().size(),parser.expected());
      if(parser.done()) break;
    }
    if(!parser.done()) parser.finish();
  }
  int sslErr=br_ssl_engine_last_error(&sc.eng);
  br_sslio_close(&io);
  ::close(fd);
  status_=parser.status();
  // Servidor que fecha sem close_notify gera BR_ERR_IO depois
  // do corpo completo: resposta completa manda, nao o erro.
  if(!ok||(sslErr!=0&&!parser.done())){
    char b[160];
    std::snprintf(b,sizeof b,
        "TLS falhou p/ %s (erro BearSSL %d; confira rede e "
        "data/hora do console)",u.host.c_str(),sslErr);
    error_=b;
    std::printf("metrone: %s\n",error_.c_str());
    return false;
  }
  if(parser.error()){
    error_="resposta invalida ou grande demais de "+u.host;
    std::printf("metrone: %s\n",error_.c_str());
    return false;
  }
  if(status_>=300&&status_<400&&!parser.location().empty()){
    redirect=resolveRedirect(url,parser.location());
    return true;
  }
  if(status_!=200){
    error_="HTTP "+std::to_string(status_)+" em "+u.host+u.path;
    std::printf("metrone: %s\n",error_.c_str());
    return false;
  }
  if(!parser.done()){
    error_="download truncado de "+u.host;
    return false;
  }
  out=parser.body();
  std::printf("metrone: https %s -> %u bytes\n",u.host.c_str(),
              (unsigned)out.size());
  return true;
}
bool HttpsBearSsl::get(const std::string& url,
                       std::vector<std::uint8_t>& out,
                       const HttpProgress& progress,
                       std::size_t maxBody,int timeoutSec){
  error_.clear(); status_=0;
  std::string current=url;
  for(int hop=0;hop<6;hop++){
    std::string redirect;
    if(!getOnce(current,out,redirect,progress,maxBody,
                timeoutSec))
      return false;
    if(redirect.empty()) return true;
    std::printf("metrone: redirect -> %s\n",redirect.c_str());
    current=redirect;
  }
  error_="redirect demais";
  return false;
}
std::unique_ptr<IHttpClient> createHttpsClient(){
  return std::make_unique<HttpsBearSsl>();
}
} // namespace metrone
