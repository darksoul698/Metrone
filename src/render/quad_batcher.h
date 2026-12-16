#pragma once
// Batcher de quads: a UI inteira vira lista de quads texturizados com
// canto arredondado/borda/blur no shader (SDF), como o pipeline medido
// no Series360, reimplementado. Portavel: gera vertices; quem desenha
// e a camada platform (xsdk GPU).
#include <cstdint>
#include <vector>
#include "core/geometry.h"
namespace metrone {
struct QuadVertex {           // 16 floats = 64 bytes
  float x,y,u,v;
  float r,g,b,a;
  float rectX,rectY,rectW,rectH;
  float radius,border,blurX,blurY;
};
static_assert(sizeof(QuadVertex)==64,"layout do vertice mudou");
struct DrawQuad {
  Rect rect; UvRect uv; std::uint32_t argb=0xFFFFFFFFu;
  int textureId=-1;           // -1 = cor solida
  float radius=0,border=0,blurX=0,blurY=0;
  std::uint32_t argbBottom=0; bool gradient=false; // cor por vertice
};
class QuadBatcher {
 public:
  void clear(){ quads_.clear(); }
  void push(const DrawQuad& q){ quads_.push_back(q); }
  void solid(Rect r,std::uint32_t argb,float radius=0);
  // Gradiente vertical num quad so (interpolacao por vertice no
  // shader): sem as faixas/banding de empilhar retangulos solidos.
  void gradient(Rect r,std::uint32_t top,std::uint32_t bottom);
  void image(Rect r,int textureId,UvRect uv,float alpha=1.0f,
             float radius=0,float blurX=0,float blurY=0);
  const std::vector<DrawQuad>& quads() const { return quads_; }
  // Expande em triangulos (6 vertices/quad) p/ a platform subir a GPU.
  std::vector<QuadVertex> buildVertices() const;
 private:
  std::vector<DrawQuad> quads_;
};
} // namespace metrone
