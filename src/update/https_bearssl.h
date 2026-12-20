#pragma once
#include "update/ports.h"
namespace metrone {
// HTTPS real com BearSSL (third_party/bearssl, MIT) sobre os
// sockets POSIX do xsdk (XAM, IPv4) — o mesmo codigo compila no
// host p/ teste contra servidor local. GET com redirect,
// verificacao de certificado contra raizes embutidas
// (trust_anchors.h), SNI, timeout de socket, teto de tamanho e
// progresso. Entropia no console: XeCryptRandom do kernel.
// Relogio: KeQuerySystemTime (certificado depende da data certa
// do console; data errada = falha honesta no log/tela).
class HttpsBearSsl : public IHttpClient {
 public:
  bool get(const std::string& url,std::vector<std::uint8_t>& out,
           const HttpProgress& progress=nullptr,
           std::size_t maxBody=32u<<20,int timeoutSec=15,
           const HttpCancel& cancel=nullptr) override;
  std::unique_ptr<IHttpJob> startJob(const std::string& url,
      std::size_t maxBody,int timeoutSec) override;
  std::string lastError() const override { return error_; }
  int lastStatus() const override { return status_; }
 private:
  std::string error_;
  int status_=0;
};
} // namespace metrone
