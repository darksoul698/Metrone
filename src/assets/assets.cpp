#include "assets/assets.h"
#include <cstdio>
#include <fstream>
namespace metrone {
bool readFileBytes(const std::string& path,
                   std::vector<std::uint8_t>& out){
  // No console o caminho chega como game:\assets\... (platform traduz
  // p/ o device do xsdk se preciso; TODO(xsdk) confirmar fopen game:).
  std::ifstream in(path,std::ios::binary);
  if(!in) return false;
  in.seekg(0,std::ios::end);
  std::streamoff n=in.tellg();
  if(n<=0||n>64*1024*1024) return false;
  in.seekg(0);
  out.resize((size_t)n);
  return (bool)in.read((char*)out.data(),n);
}
std::string fontAssetPath(const Config& cfg){
  std::string p="assets/fontes/fontes";
  if(cfg.fontFamily=="alternativa") p+="_alt";
  if(cfg.compactText) p+="_c";
  if(cfg.hdFont) p+="_hd";
  return p+".bin";
}
std::string bannerAssetPath(const Config& cfg,Platform platform){
  std::string name=cfg.bannerVariant=="auto"
      ? bannerName(platform) : cfg.bannerVariant;
  return "assets/faixas/faixa_"+name+".bin";
}
bool Assets::loadFont(const Config& cfg){
  std::vector<std::uint8_t> bytes;
  Font parsed;
  Config semHd=cfg; semHd.hdFont=false;
  if((reader_(fontAssetPath(cfg),bytes)||
      (cfg.hdFont&&reader_(fontAssetPath(semHd),bytes)))&&
     parseFont(bytes.data(),bytes.size(),parsed)){
    font_=std::move(parsed);
    fontFromFile_=true;
    mergeIcons();
    return true;
  }
  std::printf("assets: fonte %s ausente/corrompida, usando fallback\n",
              fontAssetPath(cfg).c_str());
  font_=fallbackFont();
  fontFromFile_=false;
  mergeIcons();
  return false;
}
const Image& Assets::banner(const Config& cfg,Platform platform){
  std::string path=bannerAssetPath(cfg,platform);
  auto it=banners_.find(path);
  if(it!=banners_.end()) return it->second;
  std::vector<std::uint8_t> bytes;
  Image img;
  if(!reader_(path,bytes)||!parseImage(bytes.data(),bytes.size(),img)){
    std::printf("assets: faixa %s ausente/corrompida, usando fallback\n",
                path.c_str());
    img=fallbackBanner(platform);
  }
  return banners_.emplace(path,std::move(img)).first->second;
}
} // namespace metrone

namespace metrone {
void Assets::mergeIcons(){
  std::vector<std::uint8_t> bytes; Font icons;
  int n=0;
  if(reader_("assets/icones/icones.bin",bytes)&&
     parseFont(bytes.data(),bytes.size(),icons))
    n=mergeIconFont(font_,icons);
  std::printf("metrone: icones Fluent %d glifo(s) na fonte\n",n);
}
} // namespace metrone
