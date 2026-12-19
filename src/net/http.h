#pragma once
// HTTP/1.1 portavel (parse de URL/resposta), sem socket: o
// transporte TLS mora em update/https_bearssl.cpp. Testavel fora
// do console com respostas gravadas/mock.
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
struct HttpUrl {
  bool valid=false;
  bool tls=true;
  std::string host;
  int port=443;
  std::string path="/";   // com query, ja codificado
};
HttpUrl parseHttpUrl(const std::string& url);
// Resolve Location relativo/absoluto contra a URL atual.
std::string resolveRedirect(const std::string& base,
                            const std::string& location);
// Percent-encode de um segmento de caminho (espaco, parenteses...).
std::string percentEncode(const std::string& segment);
// Parser incremental de resposta: alimente bytes; done() quando o
// corpo completou (Content-Length, chunked ou fim de conexao via
// finish()). Teto de corpo protege a dash de download gigante.
class HttpResponseParser {
 public:
  explicit HttpResponseParser(std::size_t maxBody=32u<<20)
      : maxBody_(maxBody) {}
  bool feed(const std::uint8_t* data,std::size_t len);
  bool finish();            // conexao fechou: corpo ate aqui
  bool done() const { return done_; }
  bool error() const { return error_; }
  int status() const { return status_; }
  const std::string& location() const { return location_; }
  const std::vector<std::uint8_t>& body() const { return body_; }
  std::size_t expected() const { return expected_; }  // 0 = ?
 private:
  bool parseHeaders();
  bool consumeBody();
  std::size_t maxBody_;
  std::string head_;
  bool headersDone_=false, done_=false, error_=false;
  int status_=0;
  std::string location_;
  bool chunked_=false;
  long long contentLength_=-1;
  std::size_t expected_=0;
  std::vector<std::uint8_t> raw_;   // corpo ainda nao processado
  std::vector<std::uint8_t> body_;
};
} // namespace metrone
