#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
// Portas do OTA: implementacao real atras da platform/xsdk.
//  - IHttpClient: HTTPS via BearSSL (third_party) sobre sockets
//    XAM/xsdk. TODO(xsdk): confirmar API de socket do xsdk.
//  - IFileStore: arquivos na pasta do titulo (game:/) via xsdk.
//  - ILauncher: relancar o default.xex (xsdk_launch).
struct IHttpClient {
  virtual ~IHttpClient()=default;
  // GET https, segue redirect (assets do GitHub redirecionam).
  // Retorna false em erro de rede/TLS/HTTP != 200.
  virtual bool get(const std::string& url,
                   std::vector<std::uint8_t>& out)=0;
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
