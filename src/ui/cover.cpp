#include "ui/cover.h"
#include "assets/font.h"  // nextUtf8
namespace metrone {
// Paleta escura e agradavel (base, realce): nada de verde chapado
// igual para todos; o hash escolhe, o olho distingue a estante.
static const std::uint32_t kPalette[][2]={
  {0xFF173F35u,0xFF1F6B57u},{0xFF1B2A52u,0xFF2C4A8Au},
  {0xFF4A1E3Cu,0xFF7A3263u},{0xFF5A2A12u,0xFF96501Fu},
  {0xFF123A4Au,0xFF1E6B84u},{0xFF3D1E5Au,0xFF62369Au},
  {0xFF571F24u,0xFF93333Du},{0xFF27400Fu,0xFF476E1Du},
  {0xFF0F3D3Au,0xFF1C6E68u},{0xFF4A3A0Fu,0xFF84681Cu},
  {0xFF232946u,0xFF3E4A7Au},{0xFF40231Au,0xFF6E4232u}};
static std::uint32_t hashGame(const Game& g){
  std::uint32_t h=2166136261u;  // FNV-1a
  auto mix=[&](std::uint8_t b){ h^=b; h*=16777619u; };
  for(int s=0;s<32;s+=8) mix((std::uint8_t)(g.titleId>>s));
  for(char c:g.name) mix((std::uint8_t)c);
  return h;
}
std::uint32_t coverColor(const Game& g){
  return kPalette[hashGame(g)%12][0]; }
std::uint32_t coverColorLight(const Game& g){
  return kPalette[hashGame(g)%12][1]; }
std::string coverInitial(const std::string& name){
  size_t pos=0;
  while(pos<name.size()){
    size_t start=pos;
    std::uint32_t cp=nextUtf8(name,pos);
    bool letter=(cp>='A'&&cp<='Z')||(cp>='a'&&cp<='z')||cp>=0xC0;
    bool digit=cp>='0'&&cp<='9';
    if(letter||digit){
      std::string s=name.substr(start,pos-start);
      if(cp>='a'&&cp<='z') s[0]=(char)(cp-'a'+'A');
      return s;
    }
  }
  return "?";
}
Platform platformForContentType(std::uint32_t titleId,
                                std::uint32_t contentType){
  if(contentType==0x000D0000u||(titleId>>16)==0x5841)
    return Platform::Xbla;
  if(contentType==0x00005000u) return Platform::XboxOriginal;
  if(contentType==0x00000002u) return Platform::Indie;
  return Platform::Xbox360;
}
} // namespace metrone
