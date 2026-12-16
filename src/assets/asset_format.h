#pragma once
// Formatos proprios de asset externo do Metrone (docs/ASSETS.md).
// Inspirados na estrutura observada no Series360 (fonte/faixa em .bin
// separado do executavel), sem copiar magic, arte ou arquivo alheio.
// Todos os inteiros sao big-endian (nativo do Xenon).
#include <cstdint>
namespace metrone::assetfmt {
// MTF1: fonte. Header 16B: magic, u16 versao, u16 atlasW, u16 atlasH,
// u16 nSubfontes, u16 escalaPct (100 normal, 150 HD), u16 reservado.
// Por subfonte: u16 nominal, u16 ascendente, u16 alturaLinha,
// u16 nGlifos; depois nGlifos registros de 18B:
//   u32 codepoint, u16 x, u16 y, u16 w, u16 h,
//   i16 offX, i16 offY, u16 advance.
// No fim: atlas A8 (1 byte/pixel, cobertura), row-major.
inline constexpr char kFontMagic[4]={'M','T','F','1'};
inline constexpr int kFontHeaderBytes=16;
inline constexpr int kSubfontHeaderBytes=8;
inline constexpr int kGlyphBytes=18;
// MTBX: imagem/faixa. Header 16B: magic, u16 versao, u16 formato,
// u16 largura, u16 altura, u32 payloadBytes.
// Payload: ARGB big-endian (A,R,G,B) ou blocos DXT1 (4x4, 8B/bloco).
inline constexpr char kImageMagic[4]={'M','T','B','X'};
inline constexpr int kImageHeaderBytes=16;
enum class ImageFormat : std::uint16_t { Argb=0, Dxt1=1 };
// Tamanhos nominais das subfontes de texto (escala de UI do Metrone).
inline constexpr int kTextSizes[]={11,13,15,17,20,22,26,30,32,44};
inline constexpr int kTextSizeCount=10;
inline constexpr int kIconSubfont=10;  // indice da subfonte de icones
inline std::uint16_t rd16(const std::uint8_t* p){
  return (std::uint16_t)((p[0]<<8)|p[1]); }
inline std::uint32_t rd32(const std::uint8_t* p){
  return ((std::uint32_t)p[0]<<24)|((std::uint32_t)p[1]<<16)|
         ((std::uint32_t)p[2]<<8)|p[3]; }
inline std::int16_t rdI16(const std::uint8_t* p){
  return (std::int16_t)rd16(p); }
} // namespace metrone::assetfmt
