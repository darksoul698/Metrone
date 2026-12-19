#include "retro/cover_gen.h"
#include "retro/png_min.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
// Implementacao propria (sem biblioteca externa): inflate, PNG,
// compositor de capa e DXT1. Ver cover_gen.h.
namespace {
// ---------- compositor ----------
struct Rgb{ uint8_t r,g,b; };
struct FaixaInfo{ const char* nome; Rgb cor; };
FaixaInfo faixaInfo(const std::string& sysIn,
                    const std::string& display){
  std::string s=sysIn;
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  struct Row{ const char* id; const char* nome; Rgb cor; };
  static const Row rows[]={
    {"nes","Nintendo",{198,40,40}},
    {"snes","Super Nintendo",{106,76,147}},
    {"genesis","Mega Drive",{64,190,160}},
    {"megadrive","Mega Drive",{64,190,160}},
    {"megacd","Mega CD",{2,119,189}},
    {"sega32x","Sega 32X",{40,53,147}},
    {"sms","Master System",{200,30,40}},
    {"gg","Game Gear",{0,105,92}},
    {"gb","Game Boy",{85,139,47}},
    {"gba","Game Boy Advance",{69,39,160}},
    {"n64","Nintendo 64",{46,125,50}},
    {"psx","PlayStation",{55,71,79}},
    {"ps1","PlayStation",{55,71,79}},
    {"pce","PC Engine",{239,108,0}},
    {"pcecd","PC Engine CD",{245,124,0}},
    {"arcade","Arcade",{249,168,37}},
    {"fbneo","Arcade",{249,168,37}},
    {"mame2003","Arcade",{249,168,37}},
    {"atari2600","Atari 2600",{191,54,12}},
    {"atari5200","Atari 5200",{160,64,20}},
    {"atari800","Atari 800",{120,70,30}},
    {"lynx","Atari Lynx",{230,126,34}},
    {"atarilynx","Atari Lynx",{230,126,34}},
    {"c64","Commodore 64",{90,80,160}},
    {"amiga500","Amiga 500",{200,60,60}},
    {"amiga1200","Amiga 1200",{180,50,70}},
    {"amigacd32","Amiga CD32",{160,40,80}},
    {"3do","3DO",{78,52,46}},
    {"ngp","Neo Geo Pocket",{30,90,160}},
    {"vb","Virtual Boy",{183,28,28}},
    {"virtualboy","Virtual Boy",{183,28,28}},
    {"wswan","WonderSwan",{0,121,107}},
    {"wonderswan","WonderSwan",{0,121,107}},
    {"msx","MSX",{38,50,120}},{"msx2","MSX2",{38,50,120}},
    {"dos","MS-DOS",{60,60,60}},
    {"x68000","Sharp X68000",{80,80,90}},
    {"scummvm","ScummVM",{100,60,140}},
    {"doom","Doom",{140,30,20}},
    {"quake","Quake",{90,60,40}},
    {"cannonball","Arcade",{249,168,37}},
  };
  for(const Row& r:rows) if(s==r.id) return {r.nome,r.cor};
  return {display.empty()?(sysIn.empty()?"Retro":sysIn.c_str())
                         :display.c_str(),{70,70,80}};
}
// Fonte bitmap 5x7 propria (maiusculas/digitos) p/ fallback sem
// logo e corpo procedural. Cada glifo: 7 linhas de 5 bits.
const uint8_t* glyph(char c){
  struct G{ char c; uint8_t r[7]; };
  static const G gs[]={
   {'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},
   {'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},
   {'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},
   {'G',{14,17,16,23,17,17,15}},{'H',{17,17,17,31,17,17,17}},
   {'I',{14,4,4,4,4,4,14}},{'J',{7,2,2,2,2,18,12}},
   {'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},
   {'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},
   {'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},
   {'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},
   {'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},
   {'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},
   {'W',{17,17,17,21,21,27,17}},{'X',{17,10,4,4,4,10,17}},
   {'Y',{17,10,4,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},
   {'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},
   {'2',{14,17,1,2,4,8,31}},{'3',{31,2,4,2,1,17,14}},
   {'4',{2,6,10,18,31,2,2}},{'5',{31,16,30,1,1,17,14}},
   {'6',{6,8,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},
   {'8',{14,17,17,14,17,17,14}},{'9',{14,17,17,15,1,2,12}},
   {' ',{0,0,0,0,0,0,0}},{'-',{0,0,0,31,0,0,0}},
   {'/',{1,1,2,4,8,16,16}},{'.',{0,0,0,0,0,12,12}},
   {'&',{12,18,20,8,21,18,13}},{'!',{4,4,4,4,4,0,4}},
   {'?',{14,17,1,2,4,0,4}},{':',{0,12,12,0,12,12,0}},
  };
  if(c>='a'&&c<='z') c=(char)(c-32);
  for(const G& g:gs) if(g.c==c) return g.r;
  static const uint8_t blank[7]={0,0,0,0,0,0,0};
  return blank;
}
int textWidth(const std::string& t,int scale){
  return t.empty()?0:(int)t.size()*6*scale-scale;
}
void drawText(uint8_t* px,int W,int H,const std::string& t,
              int x,int y,int scale,Rgb cor){
  for(size_t i=0;i<t.size();i++){
    const uint8_t* g=glyph(t[i]);
    for(int r=0;r<7;r++) for(int c=0;c<5;c++){
      if(!(g[r]&(16>>c))) continue;
      for(int dy=0;dy<scale;dy++) for(int dx=0;dx<scale;dx++){
        int xx=x+(int)i*6*scale+c*scale+dx, yy=y+r*scale+dy;
        if(xx<0||yy<0||xx>=W||yy>=H) continue;
        uint8_t* p=px+((size_t)yy*W+xx)*4;
        p[0]=cor.r; p[1]=cor.g; p[2]=cor.b; p[3]=255;
      }
    }
  }
}
Rgb hsv(double h,double s,double v){
  double c=v*s, x=c*(1-std::fabs(std::fmod(h/60.0,2)-1)),
         m=v-c, r=0,g=0,b=0;
  if(h<60){r=c;g=x;} else if(h<120){r=x;g=c;}
  else if(h<180){g=c;b=x;} else if(h<240){g=x;b=c;}
  else if(h<300){r=x;b=c;} else {r=c;b=x;}
  return {(uint8_t)((r+m)*255),(uint8_t)((g+m)*255),
          (uint8_t)((b+m)*255)};
}
void setPx(uint8_t* px,int W,int x,int y,Rgb c){
  uint8_t* p=px+((size_t)y*W+x)*4;
  p[0]=c.r; p[1]=c.g; p[2]=c.b; p[3]=255;
}
// Desfoque de caixa separavel + escurecimento do corpo (fundo da
// arte horizontal). Raio grande, custo trivial em 424x536.
void blurDarkenBody(uint8_t* px,int W,int y0,int h){
  const int R=12;
  std::vector<uint8_t> tmp((size_t)W*h*4);
  for(int y=0;y<h;y++) for(int x=0;x<W;x++){
    long s[3]={0,0,0}; int n=0;
    for(int dx=-R;dx<=R;dx++){
      int xx=std::max(0,std::min(W-1,x+dx));
      const uint8_t* p=px+((size_t)(y0+y)*W+xx)*4;
      s[0]+=p[0]; s[1]+=p[1]; s[2]+=p[2]; n++;
    }
    uint8_t* o=&tmp[((size_t)y*W+x)*4];
    o[0]=(uint8_t)(s[0]/n); o[1]=(uint8_t)(s[1]/n);
    o[2]=(uint8_t)(s[2]/n); o[3]=255;
  }
  for(int y=0;y<h;y++) for(int x=0;x<W;x++){
    long s[3]={0,0,0}; int n=0;
    for(int dy=-R;dy<=R;dy++){
      int yy=std::max(0,std::min(h-1,y+dy));
      const uint8_t* p=&tmp[((size_t)yy*W+x)*4];
      s[0]+=p[0]; s[1]+=p[1]; s[2]+=p[2]; n++;
    }
    uint8_t* o=px+((size_t)(y0+y)*W+x)*4;
    o[0]=(uint8_t)(s[0]/n*45/100);
    o[1]=(uint8_t)(s[1]/n*45/100);
    o[2]=(uint8_t)(s[2]/n*45/100);
    o[3]=255;
  }
}
} // namespace
extern "C" {
int metrone_cover_compose(const char* system,const char* display,
                          const char* game,
                          const uint8_t* logo,int logoW,int logoH,
                          const uint8_t* art,int artW,int artH,
                          uint8_t** out_rgba){
  const int W=METRONE_COVER_W,H=METRONE_COVER_H,BAND=64;
  std::string sys=system?system:"", disp=display?display:"",
              name=game?game:"";
  std::vector<uint8_t> img((size_t)W*H*4,255);
  uint8_t* px=img.data();
  int bodyH=H-BAND;
  if(art&&artW>0&&artH>0){
    auto sample=[&](int xx,int yy,int ch)->double{
      xx=std::max(0,std::min(artW-1,xx));
      yy=std::max(0,std::min(artH-1,yy));
      return art[((size_t)yy*artW+xx)*4+ch];
    };
    // Desenha retangulo de destino amostrando a arte a partir de
    // (srcX0,srcY0) com escala dest/src, bilinear, sem deformar.
    auto drawArt=[&](int dx0,int dy0,int dw,int dh,
                     double srcX0,double srcY0,double scale){
      for(int y=0;y<dh;y++) for(int x=0;x<dw;x++){
        double sx=srcX0+(x+0.5)/scale-0.5;
        double sy=srcY0+(y+0.5)/scale-0.5;
        int ix=(int)std::floor(sx), iy=(int)std::floor(sy);
        double fx=sx-ix, fy=sy-iy;
        uint8_t* o=px+((size_t)(dy0+y)*W+dx0+x)*4;
        for(int ch=0;ch<3;ch++){
          double v=sample(ix,iy,ch)*(1-fx)*(1-fy)+
                   sample(ix+1,iy,ch)*fx*(1-fy)+
                   sample(ix,iy+1,ch)*(1-fx)*fy+
                   sample(ix+1,iy+1,ch)*fx*fy;
          o[ch]=(uint8_t)std::max(0.0,std::min(255.0,v));
        }
        o[3]=255;
      }
    };
    if(artW>artH){
      // Horizontal (caixa de SNES e afins): arte INTEIRA ajustada
      // pela largura no terco superior; o resto do corpo e a
      // propria arte em cover desfocada/escurecida. Sem nome
      // sobre a arte (a dash ja mostra o texto).
      double bgScale=std::max((double)W/artW,
                              (double)bodyH/artH);
      drawArt(0,BAND,W,bodyH,(artW-W/bgScale)/2,0,bgScale);
      blurDarkenBody(px,W,BAND,bodyH);
      int fitH=std::max(1,(int)std::round(
          (double)W*artH/artW));
      fitH=std::min(fitH,bodyH);
      int y0=BAND+(bodyH-fitH)/3;
      drawArt(0,y0,W,fitH,0,0,(double)W/artW);
    } else {
      // Vertical/quadrada: cover ancorado no topo, sem deformar.
      double scale=std::max((double)W/artW,
                            (double)bodyH/artH);
      drawArt(0,BAND,W,bodyH,(artW-W/scale)/2,0,scale);
    }
  } else {
    unsigned hash=0;
    for(char c:sys+"/"+name) hash+= (unsigned char)c;
    Rgb top=hsv(hash%360,.55,.30),
        bot=hsv((hash+40)%360,.65,.10);
    for(int y=0;y<bodyH;y++){
      double t=bodyH>1?(double)y/(bodyH-1):0;
      Rgb c={(uint8_t)(top.r+(bot.r-top.r)*t),
             (uint8_t)(top.g+(bot.g-top.g)*t),
             (uint8_t)(top.b+(bot.b-top.b)*t)};
      for(int x=0;x<W;x++){
        Rgb cc=c;
        if(((x+(bodyH-y)/2)%56+56)%56<10){
          cc={(uint8_t)std::min(255,(int)(c.r*1.25)),
              (uint8_t)std::min(255,(int)(c.g*1.25)),
              (uint8_t)std::min(255,(int)(c.b*1.25))};
        }
        setPx(px,W,x,y+BAND,cc);
      }
    }
    std::string initial=name.empty()?"?":name.substr(0,1);
    int scale=26;
    drawText(px,W,H,initial,(W-textWidth(initial,scale))/2,
             BAND+bodyH/2-7*scale/2-40,scale,{255,255,255});
    // Sem nome no corpo: a dash ja mostra o texto (2026-12-19).
  }
  // Faixa: preto quadriculado; Master System claro (TecToy BR).
  std::string sysLow=sys;
  for(char& c:sysLow) c=(char)std::tolower((unsigned char)c);
  bool claro=sysLow=="sms";
  FaixaInfo info=faixaInfo(sys,disp);
  Rgb fundo=claro?Rgb{245,245,242}:Rgb{8,8,10};
  Rgb grade=claro?Rgb{170,175,180}
                 :Rgb{(uint8_t)(info.cor.r+(255-info.cor.r)*.35),
                      (uint8_t)(info.cor.g+(255-info.cor.g)*.35),
                      (uint8_t)(info.cor.b+(255-info.cor.b)*.35)};
  Rgb linha=claro?grade
                 :Rgb{(uint8_t)(grade.r*.55),(uint8_t)(grade.g*.55),
                      (uint8_t)(grade.b*.55)};
  for(int y=0;y<BAND;y++) for(int x=0;x<W;x++)
    setPx(px,W,x,y,(x%14==0||y%14==0)?linha:fundo);
  for(int y=BAND-3;y<BAND;y++) for(int x=0;x<W;x++)
    setPx(px,W,x,y,claro?info.cor:grade);
  bool logoOk=false;
  if(logo&&logoW>0&&logoH>0){
    // recorta margem transparente (ou branca se opaco)
    int minX=logoW,minY=logoH,maxX=-1,maxY=-1;
    bool anyAlpha=false;
    for(int i=0;i<logoW*logoH;i++)
      if(logo[i*4+3]<250) anyAlpha=true;
    for(int y=0;y<logoH;y++) for(int x=0;x<logoW;x++){
      const uint8_t* p=logo+((size_t)y*logoW+x)*4;
      bool content=anyAlpha?p[3]>8
                           :!(p[0]>235&&p[1]>235&&p[2]>235);
      if(content){
        minX=std::min(minX,x); maxX=std::max(maxX,x);
        minY=std::min(minY,y); maxY=std::max(maxY,y);
      }
    }
    if(maxX>=minX&&maxY>=minY){
      int cw=maxX-minX+1, ch=maxY-minY+1;
      double scale=std::min((double)(W-32)/cw,
                            (double)(BAND-12)/ch);
      int dw=std::max(1,(int)std::round(cw*scale));
      int dh=std::max(1,(int)std::round(ch*scale));
      int ox=(W-dw)/2, oy=(BAND-dh)/2;
      for(int y=4;y<BAND-5;y++)
        for(int x=std::max(0,ox-10);
            x<std::min(W,ox+dw+10);x++) setPx(px,W,x,y,fundo);
      for(int y=0;y<dh;y++) for(int x=0;x<dw;x++){
        int sx=minX+(int)((x+0.5)/scale);
        int sy=minY+(int)((y+0.5)/scale);
        sx=std::min(maxX,sx); sy=std::min(maxY,sy);
        const uint8_t* p=logo+((size_t)sy*logoW+sx)*4;
        int a=p[3];
        if(!anyAlpha&&!claro&&p[0]>235&&p[1]>235&&p[2]>235)
          a=0;  // branco opaco vira transparencia no preto
        if(a<=0) continue;
        uint8_t* o=px+((size_t)(oy+y)*W+ox+x)*4;
        for(int ch2=0;ch2<3;ch2++)
          o[ch2]=(uint8_t)((p[ch2]*a+o[ch2]*(255-a))/255);
        o[3]=255;
      }
      logoOk=true;
    }
  }
  if(!logoOk){
    std::string text=info.nome;
    for(char& c:text) c=(char)std::toupper((unsigned char)c);
    int scale=6;
    while(scale>2&&textWidth(text,scale)>W-48) scale--;
    int tw=textWidth(text,scale);
    for(int y=10;y<BAND-11;y++)
      for(int x=16;x<std::min(W,32+tw);x++) setPx(px,W,x,y,fundo);
    drawText(px,W,H,text,24,(BAND-7*scale)/2,scale,
             claro?Rgb{20,20,24}:Rgb{255,255,255});
  }
  uint8_t* out=(uint8_t*)std::malloc(img.size());
  if(!out) return 0;
  std::memcpy(out,img.data(),img.size());
  *out_rgba=out;
  return 1;
}
int metrone_s3dv_pack(const uint8_t* rgba,int w,int h,
                      uint8_t** out,size_t* out_len){
  if(!rgba||w<=0||h<=0||w%4||h%4) return 0;
  std::vector<uint8_t> buf={'S','3','D','V',
    (uint8_t)(w>>8),(uint8_t)w,(uint8_t)(h>>8),(uint8_t)h};
  auto rgb565=[](int r,int g,int b){
    return (uint16_t)(((r>>3)<<11)|((g>>2)<<5)|(b>>3)); };
  auto expand=[](uint16_t v,int ch){
    int r=((v>>11)&31)*255/31,g=((v>>5)&63)*255/63,
        b=(v&31)*255/31;
    return ch==0?r:ch==1?g:b; };
  for(int by=0;by<h;by+=4) for(int bx=0;bx<w;bx+=4){
    int block[16][3];
    int lo=0,hi=0,loSum=1<<30,hiSum=-1;
    for(int i=0;i<16;i++){
      const uint8_t* p=rgba+((size_t)(by+i/4)*w+bx+i%4)*4;
      block[i][0]=p[0]; block[i][1]=p[1]; block[i][2]=p[2];
      int s=p[0]+p[1]+p[2];
      if(s<loSum){loSum=s;lo=i;}
      if(s>hiSum){hiSum=s;hi=i;}
    }
    uint16_t c0=rgb565(block[hi][0],block[hi][1],block[hi][2]);
    uint16_t c1=rgb565(block[lo][0],block[lo][1],block[lo][2]);
    if(c0<c1) std::swap(c0,c1);
    if(c0==c1) c1=(uint16_t)std::max(0,c1-1);
    int cols[4][3];
    for(int ch=0;ch<3;ch++){
      cols[0][ch]=expand(c0,ch); cols[1][ch]=expand(c1,ch);
      cols[2][ch]=(2*cols[0][ch]+cols[1][ch])/3;
      cols[3][ch]=(cols[0][ch]+2*cols[1][ch])/3;
    }
    uint32_t bits=0;
    for(int i=0;i<16;i++){
      int best=0,bestErr=1<<30;
      for(int k=0;k<4;k++){
        int err=0;
        for(int ch=0;ch<3;ch++){
          int dd=block[i][ch]-cols[k][ch]; err+=dd*dd;
        }
        if(err<bestErr){bestErr=err;best=k;}
      }
      bits|=((uint32_t)best)<<(2*i);  // ordem do s3art.py (BE)
    }
    buf.push_back((uint8_t)(c0>>8)); buf.push_back((uint8_t)c0);
    buf.push_back((uint8_t)(c1>>8)); buf.push_back((uint8_t)c1);
    for(int i=3;i>=0;i--) buf.push_back((uint8_t)(bits>>(8*i)));
  }
  uint8_t* bufOut=(uint8_t*)std::malloc(buf.size());
  if(!bufOut) return 0;
  std::memcpy(bufOut,buf.data(),buf.size());
  *out=bufOut; *out_len=buf.size();
  return 1;
}
} // extern "C"
namespace metrone {
RgbaImage composeRetroCover(const std::string& system,
                            const std::string& display,
                            const std::string& game,
                            const RgbaImage& logo,
                            const RgbaImage& art){
  uint8_t* rgba=nullptr;
  RgbaImage out;
  if(!metrone_cover_compose(
        system.c_str(),display.c_str(),game.c_str(),
        logo.valid()?logo.px.data():nullptr,logo.w,logo.h,
        art.valid()?art.px.data():nullptr,art.w,art.h,&rgba))
    return out;
  out.w=METRONE_COVER_W; out.h=METRONE_COVER_H;
  out.px.assign(rgba,rgba+(size_t)out.w*out.h*4);
  metrone_cover_free(rgba);
  return out;
}
std::string packS3dv(const RgbaImage& img){
  if(!img.valid()) return "";
  uint8_t* buf=nullptr; size_t len=0;
  if(!metrone_s3dv_pack(img.px.data(),img.w,img.h,&buf,&len))
    return "";
  std::string s((const char*)buf,len);
  metrone_cover_free(buf);
  return s;
}
} // namespace metrone
