#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace metrone {
// Portas do OTA/rede: implementacao real atras da platform/xsdk.
//  - IHttpClient: HTTPS via BearSSL (third_party/bearssl) sobre
//    sockets POSIX do xsdk (XAM). Ver https_bearssl.cpp.
//  - IFileStore: arquivos na pasta do titulo (game:/) via xsdk.
//  - ILauncher: relancar o default.xex (xsdk_launch).
// Progresso de download: (bytes recebidos, total ou 0). A tela usa
// p/ desenhar aviso sem travar a dash; falha nunca derruba o app.
using HttpProgress =
    std::function<void(std::size_t received,std::size_t total)>;
struct IHttpClient {
  virtual ~IHttpClient()=default;
  // GET https, segue redirect (assets do GitHub redirecionam).
  // Retorna false em erro de rede/TLS/HTTP != 200; lastError()
  // diz o motivo curto p/ tela/log. maxBody protege a memoria.
  // timeoutSec curto p/ candidatos de capa (nao congelar a
  // interface esperando host lento); padrao 15s p/ OTA/DAT.
  virtual bool get(const std::string& url,
                   std::vector<std::uint8_t>& out,
                   const HttpProgress& progress=nullptr,
                   std::size_t maxBody=32u<<20,
                   int timeoutSec=15)=0;
  virtual std::string lastError() const { return ""; }
  virtual int lastStatus() const { return 0; }
};
struct IFileStore {
  virtual ~IFileStore()=default;
  virtual bool read(const std::string& path,
                    std::vector<std::uint8_t>& out)=0;
  virtual bool write(const std::string& path,
                     const std::vector<std::uint8_t>& data)=0;
  virtual bool rename(const std::string& from,const std::string& to)=0;
  virtual bool remove(const std::string& path)=0;
  virtual bool exists(const std::string& path)=0;
};
struct ILauncher {
  virtual ~ILauncher()=default;
  virtual bool launch(const std::string& path)=0;
};
} // namespace metrone
