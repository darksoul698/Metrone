#include "retro/systems.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>
namespace metrone {
// Pastas/cores: instalacao real do dono (Hdd1:\Apps\Salvia360,
// foto 2026-12-19) + layout do README do Salvia. Nome da aba no
// formato original do console; config/<emu>.cfg (name=) manda
// quando existe. Formato: proporcao/resolucao/midia/botoes do
// hardware original, p/ detalhes e Modal Y (docs/RETRO.md).
// id, aba, thumbnails, core .xex, extensoes, faixa, cor,
// pasta roms/, proporcao, resolucao, midia, botoes, core libretro
const std::vector<RetroSystem>& retroSystems(){
  static const std::vector<RetroSystem> t={
   {"nes","NES / Famicom","Nintendo - Nintendo Entertainment System",
    "Nestopia.xex",{"nes","fds","unf","unif","zip"},"homebrew",
    0xFFC62828u,"nes","4:3","256x240","cartucho","A B Start Select",
    "Nestopia"},
   {"snes","Super Nintendo / Super Famicom",
    "Nintendo - Super Nintendo Entertainment System",
    "Snes9x.xex",{"sfc","smc","fig","gd3","gd7","dx2","bsx","swc","zip"},
    "homebrew",0xFF6A4C93u,"snes","4:3","256x224","cartucho",
    "A B X Y L R Start Select","Snes9x"},
   {"genesis","Megadrive / Genesis","Sega - Mega Drive - Genesis",
    "Genesis-Plus-GX.xex",
    {"md","smd","gen","sgd","68k","m3u","bin","zip"},"homebrew",
    0xFF1565C0u,"Genesis","4:3","320x224","cartucho",
    "A B C X Y Z Start","Genesis Plus GX"},
   {"megacd","Mega CD / Sega CD","Sega - Mega-CD - Sega CD",
    "Genesis-Plus-GX.xex",{"cue","chd","iso","m3u","bin"},"homebrew",
    0xFF0277BDu,"megacd","4:3","320x224","CD","A B C X Y Z Start",
    "Genesis Plus GX"},
   {"sega32x","Sega 32X","Sega - 32X","picodrive.xex",
    {"32x","zip"},"homebrew",0xFF283593u,"sega32x","4:3","320x224",
    "cartucho","A B C X Y Z Start","PicoDrive"},
   {"sms","Master System / SG-1000",
    "Sega - Master System - Mark III","Genesis-Plus-GX.xex",
    {"sms","bms","sg","zip"},"homebrew",0xFF00838Fu,"sms","4:3",
    "256x192","cartucho","1 2","Genesis Plus GX"},
   {"gg","Game Gear","Sega - Game Gear","Genesis-Plus-GX.xex",
    {"gg","zip"},"homebrew",0xFF00695Cu,"gg","10:9","160x144",
    "cartucho","1 2 Start","Genesis Plus GX"},
   {"gb","Game Boy / Game Boy Color","Nintendo - Game Boy Color",
    "Gambatte.xex",{"gb","gbc","dmg","zip"},"homebrew",0xFF558B2Fu,
    "gb","10:9","160x144","cartucho","A B Start Select","Gambatte"},
   {"gba","Game Boy Advance","Nintendo - Game Boy Advance",
    "mgba.xex",{"gba","zip"},"homebrew",0xFF4527A0u,"gba","3:2",
    "240x160","cartucho","A B L R Start Select","mGBA"},
   {"n64","Nintendo 64","Nintendo - Nintendo 64","xbox64.xex",
    {"n64","z64","v64","zip"},"homebrew",0xFF2E7D32u,"n64","4:3",
    "320x240","cartucho","A B Z L R C Start","Xbox64"},
   {"virtualboy","Virtual Boy","Nintendo - Virtual Boy",
    "beetle-vb.xex",{"vb","vboy","bin","zip"},"homebrew",0xFFB71C1Cu,
    "virtualboy","12:7","384x224","cartucho","A B L R Start Select",
    "Beetle VB"},
   {"pce","PC Engine / TurboGrafx-16",
    "NEC - PC Engine - TurboGrafx 16","beetle-pce.xex",
    {"pce","zip"},"homebrew",0xFFEF6C00u,"pce","4:3","256x224",
    "HuCard","I II Run Select","Beetle PCE"},
   {"pcecd","PC Engine CD / TurboGrafx-CD",
    "NEC - PC Engine CD - TurboGrafx-CD","beetle-pce.xex",
    {"cue","chd","ccd","toc","m3u","zip"},"homebrew",0xFFF57C00u,
    "pcecd","4:3","256x224","CD","I II Run Select","Beetle PCE"},
   {"pcfx","PC-FX / SuperGrafx","NEC - PC-FX","beetle-pce-fx.xex",
    {"pce","sgx","cue","chd","zip"},"homebrew",0xFFAD1457u,"pcfx",
    "4:3","256x224","CD / HuCard","I II III IV V VI Run Select",
    "Beetle PC-FX"},
   {"psx","PlayStation","Sony - PlayStation","pcsxr-360.xex",
    {"iso","chd","bin","cue","m3u","img","mdf","pbp","cbn"},
    "homebrew",0xFF37474Fu,"psx","4:3","320x240","CD",
    "triangulo circulo X quadrado L1 L2 R1 R2 Start Select",
    "PCSXR-360"},
   {"3do","3DO","The 3DO Company - 3DO","3dox.xex",
    {"iso","bin","cue","chd"},"homebrew",0xFF4E342Eu,"3do","4:3",
    "320x240","CD","A B C P X L R","3DOx"},
   {"fbneo","Arcade FBNeo","FBNeo - Arcade Games",
    "mame-2003-plus.xex",{"zip","7z","cue","ccd","chd"},"homebrew",
    0xFFF9A825u,"fbneo","4:3","variavel","placa arcade",
    "1-6 botoes Start Coin","FinalBurn Neo"},
   {"mame2003","M.A.M.E.","MAME","mame-2003-plus.xex",{"zip"},
    "homebrew",0xFFEF6C00u,"mame2003","4:3","variavel",
    "placa arcade","1-6 botoes Start Coin","MAME 2003-Plus"},
   {"arcade","Arcade","MAME","mame-2003-plus.xex",{"zip","7z"},
    "homebrew",0xFFF9A825u,"arcade","4:3","variavel","placa arcade",
    "1-6 botoes Start Coin","MAME 2003-Plus"},
   {"neogeo","Neo Geo","SNK - Neo Geo","mame-2003-plus.xex",
    {"zip","7z"},"homebrew",0xFFAD1457u,"neogeo","4:3","320x224",
    "cartucho","A B C D Start","FBNeo"},
   {"ngp","Neo Geo Pocket","SNK - Neo Geo Pocket",
    "mame-2003-plus.xex",{"zip"},"homebrew",0xFF6A1B9Au,"ngp",
    "20:19","160x152","cartucho","A B Option","FBNeo"},
   {"ngp-beetle","Neo Geo Pocket (Beetle)","SNK - Neo Geo Pocket",
    "beetle-ngp.xex",{"zip","ngp","ngc","ngpc","npc"},"homebrew",
    0xFF7B1FA2u,"ngp-beetle","20:19","160x152","cartucho",
    "A B Option","Beetle NGP"},
   {"atarilynx","Atari Lynx","Atari - Lynx","beetle-lynx.xex",
    {"lnx","lyx","bll","o","zip"},"homebrew",0xFF795548u,"atarilynx",
    "8:5","160x102","cartucho","A B Option 1 Option 2","Beetle Lynx"},
   {"atari2600","Atari 2600","Atari - 2600","stella2014.xex",
    {"a26","bin","zip"},"homebrew",0xFF8D6E63u,"atari2600","4:3",
    "160x192","cartucho","1 botao","Stella"},
   {"atari5200","Atari 5200","Atari - 5200","atari-800.xex",
    {"xfd","atr","dcm","cas","bin","a52","zip","atx","car","rom",
     "com","xex","m3u"},"homebrew",0xFF6D4C41u,"atari5200","4:3",
    "320x192","cartucho","2 botoes Start Pause Reset","Atari800"},
   {"atari800","Atari 8-bit","Atari - 8-bit","atari-800.xex",
    {"xfd","atr","dcm","cas","bin","a52","zip","atx","car","rom",
     "com","xex","m3u"},"homebrew",0xFF5D4037u,"atari800","4:3",
    "320x192","disquete / cartucho","teclado + joystick","Atari800"},
   {"c64","Commodore 64","Commodore - 64","frodo-c64_sc.xex",
    {"d64","t64","x64","p00","prg","lnx","m3u","zip"},"homebrew",
    0xFF283593u,"c64","4:3","320x200","disquete / fita",
    "teclado + joystick","Frodo"},
   {"amiga500","Amiga 500","Commodore - Amiga","puae.xex",
    {"adf","adz","dms","fdi","raw","ipf","hdf","hdz","lha","slave",
     "info","cue","ccd","nrg","mds","iso","chd","uae","m3u","zip",
     "7z"},"homebrew",0xFF1565C0u,"amiga500","4:3","320x256",
    "disquete","teclado + mouse/joystick","PUAE"},
   {"amiga1200","Amiga 1200","Commodore - Amiga","puae2021.xex",
    {"adf","adz","dms","fdi","raw","ipf","hdf","hdz","lha","slave",
     "info","cue","ccd","nrg","mds","iso","chd","uae","m3u","zip",
     "7z"},"homebrew",0xFF1976D2u,"amiga1200","4:3","320x256",
    "disquete / HD","teclado + mouse/joystick","PUAE 2021"},
   {"amigacd32","Amiga CD32","Commodore - CD32","puae2021.xex",
    {"adf","adz","dms","fdi","raw","ipf","hdf","hdz","lha","slave",
     "info","cue","ccd","nrg","mds","iso","chd","uae","m3u","zip",
     "7z"},"homebrew",0xFF0D47A1u,"amigacd32","4:3","320x256","CD",
    "vermelho azul verde amarelo L R Play","PUAE 2021"},
   {"msx","MSX","Microsoft - MSX","mame-2003-plus.xex",{"zip"},
    "homebrew",0xFF00838Fu,"msx","4:3","256x192",
    "cartucho / disquete","teclado + joystick","FBNeo"},
   {"msx2","MSX / MSX2 / MSX2+","Microsoft - MSX2","blueMSX.xex",
    {"zip","rom","ri","mx1","mx2","dsk","col","sg","sc","sf","cas",
     "m3u"},"homebrew",0xFF0097A7u,"msx2","4:3","256x212",
    "cartucho / disquete","teclado + joystick","blueMSX"},
   {"spectrum","ZX Spectrum","Sinclair - ZX Spectrum +3",
    "mame-2003-plus.xex",{"zip"},"homebrew",0xFF212121u,"spectrum",
    "4:3","256x192","fita / disquete","teclado","FBNeo"},
   {"wonderswan","WonderSwan / Color","Bandai - WonderSwan Color",
    "beetle-wswan.xex",{"ws","wsc","zip"},"homebrew",0xFF00897Bu,
    "wonderswan","14:9","224x144","cartucho","A B Start",
    "Beetle WonderSwan"},
   {"x68000","Sharp X68000","Sharp - X68000","px68k.xex",
    {"dim","img","d88","88d","hdm","dup","2hd","xdf","hdf","cmd",
     "m3u"},"homebrew",0xFF37474Fu,"x68000","4:3","512x512",
    "disquete / HD","teclado + mouse/joystick","PX68k"},
   {"dos","MS-DOS","DOS","dosbox-pure.xex",
    {"zip","dosz","exe","com","bat","iso","chd","cue","ins","img",
     "ima","vhd","jrc","m3u","m3u8","conf"},"homebrew",0xFF263238u,
    "dos","4:3","320x200","disquete / CD","teclado + mouse",
    "DOSBox Pure"},
   {"scummvm","ScummVM","ScummVM","scummvm.xex",
    {"scummvm","svm"},"homebrew",0xFF6A4C93u,"scummvm","4:3",
    "320x200","CD / HD","mouse","ScummVM"},
   {"prboom","Doom","Doom","prboom.xex",{"wad"},"homebrew",
    0xFFB71C1Cu,"prboom","4:3","320x200","WAD","teclado + mouse",
    "PrBoom"},
   {"quake","Quake","Quake","tyrquake.xex",{"pak"},"homebrew",
    0xFF4E342Eu,"quake","4:3","320x240","PAK","teclado + mouse",
    "TyrQuake"},
   {"cannonball","OutRun (Cannonball)","Cannonball",
    "cannonball.xex",{"game"},"homebrew",0xFFF9A825u,"cannonball",
    "4:3","320x224","placa arcade","volante + pedais","Cannonball"},
  };
  return t;
}
std::string retroCartSizeLabel(const std::string& systemId,
                               std::uint64_t sizeBytes){
  if(sizeBytes==0) return "";
  std::uint64_t bytes=sizeBytes;
  if(bytes>512&&bytes%1024==512) bytes-=512;  // header copiador
  const RetroSystem* sys=findRetroSystem(systemId);
  bool cartridge=sys&&(sys->media.find("cartucho")!=
      std::string::npos||sys->media=="HuCard");
  char buf[32];
  if(cartridge){
    double mbit=(double)bytes*8.0/1048576.0;
    if(mbit>=0.95){
      double rounded=std::round(mbit*2.0)/2.0;
      if(rounded==std::floor(rounded))
        std::snprintf(buf,sizeof buf,"%d MEGA",(int)rounded);
      else
        std::snprintf(buf,sizeof buf,"%.1f MEGA",rounded);
      return buf;
    }
    std::snprintf(buf,sizeof buf,"%llu KB",
                  (unsigned long long)std::llround(
                      (double)bytes/1024.0));
    return buf;
  }
  if(bytes>=1048576){
    double mb=(double)bytes/1048576.0;
    if(mb>=100||mb==std::floor(mb))
      std::snprintf(buf,sizeof buf,"%d MB",(int)std::llround(mb));
    else std::snprintf(buf,sizeof buf,"%.1f MB",mb);
    return buf;
  }
  std::snprintf(buf,sizeof buf,"%llu KB",
                (unsigned long long)std::llround(
                    (double)bytes/1024.0));
  return buf;
}
std::string retroFormatLine(const RetroSystem& s){
  return s.aspect+" - "+s.resolution+" - "+s.media+" - "+s.buttons;
}
static std::string lowerOf(std::string s){
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s;
}
const RetroSystem* findRetroSystem(const std::string& id){
  std::string key=lowerOf(id);
  // Apelidos das pastas/ids antigos do dono e do gerador.
  static const std::map<std::string,std::string> alias={
    {"megadrive","genesis"},{"ps1","psx"},{"playstation","psx"},
    {"vb","virtualboy"},{"lynx","atarilynx"},{"doom","prboom"},
    {"wswan","wonderswan"},{"segacd","megacd"}};
  auto a=alias.find(key); if(a!=alias.end()) key=a->second;
  for(const auto& s:retroSystems())
    if(s.id==key||lowerOf(s.romFolder)==key) return &s;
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
  return lowerOf(b.substr(d+1));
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
