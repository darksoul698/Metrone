#include "data/aurora_import.h"
#include <algorithm>
#include <cstdio>
namespace metrone {
static std::string hex8(std::uint32_t v){
  char buf[16]; std::snprintf(buf,sizeof buf,"%08X",v); return buf;
}
static std::string join(const std::string& a,const std::string& b){
  if(a.empty()) return b;
  char last=a.back();
  return (last=='/'||last=='\\')?a+b:a+"/"+b;
}
std::vector<std::string> auroraGameDataRoots(){
  return {"Hdd1:/Aurora/Data/GameData","Usb0:/Aurora/Data/GameData",
          "Usb1:/Aurora/Data/GameData",
          "Hdd1:/Applications/Aurora/Data/GameData",
          "Hdd1:/Apps/Aurora/Data/GameData"};
}
std::string auroraAssetPath(const std::string& root,
                            std::uint32_t titleId,std::uint32_t dbId,
                            bool background){
  std::string dir=join(root,hex8(titleId)+"_"+hex8(dbId));
  return join(dir,(background?"BK":"GC")+hex8(titleId)+".asset");
}
AuroraCachePaths auroraCachePaths(const std::string& coversDir,
                                  const std::string& backgroundsDir,
                                  std::uint32_t titleId){
  AuroraCachePaths p;
  p.cover=join(coversDir,hex8(titleId)+".bin");
  p.coverBig=join(coversDir,hex8(titleId)+"_big.bin");
  p.background=join(backgroundsDir,hex8(titleId)+".bin");
  return p;
}
bool isXboxLivePlaceholder(std::uint64_t fileSize){
  return fileSize==0x80ae;
}
bool isOpenCover(int width,int height){
  return height>0&&width>height*1.2;
}
float openCoverFrontU0(){ return 0.52667f; }
CoverSource pickCoverSource(bool custom,bool aurora,bool unity,
                            bool live){
  if(custom) return CoverSource::Custom;
  if(aurora) return CoverSource::Aurora;
  if(unity) return CoverSource::XboxUnity;
  if(live) return CoverSource::XboxLive;
  return CoverSource::None;
}
std::vector<AuroraImportItem> auroraImportPlan(
    const std::vector<AuroraImportItem>& titles,
    const std::vector<std::uint32_t>& cachedCovers,
    const std::vector<std::uint32_t>& cachedBackgrounds){
  std::vector<AuroraImportItem> plan;
  auto has=[&](const std::vector<std::uint32_t>& v,std::uint32_t id){
    return std::find(v.begin(),v.end(),id)!=v.end(); };
  for(AuroraImportItem item:titles){
    item.needCover=!has(cachedCovers,item.titleId);
    item.needBackground=!has(cachedBackgrounds,item.titleId);
    if(item.needCover||item.needBackground) plan.push_back(item);
  }
  return plan;
}
} // namespace metrone
