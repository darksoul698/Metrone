#include "retro/jpeg_min.h"
#include <algorithm>
#include <cstring>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_SIMD
#include "../../third_party/stb/stb_image.h"
namespace metrone {
bool decodeJpeg(const std::string& bytes,RgbaImage& out){
  out=RgbaImage();
  if(bytes.size()<3||
     (unsigned char)bytes[0]!=0xFF||
     (unsigned char)bytes[1]!=0xD8) return false;
  int w=0,h=0,comp=0;
  unsigned char* px=stbi_load_from_memory(
      (const unsigned char*)bytes.data(),(int)bytes.size(),
      &w,&h,&comp,4);
  if(!px||w<=0||h<=0){ if(px) stbi_image_free(px); return false; }
  out.w=w; out.h=h;
  out.px.assign(px,px+(size_t)w*h*4);
  stbi_image_free(px);
  return out.valid();
}
static RgbaImage shrinkToWidth(const RgbaImage& in,int maxW){
  if(!in.valid()||maxW<=0||in.w<=maxW) return in;
  RgbaImage out; out.w=maxW;
  out.h=std::max(1,in.h*maxW/in.w);
  out.px.resize((size_t)out.w*out.h*4);
  for(int y=0;y<out.h;y++) for(int x=0;x<out.w;x++){
    const std::uint8_t* sp=&in.px[((size_t)(y*in.h/out.h)*in.w+
                                   x*in.w/out.w)*4];
    std::uint8_t* dp=&out.px[((size_t)y*out.w+x)*4];
    dp[0]=sp[0]; dp[1]=sp[1]; dp[2]=sp[2]; dp[3]=sp[3];
  }
  return out;
}
bool decodeImageAuto(const std::string& bytes,RgbaImage& out,
                     int maxW){
  RgbaImage img;
  bool ok=decodePng(bytes,img)||decodeJpeg(bytes,img);
  if(!ok){ out=RgbaImage(); return false; }
  out=shrinkToWidth(img,maxW);
  return out.valid();
}
} // namespace metrone
