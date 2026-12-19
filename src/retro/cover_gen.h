#pragma once
// Geracao de capa DENTRO do app no console (pedido do dono,
// 2026-12-19): sem PC. Decoder PNG proprio minimo (inflate
// proprio, sem biblioteca externa), compositor da capa com faixa
// do console + logo original lido dos assets do Salvia dele
// (title.png, somente leitura, nunca copiado p/ o repo), arte do
// jogo (box2d) ou procedural, saida capa.png 424x600 e .bin S3DV
// (DXT1 big-endian, formato de cache do Series360 medido em
// tools/s3art.py). Espelha tools/capa_faixa.py do PC.
// API C p/ o Salvia Config (tools/salvia-config, em C) reusar o
// mesmo modulo; wrapper C++ p/ o Metrone no fim do arquivo.
#include <stddef.h>
#include <stdint.h>
#include "retro/png_min.h"
#ifdef __cplusplus
extern "C" {
#endif
#define METRONE_COVER_W 424
#define METRONE_COVER_H 600
// Compoe a capa 424x600: faixa preta quadriculada (Master System
// claro TecToy) com logo (ou nome em texto) + arte (vertical:
// cover-topo; horizontal tipo caixa SNES: inteira pela largura
// sobre fundo desfocado/escurecido da propria arte, sem nome
// sobre ela) ou corpo procedural. logo/art NULL ok. RGBA8 malloc.
int metrone_cover_compose(const char* system,const char* display,
                          const char* game,
                          const uint8_t* logo,int logo_w,int logo_h,
                          const uint8_t* art,int art_w,int art_h,
                          uint8_t** out_rgba);
// Empacota RGBA (424x600) como S3DV: header 8B + DXT1 BE.
int metrone_s3dv_pack(const uint8_t* rgba,int w,int h,
                      uint8_t** out,size_t* out_len);
#ifdef __cplusplus
} // extern "C"
#include <string>
#include <vector>
namespace metrone {
// logo/art invalidos = fallback texto/procedural.
RgbaImage composeRetroCover(const std::string& system,
                            const std::string& display,
                            const std::string& game,
                            const RgbaImage& logo,
                            const RgbaImage& art);
std::string packS3dv(const RgbaImage& img);    // "" = falhou
} // namespace metrone
#endif
