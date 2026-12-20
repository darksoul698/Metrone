// Transporte HTTPS fatiado: BearSSL (engine manual, sem ssio
// bloqueante) sobre socket nao-bloqueante. step(budgetMs) nunca
// segura a thread principal alem do orcamento: a interface
// desenha, le o pad (B cancela) e o botao Xbox continua vivo.
// timeoutSec e teto TOTAL do download (DNS+connect+TLS+corpo+
// redirects); leitura lenta nao renova prazo. DNS e cacheado por
// host (getaddrinfo e a unica chamada sem fatiamento; logada).
#include "update/https_bearssl.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <vector>
#include "net/http.h"
#include "net/http_factory.h"
extern "C" {
#include "bearssl.h"
}
#include "update/trust_anchors.h"
#include <fcntl.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>
#ifdef METRONE_XSDK
extern "C" {
#include "xsdk/kernel.h"
}
#endif
namespace metrone {
namespace {
using Clock=std::chrono::steady_clock;
long long msSince(Clock::time_point t){
  return std::chrono::duration_cast<std::chrono::milliseconds>(
      Clock::now()-t).count();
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
  std::uint64_t ft=0;
  KeQuerySystemTime(&ft);
  const std::uint64_t kEpochDiff=11644473600ull;
  unixSec=ft/10000000ull;
  unixSec=unixSec>kEpochDiff?unixSec-kEpochDiff:0;
#else
  unixSec=(std::uint64_t)std::time(nullptr);
#endif
  if(unixSec>0)
    br_x509_minimal_set_time(xc,
        (std::uint32_t)(719528+unixSec/86400),
        (std::uint32_t)(unixSec%86400));
}
// Cache DNS por host: candidatos de capa reusam o mesmo host;
// getaddrinfo repetido em rede ruim somava minutos.
std::map<std::string,sockaddr_in>& dnsCache(){
  static std::map<std::string,sockaddr_in> c; return c;
}
bool resolveHost(const HttpUrl& u,sockaddr_in& out,
                 std::string& error,long long& dnsMs){
  auto it=dnsCache().find(u.host);
  if(it!=dnsCache().end()){ out=it->second; dnsMs=0; }
  else {
    auto t0=Clock::now();
    char portText[16];
    std::snprintf(portText,sizeof portText,"%d",u.port);
    addrinfo hints{}; hints.ai_family=AF_INET;
    hints.ai_socktype=SOCK_STREAM;
    addrinfo* res=nullptr;
    int gai=getaddrinfo(u.host.c_str(),portText,&hints,&res);
    dnsMs=msSince(t0);
    if(gai!=0||!res){
      error="DNS falhou p/ "+u.host;
      if(res) freeaddrinfo(res);
      return false;
    }
    out=*(sockaddr_in*)res->ai_addr;
    freeaddrinfo(res);
    dnsCache()[u.host]=out;
  }
  out.sin_port=htons((unsigned short)u.port);
  return true;
}

class HttpsJob : public IHttpJob {
 public:
  HttpsJob(std::string url,std::size_t maxBody,int timeoutSec)
      :url_(std::move(url)),maxBody_(maxBody),
       deadlineMs_((timeoutSec>0?timeoutSec:15)*1000LL),
       parser_(maxBody),start_(Clock::now()){}
  ~HttpsJob() override { closeFd(); }
  void cancel() override { cancelled_=true; }
  std::size_t received() const override {
    return parser_.body().size(); }
  const std::vector<std::uint8_t>& body() const override {
    return body_; }
  std::string lastError() const override { return error_; }
  int lastStatus() const override { return status_; }

  State step(int budgetMs,int waitMs=0) override {
    if(state_==State::Done||state_==State::Failed||
       state_==State::Cancelled) return state_;
    if(cancelled_) return finish(State::Cancelled,"cancelado");
    if(msSince(start_)>deadlineMs_)
      return finish(State::Failed,
          "tempo esgotado ("+std::to_string(deadlineMs_/1000)+
          "s) em "+host_);
    auto sliceStart=Clock::now();
    bool waited=false;
    for(;;){
      if(cancelled_) return finish(State::Cancelled,"cancelado");
      if(msSince(start_)>deadlineMs_)
        return finish(State::Failed,"tempo esgotado em "+host_);
      bool progress=false;
      switch(phase_){
        case Phase::Start: progress=startHop(); break;
        case Phase::Connect: progress=pollConnect(); break;
        case Phase::Tls: progress=pumpTls(); break;
      }
      if(state_!=State::Running) return state_;
      if(progress){
        if(msSince(sliceStart)>=budgetMs) return state_;
        continue;
      }
      // Would-block: espera no maximo waitMs (0 no quadro da UI;
      // caminho sincrono espera um pouco p/ nao girar CPU).
      if(waitMs>0&&!waited&&fd_>=0){
        waited=true;
        fd_set rf,wf; FD_ZERO(&rf); FD_ZERO(&wf);
        FD_SET(fd_,&rf); FD_SET(fd_,&wf);
        timeval tv{}; tv.tv_usec=waitMs*1000;
        ::select(fd_+1,&rf,&wf,nullptr,&tv);
        continue;
      }
      return state_;
    }
  }

 private:
  enum class Phase { Start, Connect, Tls };
  void closeFd(){ if(fd_>=0){ ::close(fd_); fd_=-1; } }
  State finish(State s,const std::string& err){
    if(s!=State::Done) error_=err;
    state_=s; closeFd();
    std::printf("metrone: https %s %s em %lld ms (dns %lld, "
        "connect %lld, %u bytes)%s%s\n",host_.c_str(),
        s==State::Done?"ok":s==State::Cancelled?"cancelado"
        :"falhou",msSince(start_),dnsMs_,connectMs_,
        (unsigned)parser_.body().size(),
        err.empty()?"":" - ",err.c_str());
    return state_;
  }
  bool startHop(){
    HttpUrl u=parseHttpUrl(url_);
    if(!u.valid||!u.tls){
      finish(State::Failed,"URL recusada (so https): "+url_);
      return true;
    }
    host_=u.host; path_=u.path;
    sockaddr_in addr{};
    if(!resolveHost(u,addr,error_,dnsMs_)){
      finish(State::Failed,error_); return true;
    }
    fd_=::socket(AF_INET,SOCK_STREAM,0);
    if(fd_<0){ finish(State::Failed,"socket falhou"); return true; }
    int flags=fcntl(fd_,F_GETFL,0);
    fcntl(fd_,F_SETFL,flags|O_NONBLOCK);
    connectStart_=Clock::now();
    int r=::connect(fd_,(sockaddr*)&addr,sizeof addr);
    if(r==0){ beginTls(); return true; }
    if(errno!=EINPROGRESS){
      finish(State::Failed,"sem conexao com "+host_);
      return true;
    }
    phase_=Phase::Connect;
    return true;
  }
  bool pollConnect(){
    fd_set wf; FD_ZERO(&wf); FD_SET(fd_,&wf);
    timeval tv{};  // poll imediato, sem bloquear o quadro
    int r=::select(fd_+1,nullptr,&wf,nullptr,&tv);
    if(r<=0) return false;
    int err=0; socklen_t len=sizeof err;
    getsockopt(fd_,SOL_SOCKET,SO_ERROR,&err,&len);
    connectMs_=msSince(connectStart_);
    if(err!=0){
      finish(State::Failed,"sem conexao com "+host_+
             " (rede/cabo?)");
      return true;
    }
    beginTls();
    return true;
  }
  void beginTls(){
    br_ssl_client_init_full(&sc_,&xc_,TAs,TAs_NUM);
    setCertTime(&xc_);
    br_ssl_engine_set_buffer(&sc_.eng,iobuf_,sizeof iobuf_,1);
    injectEntropy(&sc_.eng);
    if(!br_ssl_client_reset(&sc_,host_.c_str(),0)){
      finish(State::Failed,"TLS nao iniciou p/ "+host_);
      return;
    }
    req_="GET "+path_+" HTTP/1.1\r\nHost: "+host_+
        "\r\nUser-Agent: Metrone/0.1 (Xbox 360; uso pessoal)\r\n"
        "Accept: */*\r\nAccept-Encoding: identity\r\n"
        "Connection: close\r\n\r\n";
    reqSent_=0;
    parser_=HttpResponseParser(maxBody_);
    phase_=Phase::Tls;
  }
  // Um passo do motor TLS; true = avancou, false = would-block.
  bool pumpTls(){
    unsigned st=br_ssl_engine_current_state(&sc_.eng);
    if(st&BR_SSL_SENDREC){
      size_t len=0;
      unsigned char* buf=
          br_ssl_engine_sendrec_buf(&sc_.eng,&len);
      ssize_t r=::send(fd_,buf,len,0);
      if(r>0){ br_ssl_engine_sendrec_ack(&sc_.eng,(size_t)r);
               return true; }
      if(r<0&&(errno==EAGAIN||errno==EWOULDBLOCK)) return false;
      return tlsFail();
    }
    if(st&BR_SSL_RECVREC){
      size_t len=0;
      unsigned char* buf=
          br_ssl_engine_recvrec_buf(&sc_.eng,&len);
      ssize_t r=::recv(fd_,buf,len,0);
      if(r>0){ br_ssl_engine_recvrec_ack(&sc_.eng,(size_t)r);
               return true; }
      if(r==0){  // servidor fechou: corpo completo manda
        if(parser_.done()) return complete();
        parser_.finish();
        if(parser_.done()) return complete();
        return tlsFail();
      }
      if(errno==EAGAIN||errno==EWOULDBLOCK) return false;
      if(parser_.done()) return complete();
      return tlsFail();
    }
    if(st&BR_SSL_SENDAPP){
      if(reqSent_>=req_.size()){
        br_ssl_engine_flush(&sc_.eng,0);
        return true;
      }
      size_t len=0;
      unsigned char* buf=
          br_ssl_engine_sendapp_buf(&sc_.eng,&len);
      size_t n=std::min(len,req_.size()-reqSent_);
      std::memcpy(buf,req_.data()+reqSent_,n);
      br_ssl_engine_sendapp_ack(&sc_.eng,n);
      reqSent_+=n;
      if(reqSent_>=req_.size()) br_ssl_engine_flush(&sc_.eng,0);
      return true;
    }
    if(st&BR_SSL_RECVAPP){
      size_t len=0;
      unsigned char* buf=
          br_ssl_engine_recvapp_buf(&sc_.eng,&len);
      if(len==0) return false;
      bool ok=parser_.feed(buf,len);
      br_ssl_engine_recvapp_ack(&sc_.eng,len);
      if(!ok||parser_.error()){
        finish(State::Failed,
            "resposta invalida ou grande demais de "+host_);
        return true;
      }
      if(parser_.done()) return complete();
      return true;
    }
    // Sem flags: fechado ou erro.
    if(parser_.done()) return complete();
    return tlsFail();
  }
  bool tlsFail(){
    int e=br_ssl_engine_last_error(&sc_.eng);
    char b[192];
    std::snprintf(b,sizeof b,
        "TLS falhou p/ %s (erro BearSSL %d; confira rede e "
        "data/hora do console)",host_.c_str(),e);
    finish(State::Failed,b);
    return true;
  }
  bool complete(){
    status_=parser_.status();
    if(status_>=300&&status_<400&&!parser_.location().empty()){
      if(++hops_>6){
        finish(State::Failed,"redirect demais");
        return true;
      }
      url_=resolveRedirect(url_,parser_.location());
      closeFd(); phase_=Phase::Start;
      std::printf("metrone: redirect -> %s\n",url_.c_str());
      return true;
    }
    if(status_!=200){
      finish(State::Failed,"HTTP "+std::to_string(status_)+
             " em "+host_+path_);
      return true;
    }
    body_=parser_.body();
    finish(State::Done,"");
    return true;
  }

  std::string url_,host_,path_,req_,error_;
  std::size_t maxBody_;
  long long deadlineMs_;
  HttpResponseParser parser_;
  std::vector<std::uint8_t> body_;
  Clock::time_point start_,connectStart_;
  long long dnsMs_=0,connectMs_=0;
  int fd_=-1,status_=0,hops_=0;
  size_t reqSent_=0;
  bool cancelled_=false;
  State state_=State::Running;
  Phase phase_=Phase::Start;
  br_ssl_client_context sc_{};
  br_x509_minimal_context xc_{};
  unsigned char iobuf_[BR_SSL_BUFSIZE_BIDI];
};
} // namespace

std::unique_ptr<IHttpJob> HttpsBearSsl::startJob(
    const std::string& url,std::size_t maxBody,int timeoutSec){
  return std::make_unique<HttpsJob>(url,maxBody,timeoutSec);
}
bool HttpsBearSsl::get(const std::string& url,
                       std::vector<std::uint8_t>& out,
                       const HttpProgress& progress,
                       std::size_t maxBody,int timeoutSec,
                       const HttpCancel& cancel){
  error_.clear(); status_=0;
  auto job=startJob(url,maxBody,timeoutSec);
  for(;;){
    if(cancel&&cancel()) job->cancel();
    auto st=job->step(50,50);
    // Progresso/redesenho a cada fatia, mesmo sem bytes novos:
    // nenhuma espera longa sem present (botao Xbox vivo).
    if(progress) progress(job->received(),0);
    if(st==IHttpJob::State::Done){
      out=job->body(); status_=job->lastStatus();
      return true;
    }
    if(st!=IHttpJob::State::Running){
      error_=job->lastError(); status_=job->lastStatus();
      return false;
    }
  }
}
std::unique_ptr<IHttpClient> createHttpsClient(){
  return std::make_unique<HttpsBearSsl>();
}
} // namespace metrone
