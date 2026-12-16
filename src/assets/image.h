#pragma once
// Imagem/faixa externa .bin (MTBX): ARGB cru ou DXT1, fora do .xex.
// Faixa lateral da capa e, no M3, capas/fundos do cache usam o mesmo
// contêiner. Parse tolerante com fallback procedural.
#include <cstdint>
#include <vector>
#include "data/game.h"
namespace metrone {
struct Image {
  int w=0,h=0;
  bool dxt1=false;
  std::vector<std::uint8_t> payload;  // como veio no arquivo
  bool fallback=false;
  bool valid() const { return w>0&&h>0&&!payload.empty(); }
  // Decodifica p/ ARGB (u32 por pixel) p/ upload/teste. DXT1 incluido.
  std::vector<std::uint32_t> toArgb() const;
};
bool parseImage(const std::uint8_t* data,size_t size,Image& out);
// Faixa procedural de reserva (gradiente da cor da plataforma),
// gerada em codigo: asset ausente nao derruba a dash.
Image fallbackBanner(Platform platform,int w=94,int h=512);
// Nome do arquivo da faixa por plataforma: 360/xbla/indie/xbox/homebrew.
const char* bannerName(Platform platform);
} // namespace metrone
