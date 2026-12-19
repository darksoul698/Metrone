// Testes de assets externos .bin (fonte MTF1, faixa MTBX, fallback).
// Rodar da raiz do repo: le os assets de exemplo gerados por tools/.
#include <cstdio>
#include <cstring>
#include "assets/assets.h"
#include "render/text.h"
using namespace metrone;
static int failures=0;
#define CHECK(cond) do{ if(!(cond)){ std::printf("FALHOU %s:%d %s\n",__FILE__,__LINE__,#cond); failures++; } }while(0)
int main(){
  // Round-trip: empacotado por tools/pack_font.py -> loader C++
  std::vector<std::uint8_t> bytes;
  CHECK(readFileBytes("assets/fontes/fontes.bin",bytes));
  Font font;
  CHECK(parseFont(bytes.data(),bytes.size(),font));
  CHECK(font.atlasW==1024&&font.atlasH==1024&&font.scalePct==100);
  CHECK(font.subfonts.size()==11);          // 10 texto + 1 icones
  const Subfont* sf=font.text(15);
  CHECK(sf&&sf->nominal==15);
  const Glyph* a=sf?sf->find('A'):nullptr;
  CHECK(a&&a->w>0&&a->h>0&&a->advance>0);
  CHECK(sf&&sf->find(0xE7));                // c-cedilha no charset
  CHECK(font.icons()&&font.icons()->find(0xE700));
  // Atlas tem cobertura de verdade (nao e tudo zero)
  long nonzero=0; for(auto v:font.atlas) if(v) nonzero++;
  CHECK(nonzero>50000);
  // Texto: medir e desenhar vira quads do atlas
  float w=measureText(font,17,"Continuar jogando");
  CHECK(w>80&&w<220);
  QuadBatcher batch;
  float drawn=drawTextQuads(batch,font,17,"Halo 3",69,500,0xFFFFFFFFu,7);
  CHECK(drawn>20);
  CHECK(batch.quads().size()==5);           // espaco nao desenha
  CHECK(batch.quads()[0].textureId==7);
  // Compacta: mesmos nominais, avancos menores ou iguais
  std::vector<std::uint8_t> cbytes;
  CHECK(readFileBytes("assets/fontes/fontes_c.bin",cbytes));
  Font compact;
  CHECK(parseFont(cbytes.data(),cbytes.size(),compact));
  CHECK(measureText(compact,17,"Continuar jogando")<=w);
  // Faixa DXT1 empacotada -> loader -> decode ARGB
  std::vector<std::uint8_t> bbytes;
  CHECK(readFileBytes("assets/faixas/faixa_360.bin",bbytes));
  Image banner;
  CHECK(parseImage(bbytes.data(),bbytes.size(),banner));
  CHECK(banner.w==94&&banner.h==512&&banner.dxt1);
  auto argb=banner.toArgb();
  CHECK(argb.size()==(size_t)94*512);
  CHECK((argb[0]>>24)==0xFF);
  // Corrompido/ausente: parse recusa, manager cai no fallback
  auto bad=bbytes; bad[0]='X';
  Image img2; CHECK(!parseImage(bad.data(),bad.size(),img2));
  CHECK(!parseImage(bbytes.data(),100,img2));
  auto badf=bytes; badf.resize(badf.size()-10);
  Font f2; CHECK(!parseFont(badf.data(),badf.size(),f2));
  Assets missing([](const std::string&,std::vector<std::uint8_t>&){
    return false; });
  Config cfg;
  CHECK(!missing.loadFont(cfg));
  CHECK(missing.font().fallback&&missing.font().valid());
  CHECK(measureText(missing.font(),15,"abc")>0);
  const Image& fb=missing.banner(cfg,Platform::Xbla);
  CHECK(fb.fallback&&fb.w==94&&fb.h==512&&fb.toArgb().size()==(size_t)94*512);
  // Manager com disco real + cache
  Assets real;
  CHECK(real.loadFont(cfg)&&real.fontFromFile());
  // Icones Fluent fundidos do icones.bin (regressao foto
  // 2026-12-19: fonte de texto so tinha 0xE700+, icones 0xE000+
  // ficavam invisiveis).
  CHECK(real.font().icons()&&
        real.font().icons()->glyphs.size()>100);
  CHECK(real.font().icons()->find(0xE000));
  { QuadBatcher ib;
    CHECK(drawIcon(ib,real.font(),0xE000,22,10,40,0xFFFFFFFFu,7)==22);
    CHECK(ib.quads().size()==1&&ib.quads()[0].textureId==7);
    // Sem glifo: marcador solido, nunca nada.
    QuadBatcher mb;
    CHECK(drawIcon(mb,real.font(),0xE999,22,10,40,0xFFFFFFFFu,7)==22);
    CHECK(mb.quads().size()==1&&mb.quads()[0].textureId==-1); }
  // Baseline: topo do 'A' acima da baseline (formula antiga
  // punha o texto um ascent abaixo, no pe dos botoes).
  { QuadBatcher tb;
    drawTextQuads(tb,real.font(),15,"A",0,100,0xFFFFFFFFu,7);
    CHECK(tb.quads().size()==1&&tb.quads()[0].rect.y<100&&
          tb.quads()[0].rect.y>80); }
  CHECK(!real.banner(cfg,Platform::Xbox360).fallback);
  CHECK(&real.banner(cfg,Platform::Xbox360)==&real.banner(cfg,Platform::Xbox360));
  // Config: chaves novas ida-e-volta e caminhos
  Config c=parseConfig("fonte=alternativa\ntextocompacto=1\nfonte_hd=1\n"
                       "faixa=0\nfaixa_variante=xbla\n");
  CHECK(c.fontFamily=="alternativa"&&c.compactText&&c.hdFont);
  CHECK(!c.showBanner&&c.bannerVariant=="xbla");
  Config c2=parseConfig(serializeConfig(c));
  CHECK(c2.fontFamily==c.fontFamily&&c2.compactText==c.compactText);
  CHECK(c2.hdFont==c.hdFont&&c2.showBanner==c.showBanner);
  CHECK(c2.bannerVariant==c.bannerVariant);
  CHECK(fontAssetPath(c)=="assets/fontes/fontes_alt_c_hd.bin");
  CHECK(bannerAssetPath(c,Platform::Xbox360)=="assets/faixas/faixa_xbla.bin");
  Config d;
  CHECK(fontAssetPath(d)=="assets/fontes/fontes_hd.bin");
  CHECK(bannerAssetPath(d,Platform::Indie)=="assets/faixas/faixa_indie.bin");
  CHECK(parseConfig("fonte=lixo\nfaixa_variante=lixo\n").fontFamily=="padrao");
  if(failures){ std::printf("%d teste(s) de assets falharam\n",failures); return 1; }
  std::printf("testes de assets passaram\n");
  return 0;
}
