#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
// SHA-256 portavel proprio (algoritmo padrao FIPS 180-4), atras de
// interface para poder trocar por implementacao do BearSSL depois.
struct IHasher {
  virtual ~IHasher()=default;
  virtual std::string hexDigest(const std::vector<std::uint8_t>& data)=0;
};
struct Sha256Hasher : IHasher {
  std::string hexDigest(const std::vector<std::uint8_t>& data) override;
};
// Extrai o hash (64 hex) de um arquivo .sha256 ("hash  nome" ou so hash).
std::string parseSha256File(const std::string& text);
bool verifySha256(IHasher& hasher,const std::vector<std::uint8_t>& data,
                  const std::string& expectedHex);
} // namespace metrone
