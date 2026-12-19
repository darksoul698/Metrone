#include "net/http.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
namespace metrone {
static std::string lower(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
static std::string trim(const std::string& s){
  size_t a=0,b=s.size();
  while(a<b&&std::isspace((unsigned char)s[a])) a++;
  while(b>a&&std::isspace((unsigned char)s[b-1])) b--;
  return s.substr(a,b-a);
}
HttpUrl parseHttpUrl(const std::string& url){
  HttpUrl u;
  size_t p=url.find("://");
  if(p==std::string::npos) return u;
  std::string scheme=lower(url.substr(0,p));
  if(scheme!="https"&&scheme!="http") return u;
  u.tls=scheme=="https";
  u.port=u.tls?443:80;
  std::string rest=url.substr(p+3);
  size_t slash=rest.find('/');
  std::string authority=slash==std::string::npos?rest
                                                 :rest.substr(0,slash);
  u.path=slash==std::string::npos?"/":rest.substr(slash);
  if(u.path.empty()) u.path="/";
  size_t at=authority.rfind('@');
  if(at!=std::string::npos) authority=authority.substr(at+1);
  size_t colon=authority.rfind(':');
  if(colon!=std::string::npos){
    u.port=std::atoi(authority.substr(colon+1).c_str());
    authority=authority.substr(0,colon);
    if(u.port<=0||u.port>65535) return HttpUrl();
  }
  u.host=lower(authority);
  if(u.host.empty()||u.host.find(' ')!=std::string::npos)
    return HttpUrl();
  u.valid=true;
  return u;
}
std::string resolveRedirect(const std::string& base,
                            const std::string& location){
  std::string loc=trim(location);
  if(loc.empty()) return base;
  if(loc.find("://")!=std::string::npos) return loc;
  HttpUrl b=parseHttpUrl(base);
  if(!b.valid) return loc;
  std::string origin=(b.tls?"https://":"http://")+b.host;
  if(b.port!=(b.tls?443:80)) origin+=":"+std::to_string(b.port);
  if(loc.rfind("//",0)==0) return (b.tls?"https:":"http:")+loc;
  if(loc[0]=='/') return origin+loc;
  std::string dir=b.path;
  size_t q=dir.find('?');
  if(q!=std::string::npos) dir=dir.substr(0,q);
  size_t s=dir.rfind('/');
  dir=s==std::string::npos?"/":dir.substr(0,s+1);
  return origin+dir+loc;
}
std::string percentEncode(const std::string& segment){
  static const char* hex="0123456789ABCDEF";
  std::string out;
  for(unsigned char c:segment){
    bool ok=std::isalnum(c)||c=='-'||c=='.'||c=='_'||c=='~';
    if(ok) out+=(char)c;
    else { out+='%'; out+=hex[c>>4]; out+=hex[c&15]; }
  }
  return out;
}
bool HttpResponseParser::parseHeaders(){
  size_t end=head_.find("\r\n\r\n");
  size_t sepLen=4;
  if(end==std::string::npos){ end=head_.find("\n\n"); sepLen=2; }
  if(end==std::string::npos){
    if(head_.size()>65536) error_=true;
    return false;
  }
  std::string block=head_.substr(0,end);
  std::string rest=head_.substr(end+sepLen);
  head_.clear();
  size_t lineEnd=block.find('\n');
  std::string first=trim(block.substr(0,lineEnd));
  // HTTP/1.1 200 OK
  size_t sp1=first.find(' ');
  if(sp1==std::string::npos){ error_=true; return false; }
  status_=std::atoi(first.c_str()+sp1+1);
  if(status_<=0){ error_=true; return false; }
  size_t pos=lineEnd==std::string::npos?block.size():lineEnd+1;
  while(pos<block.size()){
    size_t e=block.find('\n',pos);
    std::string line=trim(block.substr(
        pos,e==std::string::npos?std::string::npos:e-pos));
    pos=e==std::string::npos?block.size():e+1;
    size_t colon=line.find(':');
    if(colon==std::string::npos) continue;
    std::string name=lower(trim(line.substr(0,colon)));
    std::string value=trim(line.substr(colon+1));
    if(name=="location") location_=value;
    else if(name=="content-length")
      contentLength_=std::atoll(value.c_str());
    else if(name=="transfer-encoding"&&
            lower(value).find("chunked")!=std::string::npos)
      chunked_=true;
  }
  if(contentLength_>0) expected_=(std::size_t)contentLength_;
  if(contentLength_>(long long)maxBody_){ error_=true; return false; }
  headersDone_=true;
  raw_.assign(rest.begin(),rest.end());
  return true;
}
bool HttpResponseParser::consumeBody(){
  if(chunked_){
    while(true){
      // linha de tamanho hex + CRLF
      std::string s(raw_.begin(),raw_.end());
      size_t e=s.find("\r\n");
      if(e==std::string::npos){
        if(raw_.size()>32) error_=true;
        return !error_;
      }
      std::string sizeText=trim(s.substr(0,e));
      size_t semi=sizeText.find(';');
      if(semi!=std::string::npos) sizeText=sizeText.substr(0,semi);
      long chunk=std::strtol(sizeText.c_str(),nullptr,16);
      if(chunk<0){ error_=true; return false; }
      if(chunk==0){ done_=true; raw_.clear(); return true; }
      if(raw_.size()<e+2+(std::size_t)chunk+2) return true;
      if(body_.size()+(std::size_t)chunk>maxBody_){
        error_=true; return false;
      }
      body_.insert(body_.end(),raw_.begin()+e+2,
                   raw_.begin()+e+2+chunk);
      raw_.erase(raw_.begin(),raw_.begin()+e+2+chunk+2);
    }
  }
  if(contentLength_>=0){
    std::size_t want=(std::size_t)contentLength_;
    std::size_t take=std::min(want-body_.size(),raw_.size());
    body_.insert(body_.end(),raw_.begin(),raw_.begin()+take);
    raw_.erase(raw_.begin(),raw_.begin()+take);
    if(body_.size()>=want) done_=true;
    return true;
  }
  // Sem tamanho: corpo ate fechar (finish()).
  if(body_.size()+raw_.size()>maxBody_){ error_=true; return false; }
  body_.insert(body_.end(),raw_.begin(),raw_.end());
  raw_.clear();
  return true;
}
bool HttpResponseParser::feed(const std::uint8_t* data,std::size_t len){
  if(error_||done_) return !error_;
  if(!headersDone_){
    head_.append((const char*)data,len);
    if(!parseHeaders()) return !error_;
  } else {
    raw_.insert(raw_.end(),data,data+len);
  }
  return consumeBody();
}
bool HttpResponseParser::finish(){
  if(error_) return false;
  if(!headersDone_) return false;
  if(done_) return true;
  if(chunked_||contentLength_>=0) return false;  // truncado
  done_=true;
  return true;
}
} // namespace metrone
