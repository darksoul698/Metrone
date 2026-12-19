#pragma once
// PNG minimo proprio (sem biblioteca externa): decoder com
// inflate proprio p/ title.png/box2d/cart do Salvia e capa.png;
// encoder stored p/ gravar capa.png no console. API C p/ reusar
// no Salvia Config; wrapper C++ no fim.
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int metrone_png_decode(const uint8_t* data,size_t len,
                       int* out_w,int* out_h,uint8_t** out_rgba);
int metrone_png_encode(const uint8_t* rgba,int w,int h,
                       uint8_t** out,size_t* out_len);
void metrone_cover_free(void* p);
#ifdef __cplusplus
} // extern "C"
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
struct RgbaImage {
  int w=0,h=0;
  std::vector<std::uint8_t> px;  // RGBA8, w*h*4
  bool valid() const { return w>0&&h>0&&
                        px.size()==(size_t)w*h*4; }
};
bool decodePng(const std::uint8_t* data,size_t len,RgbaImage& out);
bool decodePng(const std::string& bytes,RgbaImage& out);
std::string encodePng(const RgbaImage& img);   // "" = falhou
} // namespace metrone
#endif
