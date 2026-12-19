#pragma once
// Fronteira com o console. Implementacao real: platform/xsdk (somente
// xsdk). A logica portavel nunca inclui header do xsdk.
#include <cstdint>
#include <string>
#include <vector>
#include "render/quad_batcher.h"
namespace metrone {
struct PadState {
  bool up=false,down=false,left=false,right=false;
  bool a=false,b=false,x=false,y=false,back=false,start=false;
  bool lb=false,rb=false,lt=false,rt=false;
  float stickX=0,stickY=0;
};
struct IPlatform {
  virtual ~IPlatform()=default;
  virtual bool init()=0;                 // GPU + present 720p (xsdk)
  virtual void shutdown()=0;
  virtual bool beginFrame()=0;           // xsdk_present_begin
  virtual void drawQuads(const std::vector<QuadVertex>& verts,
                         const std::vector<DrawQuad>& quads)=0;
  virtual void drawText(float x,float y,float scale,
                        std::uint32_t argb,const std::string& utf8)=0;
  virtual void endFrame()=0;             // resolve + xsdk_present_end
  virtual PadState readPad()=0;          // XamInputGetState via xsdk
  virtual std::uint64_t nowMs()=0;
  virtual bool storageInfo(const std::string&,std::uint64_t&,
                           std::uint64_t&){ return false; }
  virtual bool launchTitle(const std::string& path,
      const std::string& launchData="")=0; // xsdk_launch + dados
  virtual int loadTexture(const std::string& path)=0;  // -1 = falhou
  // Sobe pixels ARGB (u32/pixel) ou atlas A8 (1 byte/pixel) p/ GPU.
  // Retorna textureId p/ DrawQuad, -1 = falhou. TODO(xsdk): textura
  // Xenos tiled + fetch constant; A8 amostrado como alpha no shader.
  virtual int uploadTexture(int w,int h,bool alphaOnly,
                            const std::uint8_t* pixels)=0;
  // Reusa textura ja alocada (slot fixo, docs/IDEIAS-METRO720.md):
  // upload+invalidate no mesmo endereco, sem create/free durante a
  // navegacao. false = id invalido ou tamanho diferente do slot.
  virtual bool updateTexture(int textureId,int w,int h,bool alphaOnly,
                             const std::uint8_t* pixels)=0;
};
IPlatform* createPlatform();  // definido em platform/xsdk
} // namespace metrone
