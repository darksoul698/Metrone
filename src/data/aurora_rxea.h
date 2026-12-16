#pragma once
// Leitura SOMENTE LEITURA dos .asset/RXEA do Aurora (capas/fundos).
// Formato extraido: header fixo 2048 bytes, magic "RXEA", ate 31
// entradas de 64 bytes a partir de 0x10; payload apos o header.
#include <cstddef>
#include <cstdint>
#include <vector>
namespace metrone {
struct RxeaEntry {
  std::uint32_t payloadOffset=0; // relativo ao fim do header (0x800)
  std::uint32_t payloadSize=0;
  int width=0, height=0;
};
bool parseRxeaHeader(const std::uint8_t* data,size_t size,
                     std::vector<RxeaEntry>& out);
// M3 (TODO): montar caminho Data/GameData/%08X_%08X/GC%08X.asset (capa)
// e BK%08X.asset (fundo), subir textura pronta p/ GPU via platform.
} // namespace metrone
