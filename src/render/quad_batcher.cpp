#include "render/quad_batcher.h"
#include <algorithm>
#include "theme/theme.h"
namespace metrone {
void QuadBatcher::solid(Rect r,std::uint32_t argb,float radius){
  DrawQuad q; q.rect=r; q.argb=argb;
  q.radius=std::min({radius,theme::kCornerRadiusMax,
                     std::min(r.w,r.h)*0.5f});
  push(q); }
void QuadBatcher::gradient(Rect r,std::uint32_t top,std::uint32_t bottom){
  DrawQuad q; q.rect=r; q.argb=top; q.argbBottom=bottom;
  q.gradient=true; push(q); }
void QuadBatcher::image(Rect r,int tex,UvRect uv,float alpha,
                        float radius,float blurX,float blurY){
  DrawQuad q; q.rect=r; q.uv=uv; q.textureId=tex; q.radius=radius;
  q.blurX=blurX; q.blurY=blurY;
  q.radius=std::min({radius,theme::kCornerRadiusMax,
                     std::min(r.w,r.h)*0.5f});
  q.argb=((std::uint32_t)(alpha*255.0f)<<24)|0x00FFFFFFu; push(q); }
std::vector<QuadVertex> QuadBatcher::buildVertices() const {
  std::vector<QuadVertex> out; out.reserve(quads_.size()*6);
  for(const DrawQuad& q:quads_){
    float a=((q.argb>>24)&0xFF)/255.0f, r=((q.argb>>16)&0xFF)/255.0f;
    float g=((q.argb>>8)&0xFF)/255.0f,  b=(q.argb&0xFF)/255.0f;
    std::uint32_t bc=q.gradient?q.argbBottom:q.argb;
    float ba=((bc>>24)&0xFF)/255.0f, br=((bc>>16)&0xFF)/255.0f;
    float bg=((bc>>8)&0xFF)/255.0f,  bb=(bc&0xFF)/255.0f;
    float x0=q.rect.x,y0=q.rect.y,x1=q.rect.right(),y1=q.rect.bottom();
    QuadVertex v[4]={{x0,y0,q.uv.u0,q.uv.v0,r,g,b,a,q.rect.x,q.rect.y,q.rect.w,q.rect.h,q.radius,q.border,q.blurX,q.blurY},
                     {x1,y0,q.uv.u1,q.uv.v0,r,g,b,a,q.rect.x,q.rect.y,q.rect.w,q.rect.h,q.radius,q.border,q.blurX,q.blurY},
                     {x1,y1,q.uv.u1,q.uv.v1,br,bg,bb,ba,q.rect.x,q.rect.y,q.rect.w,q.rect.h,q.radius,q.border,q.blurX,q.blurY},
                     {x0,y1,q.uv.u0,q.uv.v1,br,bg,bb,ba,q.rect.x,q.rect.y,q.rect.w,q.rect.h,q.radius,q.border,q.blurX,q.blurY}};
    out.push_back(v[0]);out.push_back(v[1]);out.push_back(v[2]);
    out.push_back(v[0]);out.push_back(v[2]);out.push_back(v[3]);
  }
  return out;
}
} // namespace metrone
