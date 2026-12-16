#include "assets/image.h"
#include "assets/asset_format.h"
namespace metrone {
namespace af=assetfmt;
bool parseImage(const std::uint8_t* d,size_t size,Image& out){
  if(!d||size<(size_t)af::kImageHeaderBytes) return false;
  for(int i=0;i<4;i++) if(d[i]!=(std::uint8_t)af::kImageMagic[i]) return false;
  if(af::rd16(d+4)!=1) return false;
  Image img;
  auto fmt=(af::ImageFormat)af::rd16(d+6);
  img.w=af::rd16(d+8); img.h=af::rd16(d+10);
  std::uint32_t payload=af::rd32(d+12);
  if(img.w<=0||img.h<=0||img.w>4096||img.h>4096) return false;
  size_t expected;
  if(fmt==af::ImageFormat::Argb){ img.dxt1=false; expected=(size_t)img.w*img.h*4; }
  else if(fmt==af::ImageFormat::Dxt1){
    img.dxt1=true;
    expected=(size_t)((img.w+3)/4)*((img.h+3)/4)*8;
  } else return false;
  if(payload!=expected||af::kImageHeaderBytes+expected!=size) return false;
  img.payload.assign(d+af::kImageHeaderBytes,d+size);
  out=std::move(img);
  return true;
}
static std::uint32_t rgb565(std::uint16_t c){
  int r=((c>>11)&31)*255/31, g=((c>>5)&63)*255/63, b=(c&31)*255/31;
  return 0xFF000000u|(r<<16)|(g<<8)|b;
}
std::vector<std::uint32_t> Image::toArgb() const {
  std::vector<std::uint32_t> out;
  if(!valid()) return out;
  out.assign((size_t)w*h,0);
  if(!dxt1){
    for(size_t i=0;i<out.size();i++) out[i]=af::rd32(&payload[i*4]);
    return out;
  }
  int bw=(w+3)/4, bh=(h+3)/4;
  for(int by=0;by<bh;by++) for(int bx=0;bx<bw;bx++){
    const std::uint8_t* blk=&payload[((size_t)by*bw+bx)*8];
    std::uint16_t c0=(blk[0]<<8)|blk[1], c1=(blk[2]<<8)|blk[3];
    std::uint32_t pal[4]={rgb565(c0),rgb565(c1),0,0};
    if(c0>c1){
      for(int ch=0;ch<3;ch++){
        int s=16-ch*8;
        int a=(pal[0]>>s)&0xFF, b=(pal[1]>>s)&0xFF;
        pal[2]|=(std::uint32_t)((2*a+b)/3)<<s;
        pal[3]|=(std::uint32_t)((a+2*b)/3)<<s;
      }
      pal[2]|=0xFF000000u; pal[3]|=0xFF000000u;
    } else {
      for(int ch=0;ch<3;ch++){
        int s=16-ch*8;
        int a=(pal[0]>>s)&0xFF, b=(pal[1]>>s)&0xFF;
        pal[2]|=(std::uint32_t)((a+b)/2)<<s;
      }
      pal[2]|=0xFF000000u; pal[3]=0;   // transparente
    }
    std::uint32_t bits=af::rd32(blk+4);
    for(int i=0;i<16;i++){
      int x=bx*4+(i%4), y=by*4+(i/4);
      if(x<w&&y<h) out[(size_t)y*w+x]=pal[(bits>>(30-2*i))&3];
    }
  }
  return out;
}
const char* bannerName(Platform p){
  switch(p){
    case Platform::Xbla: return "xbla";
    case Platform::Indie: return "indie";
    case Platform::XboxOriginal: return "xbox";
    case Platform::Homebrew: case Platform::App:
    case Platform::Retro: return "homebrew";
    default: return "360";
  }
}
Image fallbackBanner(Platform p,int w,int h){
  // Cores proprias por plataforma (gradiente vertical simples).
  std::uint32_t top=0xFF3E9B35u, bottom=0xFF123B1Eu;      // 360 verde
  if(p==Platform::Xbla){ top=0xFFF08A1Cu; bottom=0xFF6B3A08u; }
  if(p==Platform::Indie){ top=0xFFFFC61Au; bottom=0xFF7A4D00u; }
  if(p==Platform::XboxOriginal){ top=0xFF2E7D32u; bottom=0xFF050505u; }
  if(p==Platform::Homebrew||p==Platform::App||p==Platform::Retro){
    top=0xFF2F8CF0u; bottom=0xFF0F3566u; }
  Image img; img.w=w; img.h=h; img.fallback=true;
  img.payload.resize((size_t)w*h*4);
  for(int y=0;y<h;y++){
    float t=h>1?(float)y/(h-1):0;
    std::uint32_t px=0xFF000000u;
    for(int ch=0;ch<3;ch++){
      int s=16-ch*8;
      int a=(top>>s)&0xFF, b=(bottom>>s)&0xFF;
      px|=(std::uint32_t)(a+(b-a)*t)<<s;
    }
    for(int x=0;x<w;x++){
      std::uint8_t* q=&img.payload[((size_t)y*w+x)*4];
      q[0]=0xFF; q[1]=(px>>16)&0xFF; q[2]=(px>>8)&0xFF; q[3]=px&0xFF;
    }
  }
  return img;
}
} // namespace metrone
