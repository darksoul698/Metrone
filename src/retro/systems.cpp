#include "retro/systems.h"
#include <algorithm>
#include <cctype>
namespace metrone {
// Cores libretro usuais por sistema. No Xbox 360 o RetroArch e uma
// build antiga: nem todo core abaixo existe/foi portado p/ 360.
// Validar no console; trocar e so config (retro_core_<sistema>).
const std::vector<RetroSystem>& retroSystems(){
  static const std::vector<RetroSystem> t={
   {"nes","NES","Nintendo - Nintendo Entertainment System",
    "fceumm_libretro.xex",{"nes","zip","7z"},"homebrew",0xFFC62828u},
   {"snes","Super Nintendo","Nintendo - Super Nintendo Entertainment System",
    "snes9x_libretro.xex",{"sfc","smc","zip","7z"},"homebrew",0xFF6A4C93u},
   {"genesis","Mega Drive","Sega - Mega Drive - Genesis",
    "genesis_plus_gx_libretro.xex",{"md","gen","smd","bin","zip","7z"},
    "homebrew",0xFF1565C0u},
   {"sms","Master System","Sega - Master System - Mark III",
    "genesis_plus_gx_libretro.xex",{"sms","gg","zip","7z"},
    "homebrew",0xFF00838Fu},
   {"gb","Game Boy / Color","Nintendo - Game Boy Color",
    "gambatte_libretro.xex",{"gb","gbc","zip","7z"},"homebrew",0xFF558B2Fu},
   {"gba","Game Boy Advance","Nintendo - Game Boy Advance",
    "mgba_libretro.xex",{"gba","zip","7z"},"homebrew",0xFF4527A0u},
   {"pce","PC Engine","NEC - PC Engine - TurboGrafx 16",
    "mednafen_pce_fast_libretro.xex",{"pce","zip","7z"},
    "homebrew",0xFFEF6C00u},
   {"neogeo","Neo Geo","SNK - Neo Geo",
    "fbneo_libretro.xex",{"zip","7z"},"homebrew",0xFFAD1457u},
   {"arcade","Arcade","MAME",
    "fbneo_libretro.xex",{"zip","7z"},"homebrew",0xFFF9A825u},
   {"ps1","PlayStation","Sony - PlayStation",
    "pcsx_rearmed_libretro.xex",{"cue","chd","pbp","iso","m3u","bin"},
    "homebrew",0xFF37474Fu},
   {"n64","Nintendo 64","Nintendo - Nintendo 64",
    "mupen64plus_next_libretro.xex",{"n64","z64","v64","zip","7z"},
    "homebrew",0xFF2E7D32u},
  };
  return t;
}
const RetroSystem* findRetroSystem(const std::string& id){
  for(const auto& s:retroSystems()) if(s.id==id) return &s;
  return nullptr;
}
bool retroAccepts(const RetroSystem& sys,const std::string& ext){
  return std::find(sys.extensions.begin(),sys.extensions.end(),ext)
         !=sys.extensions.end();
}
const RetroSystem* retroSystemForExtension(const std::string& ext){
  if(ext=="zip"||ext=="7z"||ext=="bin") return nullptr;  // ambiguo
  for(const auto& s:retroSystems()) if(retroAccepts(s,ext)) return &s;
  return nullptr;
}
static std::string baseName(const std::string& p){
  size_t s=p.find_last_of("/\\");
  return s==std::string::npos?p:p.substr(s+1);
}
std::string fileExtension(const std::string& path){
  std::string b=baseName(path);
  size_t d=b.find_last_of('.');
  if(d==std::string::npos||d==0) return "";
  std::string e=b.substr(d+1);
  for(char& c:e) c=(char)std::tolower((unsigned char)c);
  return e;
}
std::string fileStem(const std::string& path){
  std::string b=baseName(path);
  size_t d=b.find_last_of('.');
  return d==std::string::npos?b:b.substr(0,d);
}
std::string joinPath(const std::string& a,const std::string& b){
  if(a.empty()) return b;
  if(b.empty()) return a;
  char last=a.back();
  return (last=='/'||last=='\\')?a+b:a+"/"+b;
}
} // namespace metrone
