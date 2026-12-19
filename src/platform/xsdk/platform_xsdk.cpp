// Implementacao xsdk (xenosworks/xsdk, MIT). SOMENTE xsdk: nada de
// XDK oficial, D3D9 ou XUI. Compila apenas com a toolchain do xsdk
// (CMake define METRONE_XSDK). Segue samples/triangle e cube do xsdk:
// gpu_open -> shaders -> present_open(720p); por frame set_target,
// set_shaders, literais, textura, vertices, draw, resolve, present_end
// (um resolve desfaz target/shaders/textura slot 0, entao repete).
#ifdef METRONE_XSDK
#include "platform/platform.h"
#include <cstdio>
#include <sys/statvfs.h>
#include <cstring>
#include <ctime>
#include <memory>
#include <vector>
extern "C" {
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/text.h"
#include "xsdk/texture.h"
#include "xsdk/xam.h"
}
#include "metrone_shaders.h"  // gerado por xsdk_add_shaders(metrone ...)
namespace metrone {
namespace {
constexpr std::uint32_t kW=1280,kH=720;
constexpr std::uint32_t kClear=0xFF101418u;
constexpr std::size_t kVertexBytes=4*1024*1024;  // ~65k vertices/frame
// QuadVertex: x,y,u,v | r,g,b,a | rect | k  (64 bytes)
const XsdkVertexElement kLayout[]={
  {XSDK_USAGE_POSITION,0,XSDK_VERTEX_FLOAT2,0,0,{0,0,0,0},false},
  {XSDK_USAGE_COLOR,0,XSDK_VERTEX_FLOAT4,0,16,{0,0,0,0},false},
  {XSDK_USAGE_TEXCOORD,0,XSDK_VERTEX_FLOAT2,0,8,{0,0,0,0},false},
  {XSDK_USAGE_TEXCOORD,1,XSDK_VERTEX_FLOAT4,0,32,{0,0,0,0},false},
  {XSDK_USAGE_TEXCOORD,2,XSDK_VERTEX_FLOAT4,0,48,{0,0,0,0},false},
};
bool ok(NTSTATUS s,const char* what){
  if(NT_SUCCESS(s)) return true;
  xsdk_log_write("metrone: %s failed: 0x%08X",what,(unsigned)s);
  return false;
}
} // namespace
class XsdkPlatform : public IPlatform {
 public:
  bool init() override {
    xsdk_log_write("metrone: M1, Back sai");
    // Sem splash de terceiro: abertura propria do Metrone no App.
    if(!ok(xsdk_gpu_open(),"xsdk_gpu_open")) return false;
    vs_.microcode=nullptr; ps_.microcode=nullptr;
    if(!ok(xsdk_shader_load(&vs_,quad_vert.container,
                            quad_vert.container_bytes),"shader vert"))
      return false;
    if(!ok(xsdk_shader_load(&ps_,quad_frag.container,
                            quad_frag.container_bytes),"shader frag"))
      return false;
    const std::uint32_t stride=sizeof(QuadVertex);
    if(!ok(xsdk_shader_set_vertex_layout(&vs_,kLayout,5,&stride),
           "vertex layout")) return false;
    verts_=xsdk_gpu_alloc(kVertexBytes);
    if(!verts_){ xsdk_log_write("metrone: gpu_alloc verts falhou");
                 return false; }
    std::uint32_t w=0,h=0;
    if(!ok(xsdk_present_open(XSDK_DISPLAY_720P,2,1,&w,&h),
           "xsdk_present_open")) return false;
    xsdk_log_write("metrone: display %ux%u (xsdk so 720p; scaler do "
        "console escala p/ saida, sem backbuffer 1080p na API)",
        (unsigned)w,(unsigned)h);
    if(!ok(xsdk_text_open(),"xsdk_text_open"))
      xsdk_log_write("metrone: texto reserva xsdk INDISPONIVEL");
    else textOpen_=true;
    // Textura branca 1x1 p/ quads solidos (textureId -1).
    const std::uint32_t white=0xFFFFFFFFu;
    whiteId_=uploadTexture(1,1,false,(const std::uint8_t*)&white);
    const XsdkSampler sampler={XSDK_FILTER_LINEAR,XSDK_FILTER_LINEAR,
      XSDK_FILTER_POINT,XSDK_ADDRESS_CLAMP,XSDK_ADDRESS_CLAMP,
      0.0f,1,0,1,XSDK_ADDRESS_CLAMP,XSDK_BORDER_BLACK};
    xsdk_texture_sampler_state(&sampler_,&sampler);
    const XsdkBlend blend={XSDK_BLEND_SRC_ALPHA,
      XSDK_BLEND_ONE_MINUS_SRC_ALPHA,XSDK_BLEND_OP_ADD,
      XSDK_BLEND_ONE,XSDK_BLEND_ONE_MINUS_SRC_ALPHA,XSDK_BLEND_OP_ADD,
      XSDK_WRITE_ALL,false};
    xsdk_gpu_blend_state(&blend_,&blend);
    return whiteId_>=0;
  }
  void shutdown() override {
    xsdk_present_close();
    if(textOpen_) xsdk_text_close();
    for(auto& t:textures_) xsdk_texture_free(t.get());
    textures_.clear();
    if(verts_) xsdk_gpu_free(verts_);
    xsdk_shader_free(&ps_); xsdk_shader_free(&vs_);
    ok(xsdk_gpu_close(),"xsdk_gpu_close");
  }
  bool beginFrame() override {
    // Espera a GPU terminar o frame anterior antes de reescrever os
    // vertices (UI simples; present_begin ja paceia no vblank).
    ok(xsdk_gpu_wait(xsdk_gpu_fence(),1000),"xsdk_gpu_wait");
    return ok(xsdk_present_begin(&frameAddr_,5000),
              "xsdk_present_begin");
  }
  void drawQuads(const std::vector<QuadVertex>& verts,
                 const std::vector<DrawQuad>& quads) override {
    xsdk_gpu_set_target(kW,kH);
    xsdk_gpu_set_blend(&blend_);
    xsdk_gpu_set_shaders(&vs_,&ps_);
    xsdk_built_shader_set_literals(&quad_vert);
    xsdk_built_shader_set_literals(&quad_frag);
    std::size_t count=verts.size();
    if(count*sizeof(QuadVertex)>kVertexBytes)
      count=kVertexBytes/sizeof(QuadVertex);
    const std::uint32_t* words=(const std::uint32_t*)verts.data();
    const std::size_t nWords=count*sizeof(QuadVertex)/4;
    for(std::size_t i=0;i<nWords;i++) verts_[i]=words[i];
    xsdk_gpu_invalidate(xsdk_gpu_address(verts_),
                        (std::uint32_t)(count*sizeof(QuadVertex)));
    xsdk_gpu_set_vertices(0,xsdk_gpu_address(verts_),
                          (std::uint32_t)(count*sizeof(QuadVertex)));
    // Desenha em sequencia agrupando corridas do mesmo textureId
    // (ordem do pintor preservada; 6 vertices por quad).
    if(frameLog_<3) xsdk_log_write(
      "metrone: draw verts=%u quads=%u texturas=%u",
      (unsigned)count,(unsigned)quads.size(),
      (unsigned)textures_.size());
    frameLog_++;
    std::size_t quadCount=count/6;
    if(quadCount>quads.size()) quadCount=quads.size();
    std::size_t i=0;
    while(i<quadCount){
      int id=quads[i].textureId;
      std::size_t j=i+1;
      while(j<quadCount&&quads[j].textureId==id) j++;
      int tex=(id>=0&&id<(int)textures_.size())?id:whiteId_;
      xsdk_gpu_set_texture(QUAD_FRAG_SAMPLER_0_0,
                           textures_[tex].get(),&sampler_);
      // Draw a partir do vertice i*6: stream apontando p/ o trecho.
      xsdk_gpu_set_vertices(0,
        xsdk_gpu_address(verts_)+(std::uint32_t)(i*6*sizeof(QuadVertex)),
        (std::uint32_t)((j-i)*6*sizeof(QuadVertex)));
      xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST,
                    (std::uint32_t)((j-i)*6));
      i=j;
    }
  }
  void drawText(float x,float y,float scale,std::uint32_t argb,
                const std::string& utf8) override {
    if(!textOpen_) return;
    std::uint32_t s=(std::uint32_t)(scale<1?1:(scale>8?8:scale));
    xsdk_text_draw((std::int32_t)x,(std::int32_t)y,s,argb,utf8.c_str());
  }
  void endFrame() override {
    xsdk_gpu_resolve(frameAddr_,kW,kH,kClear);
    xsdk_present_end();
  }
  PadState readPad() override {
    PadState p;
    INPUT_STATE in={};
    if(XamInputGetState(0,0,&in)!=ERROR_SUCCESS) return p;
    std::uint16_t b=in.gamepad.buttons;
    p.up=b&INPUT_GAMEPAD_DPAD_UP; p.down=b&INPUT_GAMEPAD_DPAD_DOWN;
    p.left=b&INPUT_GAMEPAD_DPAD_LEFT; p.right=b&INPUT_GAMEPAD_DPAD_RIGHT;
    p.a=b&INPUT_GAMEPAD_A; p.b=b&INPUT_GAMEPAD_B;
    p.x=b&INPUT_GAMEPAD_X; p.y=b&INPUT_GAMEPAD_Y;
    p.back=b&INPUT_GAMEPAD_BACK; p.start=b&INPUT_GAMEPAD_START;
    p.lb=b&INPUT_GAMEPAD_LEFT_SHOULDER;
    p.lt=in.gamepad.left_trigger>30;   // LT/RT: categoria (foto)
    p.rt=in.gamepad.right_trigger>30;
    p.rb=b&INPUT_GAMEPAD_RIGHT_SHOULDER;
    p.stickX=in.gamepad.thumb_lx/32768.0f;
    p.stickY=in.gamepad.thumb_ly/32768.0f;
    // Analogico tambem navega (limiar simples; repeticao fica p/ UI).
    if(p.stickY>0.6f) p.up=true; if(p.stickY<-0.6f) p.down=true;
    if(p.stickX<-0.6f) p.left=true; if(p.stickX>0.6f) p.right=true;
    return p;
  }
  std::uint64_t nowMs() override {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts);
    return (std::uint64_t)ts.tv_sec*1000+ts.tv_nsec/1000000;
  }
  bool storageInfo(const std::string& path,std::uint64_t& freeB,
                   std::uint64_t& totalB) override {
    struct statvfs v{};
    if(statvfs(path.c_str(),&v)!=0) return false;
    freeB=(std::uint64_t)v.f_bavail*v.f_frsize;
    totalB=(std::uint64_t)v.f_blocks*v.f_frsize;
    return totalB>0;
  }
  bool launchTitle(const std::string& path,
                   const std::string& launchData="") override {
    if(path.empty()) return false;
    // Salvia loadGameAtStart: launch data = string do caminho da ROM
    // (XSetLaunchData texto+NUL); sem ela cai no menu (bug 2026-12-19:
    // plano tinha launchData mas ninguem passava ao xsdk_launch).
    xsdk_log_write("metrone: launch runner=%s launchData=%s (%u bytes)",
        path.c_str(),launchData.c_str(),
        (unsigned)(launchData.empty()?0:launchData.size()+1));
    int r=launchData.empty()
        ? xsdk_launch(path.c_str(),nullptr,0)
        : xsdk_launch(path.c_str(),launchData.c_str(),
                      launchData.size()+1);
    xsdk_log_write("metrone: launch %s -> %d",path.c_str(),r);
    return r==0;
  }
  int loadTexture(const std::string&) override { return -1; } // M3
  int uploadTexture(int w,int h,bool alphaOnly,
                    const std::uint8_t* pixels) override {
    if(w<=0||h<=0||!pixels) return -1;
    auto tex=std::make_unique<XsdkTexture>();
    std::uint32_t fmt=alphaOnly?XSDK_FORMAT_R8:XSDK_FORMAT_A8R8G8B8;
    if(!ok(xsdk_texture_create(tex.get(),fmt,(std::uint32_t)w,
                               (std::uint32_t)h,1,true),
           "xsdk_texture_create")) return -1;
    if(alphaOnly){  // cobertura A8 vira alpha sobre branco
      const std::uint32_t sw[4]={XSDK_CHANNEL_ONE,XSDK_CHANNEL_ONE,
                                 XSDK_CHANNEL_ONE,XSDK_CHANNEL_RED};
      xsdk_texture_swizzle(tex.get(),sw);
    }
    xsdk_log_write("metrone: textura %dx%d alphaOnly=%d id=%u",
                   w,h,(int)alphaOnly,(unsigned)textures_.size());
    xsdk_texture_upload(tex.get(),0,pixels,
                        (std::uint32_t)(alphaOnly?w:w*4));
    xsdk_gpu_invalidate(tex->address,tex->size_bytes);
    textures_.push_back(std::move(tex));
    return (int)textures_.size()-1;
  }
  bool updateTexture(int textureId,int w,int h,bool alphaOnly,
                     const std::uint8_t* pixels) override {
    if(textureId<0||textureId>=(int)textures_.size()||!pixels)
      return false;
    XsdkTexture* tex=textures_[textureId].get();
    if((int)tex->width!=w||(int)tex->height!=h) return false;
    xsdk_texture_upload(tex,0,pixels,
                        (std::uint32_t)(alphaOnly?w:w*4));
    xsdk_gpu_invalidate(tex->address,tex->size_bytes);
    return true;
  }
 private:
  XsdkShader vs_{},ps_{};
  volatile std::uint32_t* verts_=nullptr;
  std::uint32_t frameAddr_=0;
  bool textOpen_=false;
  int whiteId_=-1;
  int frameLog_=0;
  XsdkSamplerState sampler_{};
  XsdkBlendState blend_{};
  std::vector<std::unique_ptr<XsdkTexture>> textures_;
};
IPlatform* createPlatform(){ return new XsdkPlatform(); }
} // namespace metrone
#endif // METRONE_XSDK
