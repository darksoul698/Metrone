#include "update/https_bearssl.h"
// Somente build xsdk (nao entra nos testes portaveis).
// TODO(xsdk): implementar com BearSSL (third_party/bearssl):
//  1. resolver host e abrir socket via XAM/xsdk;
//  2. handshake TLS com SNI e verificacao de certificado;
//  3. GET HTTP/1.1 com User-Agent Metrone e Accept da API GitHub;
//  4. seguir 301/302/307 (asset redireciona p/ CDN assinada);
//  5. ler corpo por Content-Length ou chunked, com teto de tamanho.
namespace metrone {
bool HttpsBearSsl::get(const std::string&,
                       std::vector<std::uint8_t>&){
  return false;  // ainda nao implementado: OTA falha fechado
}
} // namespace metrone
