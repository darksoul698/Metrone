#include "assets/font.h"
#include <algorithm>
#include "assets/asset_format.h"
namespace metrone {
namespace af=assetfmt;
const Glyph* Subfont::find(std::uint32_t cp) const {
  auto it=std::lower_bound(glyphs.begin(),glyphs.end(),cp,
      [](const Glyph& g,std::uint32_t v){return g.codepoint<v;});
  return (it!=glyphs.end()&&it->codepoint==cp)?&*it:nullptr;
}
const Subfont* Font::text(int nominal) const {
  const Subfont* best=nullptr; int bestDiff=1<<30;
  int n=(int)subfonts.size();
  for(int i=0;i<n&&i<af::kIconSubfont;i++){
    int d=std::abs(subfonts[i].nominal-nominal);
    if(d<bestDiff){bestDiff=d;best=&subfonts[i];}
  }
  return best;
}
const Subfont* Font::icons() const {
  return (int)subfonts.size()>af::kIconSubfont
      ? &subfonts[af::kIconSubfont] : nullptr;
}
bool parseFont(const std::uint8_t* d,size_t size,Font& out){
  if(!d||size<(size_t)af::kFontHeaderBytes) return false;
  for(int i=0;i<4;i++) if(d[i]!=(std::uint8_t)af::kFontMagic[i]) return false;
  if(af::rd16(d+4)!=1) return false;                    // versao
  Font f;
  f.atlasW=af::rd16(d+6); f.atlasH=af::rd16(d+8);
  int nSub=af::rd16(d+10); f.scalePct=af::rd16(d+12);
  if(f.atlasW<=0||f.atlasH<=0||f.atlasW>4096||f.atlasH>4096) return false;
  if(nSub<=0||nSub>32||f.scalePct<50||f.scalePct>400) return false;
  size_t pos=af::kFontHeaderBytes;
  for(int s=0;s<nSub;s++){
    if(pos+af::kSubfontHeaderBytes>size) return false;
    Subfont sf;
    sf.nominal=af::rd16(d+pos); sf.ascent=af::rd16(d+pos+2);
    sf.lineHeight=af::rd16(d+pos+4);
    int nGlyph=af::rd16(d+pos+6); pos+=af::kSubfontHeaderBytes;
    if(nGlyph<=0||nGlyph>4096||sf.nominal<=0||sf.nominal>256) return false;
    if(pos+(size_t)nGlyph*af::kGlyphBytes>size) return false;
    sf.glyphs.reserve(nGlyph);
    for(int g=0;g<nGlyph;g++,pos+=af::kGlyphBytes){
      Glyph gl;
      gl.codepoint=af::rd32(d+pos);
      gl.x=af::rd16(d+pos+4); gl.y=af::rd16(d+pos+6);
      gl.w=af::rd16(d+pos+8); gl.h=af::rd16(d+pos+10);
      gl.offX=af::rdI16(d+pos+12); gl.offY=af::rdI16(d+pos+14);
      gl.advance=af::rd16(d+pos+16);
      if(gl.x+gl.w>f.atlasW||gl.y+gl.h>f.atlasH) return false;
      sf.glyphs.push_back(gl);
    }
    std::sort(sf.glyphs.begin(),sf.glyphs.end(),
        [](const Glyph& a,const Glyph& b){return a.codepoint<b.codepoint;});
    f.subfonts.push_back(std::move(sf));
  }
  size_t atlasBytes=(size_t)f.atlasW*f.atlasH;
  if(pos+atlasBytes!=size) return false;   // tamanho exato, sem sobra
  f.atlas.assign(d+pos,d+pos+atlasBytes);
  out=std::move(f);
  return true;
}
int mergeIconFont(Font& font,const Font& icons){
  if(!font.valid()||icons.subfonts.empty()||icons.atlas.empty())
    return 0;
  const Subfont* best=nullptr;
  for(const Subfont& sf:icons.subfonts)
    if(!best||sf.nominal>best->nominal) best=&sf;
  if(!best||best->glyphs.empty()) return 0;
  int newW=std::max(font.atlasW,icons.atlasW);
  int newH=font.atlasH+icons.atlasH;
  if(newW>4096||newH>4096) return 0;
  std::vector<std::uint8_t> atlas((size_t)newW*newH,0);
  for(int y=0;y<font.atlasH;y++)
    std::copy_n(font.atlas.begin()+(size_t)y*font.atlasW,
                font.atlasW,atlas.begin()+(size_t)y*newW);
  for(int y=0;y<icons.atlasH;y++)
    std::copy_n(icons.atlas.begin()+(size_t)y*icons.atlasW,
                icons.atlasW,
                atlas.begin()+(size_t)(font.atlasH+y)*newW);
  Subfont merged=*best;
  // Nominal na escala do atlas da fonte (HD=150%): drawIcon
  // normaliza por scalePct, entao o nominal acompanha.
  merged.nominal=std::max(1,best->nominal*font.scalePct/100);
  merged.ascent=merged.nominal;
  merged.lineHeight=merged.nominal+4;
  for(Glyph& g:merged.glyphs) g.y+=font.atlasH;
  while((int)font.subfonts.size()<=af::kIconSubfont){
    Subfont pad; pad.nominal=15; pad.ascent=12; pad.lineHeight=18;
    font.subfonts.push_back(pad);
  }
  font.subfonts[af::kIconSubfont]=merged;
  font.atlasW=newW; font.atlasH=newH;
  font.atlas=std::move(atlas);
  return (int)merged.glyphs.size();
}
Font fallbackFont(){
  Font f; f.atlasW=256; f.atlasH=256; f.fallback=true;
  f.atlas.assign((size_t)f.atlasW*f.atlasH,0);
  // Caixa vazada 8x12 desenhada no atlas; todos os ASCII apontam p/ ela.
  for(int y=0;y<12;y++) for(int x=0;x<8;x++)
    if(x==0||y==0||x==7||y==11) f.atlas[y*f.atlasW+x]=255;
  Subfont sf; sf.nominal=15; sf.ascent=12; sf.lineHeight=18;
  for(std::uint32_t cp=0x20;cp<0x7F;cp++){
    Glyph g; g.codepoint=cp; g.w=8; g.h=12; g.offY=0;
    g.advance=(cp==0x20)?5:10;
    sf.glyphs.push_back(g);
  }
  f.subfonts.push_back(sf);
  return f;
}
std::uint32_t nextUtf8(const std::string& s,size_t& pos){
  if(pos>=s.size()) return 0;
  std::uint8_t c=(std::uint8_t)s[pos];
  if(c<0x80){ pos++; return c; }
  int extra=(c>=0xF0)?3:(c>=0xE0)?2:(c>=0xC0)?1:-1;
  if(extra<0||pos+extra>=s.size()){ pos++; return 0xFFFD; }
  std::uint32_t cp=c&(0x7F>>extra);
  for(int i=1;i<=extra;i++){
    std::uint8_t cc=(std::uint8_t)s[pos+i];
    if((cc&0xC0)!=0x80){ pos++; return 0xFFFD; }
    cp=(cp<<6)|(cc&0x3F);
  }
  pos+=extra+1;
  return cp;
}
} // namespace metrone
