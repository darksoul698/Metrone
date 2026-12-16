#pragma once
#include "update/ports.h"
namespace metrone {
// HTTPS com BearSSL (third_party/bearssl, MIT) sobre sockets do
// XAM/xsdk. Implementacao real so no build xsdk; aqui, a interface e
// o contrato: GET com redirect, verificacao de certificado contra
// as raizes embutidas, timeout, sem baixar nada em texto puro.
// TODO(xsdk): confirmar API de socket/DNS do xsdk e o relogio do
// console (certificado depende da data certa).
class HttpsBearSsl : public IHttpClient {
 public:
  bool get(const std::string& url,std::vector<std::uint8_t>& out) override;
};
} // namespace metrone
