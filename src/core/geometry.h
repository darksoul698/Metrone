#pragma once
#include <algorithm>
#include <cmath>
namespace metrone {
struct Vec2 { float x=0, y=0; };
struct Rect { float x=0, y=0, w=0, h=0;
  float right() const { return x+w; } float bottom() const { return y+h; }
  Vec2 center() const { return {x+w*0.5f, y+h*0.5f}; } };
struct UvRect { float u0=0, v0=0, u1=1, v1=1; };
inline float clampf(float v,float lo,float hi){return std::max(lo,std::min(hi,v));}
inline float lerpf(float a,float b,float t){return a+(b-a)*t;}
// Animacao exponencial por frame (lerp), como no Series360.
struct Anim {
  float value=0, target=0, rate=0.25f;
  void snap(float v){value=target=v;}
  void step(){ value += (target-value)*rate;
    if (std::fabs(target-value)<0.0005f) value=target; }
  bool settled() const { return value==target; }
};
// Cover-fit: UV centralizado que preenche o destino sem distorcer.
inline UvRect coverFit(float srcW,float srcH,float dstW,float dstH){
  if(srcW<=0||srcH<=0||dstW<=0||dstH<=0) return {};
  float src=srcW/srcH, dst=dstW/dstH; UvRect uv;
  if(src>dst){ float keep=dst/src; uv.u0=(1-keep)*0.5f; uv.u1=1-uv.u0; }
  else { float keep=src/dst; uv.v0=(1-keep)*0.5f; uv.v1=1-uv.v0; }
  return uv;
}
} // namespace metrone
