#include "render/text.h"
namespace metrone {
static const Glyph* glyphFor(const Subfont& sf,std::uint32_t cp){
  if(const Glyph* g=sf.find(cp)) return g;
  if(const Glyph* g=sf.find(0xFFFD)) return g;
  return sf.find('?');
}
float measureText(const Font& font,int nominal,const std::string& utf8,
                  float scale){
  const Subfont* sf=font.text(nominal);
  if(!sf) return 0;
  float k=scale*100.0f/font.scalePct;
  float w=0; size_t pos=0;
  while(pos<utf8.size()){
    std::uint32_t cp=nextUtf8(utf8,pos);
    if(const Glyph* g=glyphFor(*sf,cp)) w+=g->advance*k;
  }
  return w;
}
std::string truncateText(const Font& font,int nominal,
                         const std::string& utf8,float maxW,float scale){
  if(maxW<=0) return "";
  if(measureText(font,nominal,utf8,scale)<=maxW) return utf8;
  const std::string dots="\u2026";
  float dotsW=measureText(font,nominal,dots,scale);
  if(dotsW>maxW) return "";
  // Corta por fronteira de codepoint ate caber com as reticencias.
  std::string best;
  size_t pos=0;
  while(pos<utf8.size()){
    size_t start=pos; nextUtf8(utf8,pos);
    std::string cand=utf8.substr(0,pos);
    while(!cand.empty()&&cand.back()==' ') cand.pop_back();
    if(measureText(font,nominal,cand,scale)+dotsW<=maxW) best=cand;
    else { (void)start; break; }
  }
  return best+dots;
}
float drawTextQuads(QuadBatcher& batch,const Font& font,int nominal,
                    const std::string& utf8,float x,float baselineY,
                    std::uint32_t argb,int atlasTextureId,float scale){
  const Subfont* sf=font.text(nominal);
  if(!sf||font.atlasW<=0||font.atlasH<=0) return 0;
  // Metricas do .bin estao na escala do atlas (HD=150%); normaliza.
  float k=scale*100.0f/font.scalePct;
  float pen=x; size_t pos=0;
  while(pos<utf8.size()){
    std::uint32_t cp=nextUtf8(utf8,pos);
    const Glyph* g=glyphFor(*sf,cp);
    if(!g) continue;
    if(g->w>0&&g->h>0&&cp!=0x20){
      DrawQuad q;
      q.rect={pen+g->offX*k,baselineY-(sf->ascent-g->offY)*k,
              g->w*k,g->h*k};
      q.uv={(float)g->x/font.atlasW,(float)g->y/font.atlasH,
            (float)(g->x+g->w)/font.atlasW,
            (float)(g->y+g->h)/font.atlasH};
      q.argb=argb; q.textureId=atlasTextureId;
      batch.push(q);
    }
    pen+=g->advance*k;
  }
  return pen-x;
}
float drawIcon(QuadBatcher& batch,const Font& font,
               std::uint32_t codepoint,float size,float x,
               float baselineY,std::uint32_t argb,int atlasTextureId){
  const Subfont* sf=font.icons();
  if(!sf||font.atlasW<=0||font.atlasH<=0) return 0;
  const Glyph* g=sf->find(codepoint);
  if(!g||g->w<=0||g->h<=0) return 0;
  float k=size/(float)sf->nominal*100.0f/font.scalePct;
  DrawQuad q;
  q.rect={x,baselineY-size,size,size};
  q.uv={(float)g->x/font.atlasW,(float)g->y/font.atlasH,
        (float)(g->x+g->w)/font.atlasW,
        (float)(g->y+g->h)/font.atlasH};
  q.argb=argb; q.textureId=atlasTextureId;
  batch.push(q);
  return size;
}
} // namespace metrone
