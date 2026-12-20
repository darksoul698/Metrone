#pragma once
// Identificacao da ROM pelo conteudo (pedido do dono 2026-12-19):
// CRC32 (+tamanho) casado com DAT No-Intro/libretro-database do
// sistema (cache local em cache\dat\). Nome canonico alimenta os
// candidatos de capa do scraper e do libretro; sem casamento,
// fallback p/ variantes de nome. Nunca baixa ROM.
#include <cstdint>
#include <string>
namespace metrone {
std::uint32_t crc32Rom(const std::string& bytes);
struct RomIdentity {
  bool matched=false;
  std::string canonical;   // nome No-Intro do DAT
  std::uint32_t crc=0;
  std::uint64_t size=0;
  int confidence=0;        // 100 crc+tamanho, 80 so crc, 0 nada
  std::string label() const;  // p/ modal: nome + CRC + confianca
};
// DAT clrmamepro: game ( name "..." rom ( ... size N crc X ... ) )
RomIdentity identifyRomInDat(const std::string& dat,
                             std::uint32_t crc,std::uint64_t size);
// URL do DAT No-Intro do sistema no libretro-database.
std::string noIntroDatUrl(const std::string& thumbSystem);
} // namespace metrone
