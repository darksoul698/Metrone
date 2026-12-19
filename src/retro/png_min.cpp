#include "retro/png_min.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>
// Decoder/encoder PNG proprio minimo: inflate proprio (RFC 1951),
// tipos 0/2/3/4/6, 1/2/4/8/16 bits, Adam7; encode stored.
namespace {
// ---------- inflate (RFC 1951) ----------
struct BitReader {
  const uint8_t* d; size_t len; size_t pos=0; uint32_t bitbuf=0;
  int bitcnt=0; bool ok=true;
  int bits(int n){
    while(bitcnt<n){
      if(pos>=len){ ok=false; return 0; }
      bitbuf|=((uint32_t)d[pos++])<<bitcnt; bitcnt+=8;
    }
    int v=(int)(bitbuf&((1u<<n)-1u));
    bitbuf>>=n; bitcnt-=n; return v;
  }
  void align(){ int drop=bitcnt%8; bitbuf>>=drop; bitcnt-=drop; }
};
struct Huffman {
  uint16_t counts[16]={0};
  std::vector<uint16_t> symbols;
  bool build(const uint8_t* lengths,int n){
    for(int i=0;i<n;i++){
      if(lengths[i]>15) return false;
      counts[lengths[i]]++;
    }
    if(counts[0]==n) return false;
    int left=1;
    for(int i=1;i<16;i++){
      left<<=1; left-=counts[i];
      if(left<0) return false;
    }
    uint16_t offs[16]={0};
    for(int i=1;i<15;i++) offs[i+1]=offs[i]+counts[i];
    symbols.assign(n,0);
    for(int i=0;i<n;i++)
      if(lengths[i]) symbols[offs[lengths[i]]++]=(uint16_t)i;
    return true;
  }
  int decode(BitReader& br) const {
    int code=0,first=0,index=0;
    for(int len=1;len<16;len++){
      code|=br.bits(1);
      int count=counts[len];
      if(code-first<count) return symbols[index+(code-first)];
      index+=count; first=(first+count)<<1; code<<=1;
    }
    return -1;
  }
};
const uint16_t kLenBase[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,
  27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
const uint8_t kLenExtra[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,
  3,3,4,4,4,4,5,5,5,5,0};
const uint16_t kDistBase[30]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,
  129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,
  12289,16385,24577};
const uint8_t kDistExtra[30]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,
  7,8,8,9,9,10,10,11,11,12,12,13,13};
bool inflate(const uint8_t* d,size_t len,size_t expected,
             std::vector<uint8_t>& out){
  BitReader br{d,len};
  out.clear(); out.reserve(expected);
  for(;;){
    int finalBlock=br.bits(1), type=br.bits(2);
    if(!br.ok) return false;
    if(type==0){
      br.align();
      if(br.pos+4>len) return false;
      // apos align, bytes pendentes no bitbuf ja sao do fluxo:
      // recompoe posicao real dos bytes.
      size_t bytePos=br.pos-(size_t)(br.bitcnt/8);
      if(bytePos+4>len) return false;
      unsigned n=d[bytePos]|(d[bytePos+1]<<8);
      unsigned nn=d[bytePos+2]|(d[bytePos+3]<<8);
      if(n!=(nn^0xFFFFu)||bytePos+4+n>len) return false;
      out.insert(out.end(),d+bytePos+4,d+bytePos+4+n);
      // reinicia leitor apos o bloco stored
      br.pos=bytePos+4+n; br.bitbuf=0; br.bitcnt=0;
    } else if(type==1||type==2){
      Huffman lit,dist;
      if(type==1){
        uint8_t ll[288],dd[32];
        for(int i=0;i<288;i++)
          ll[i]=(uint8_t)(i<144?8:i<256?9:i<280?7:8);
        for(int i=0;i<32;i++) dd[i]=5;
        if(!lit.build(ll,288)||!dist.build(dd,32)) return false;
      } else {
        int hlit=br.bits(5)+257, hdist=br.bits(5)+1,
            hclen=br.bits(4)+4;
        static const uint8_t order[19]={16,17,18,0,8,7,9,6,10,5,
          11,4,12,3,13,2,14,1,15};
        uint8_t cl[19]={0};
        for(int i=0;i<hclen;i++) cl[order[i]]=(uint8_t)br.bits(3);
        Huffman ch;
        if(!br.ok||!ch.build(cl,19)) return false;
        uint8_t lengths[320]={0};
        int total=hlit+hdist;
        for(int i=0;i<total;){
          int sym=ch.decode(br);
          if(sym<0||!br.ok) return false;
          if(sym<16) lengths[i++]=(uint8_t)sym;
          else if(sym==16){
            if(i==0) return false;
            int rep=3+br.bits(2);
            if(i+rep>total) return false;
            while(rep--){ lengths[i]=lengths[i-1]; i++; }
          } else if(sym==17){
            int rep=3+br.bits(3);
            if(i+rep>total) return false;
            i+=rep;
          } else {
            int rep=11+br.bits(7);
            if(i+rep>total) return false;
            i+=rep;
          }
        }
        if(!lit.build(lengths,hlit)||
           !dist.build(lengths+hlit,hdist)) return false;
      }
      for(;;){
        int sym=lit.decode(br);
        if(sym<0||!br.ok) return false;
        if(sym<256) out.push_back((uint8_t)sym);
        else if(sym==256) break;
        else {
          int li=sym-257;
          if(li>=29) return false;
          int length=kLenBase[li]+br.bits(kLenExtra[li]);
          int dsym=dist.decode(br);
          if(dsym<0||dsym>=30||!br.ok) return false;
          int distance=kDistBase[dsym]+br.bits(kDistExtra[dsym]);
          if(distance>(int)out.size()) return false;
          size_t from=out.size()-(size_t)distance;
          for(int i=0;i<length;i++) out.push_back(out[from+i]);
        }
        if(out.size()>expected+ (1u<<20)) return false;
      }
    } else return false;
    if(finalBlock) break;
  }
  return br.ok;
}
uint32_t crc32png(const uint8_t* d,size_t len){
  uint32_t crc=0xFFFFFFFFu;
  for(size_t i=0;i<len;i++){
    crc^=d[i];
    for(int k=0;k<8;k++)
      crc=(crc>>1)^(0xEDB88320u&(uint32_t)-(int)(crc&1));
  }
  return crc^0xFFFFFFFFu;
}
uint32_t be32(const uint8_t* p){
  return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|
         ((uint32_t)p[2]<<8)|p[3];
}
} // namespace
extern "C" {
void metrone_cover_free(void* p){ std::free(p); }
int metrone_png_decode(const uint8_t* d,size_t len,int* out_w,
                       int* out_h,uint8_t** out_rgba){
  if(!d||len<8||std::memcmp(d,"\x89PNG\r\n\x1a\n",8)) return 0;
  int w=0,h=0,depth=0,color=-1,interlace=0;
  uint8_t palette[256][3]={0}; int palN=0;
  uint8_t trns[256]={0}; int trnsN=0;
  uint16_t trnsGray=0,trnsRgb[3]={0,0,0}; bool hasTrnsVal=false;
  std::vector<uint8_t> idat;
  for(size_t pos=8;pos+12<=len;){
    uint32_t clen=be32(d+pos);
    if(pos+12+clen>len) return 0;
    const uint8_t* type=d+pos+4;
    const uint8_t* body=d+pos+8;
    if(!std::memcmp(type,"IHDR",4)&&clen>=13){
      w=(int)be32(body); h=(int)be32(body+4);
      depth=body[8]; color=body[9]; interlace=body[12];
      if(body[10]||body[11]) return 0;
    } else if(!std::memcmp(type,"PLTE",4)){
      palN=std::min(256,(int)clen/3);
      for(int i=0;i<palN;i++) std::memcpy(palette[i],body+i*3,3);
    } else if(!std::memcmp(type,"tRNS",4)){
      if(color==3){ trnsN=std::min(256,(int)clen);
        std::memcpy(trns,body,trnsN); }
      else if(color==0&&clen>=2){ hasTrnsVal=true;
        trnsGray=(uint16_t)((body[0]<<8)|body[1]); }
      else if(color==2&&clen>=6){ hasTrnsVal=true;
        for(int i=0;i<3;i++)
          trnsRgb[i]=(uint16_t)((body[i*2]<<8)|body[i*2+1]); }
    } else if(!std::memcmp(type,"IDAT",4)){
      idat.insert(idat.end(),body,body+clen);
    } else if(!std::memcmp(type,"IEND",4)) break;
    pos+=12+clen;
  }
  int channels=color==0||color==3?1:color==2?3:color==4?2:
               color==6?4:0;
  if(!channels||w<=0||h<=0||w>4096||h>4096||
     (int64_t)w*h>16*1024*1024) return 0;
  if(depth!=1&&depth!=2&&depth!=4&&depth!=8&&depth!=16) return 0;
  if((color==2||color==4||color==6)&&(depth!=8&&depth!=16))
    return 0;
  if(color==3&&depth==16) return 0;
  if(idat.size()<6) return 0;
  // zlib: 2 bytes de cabecalho, inflate, adler32 (ignorado).
  int bitsPerPixel=channels*depth;
  auto rowBytes=[&](int pw){
    return (size_t)((pw*bitsPerPixel+7)/8); };
  size_t expected=0;
  static const int adam[7][4]={{0,0,8,8},{4,0,8,8},{0,4,4,8},
    {2,0,4,4},{0,2,2,4},{1,0,2,2},{0,1,1,2}};
  if(interlace==1){
    for(auto& p:adam){
      int pw=(w-p[0]+p[2]-1)/p[2], ph=(h-p[1]+p[3]-1)/p[3];
      if(pw>0&&ph>0) expected+=(rowBytes(pw)+1)*(size_t)ph;
    }
  } else if(interlace==0) expected=(rowBytes(w)+1)*(size_t)h;
  else return 0;
  std::vector<uint8_t> raw;
  if(!inflate(idat.data()+2,idat.size()-2,expected,raw)||
     raw.size()<expected) return 0;
  std::vector<uint8_t> rgba((size_t)w*h*4,0);
  int bpp=std::max(1,bitsPerPixel/8);
  size_t cursor=0;
  auto sample=[&](const uint8_t* row,int x,int ch)->int{
    // valor bruto (antes de escalar) do canal ch no pixel x
    if(depth==16){
      size_t o=((size_t)x*channels+ch)*2;
      return (row[o]<<8)|row[o+1];
    }
    if(depth==8) return row[(size_t)x*channels+ch];
    int perByte=8/depth;
    int idx=x*channels+ch;
    int byte=row[idx/perByte];
    int shift=8-depth*(idx%perByte+1);
    return (byte>>shift)&((1<<depth)-1);
  };
  auto to8=[&](int v)->uint8_t{
    if(depth==16) return (uint8_t)(v>>8);
    if(depth==8) return (uint8_t)v;
    return (uint8_t)(v*255/((1<<depth)-1));
  };
  auto putPixel=[&](int x,int y,const uint8_t* row,int px){
    uint8_t* o=&rgba[((size_t)y*w+x)*4];
    o[3]=255;
    if(color==0){
      int v=sample(row,px,0);
      o[0]=o[1]=o[2]=to8(v);
      if(hasTrnsVal&&v==trnsGray) o[3]=0;
    } else if(color==3){
      int idx=sample(row,px,0);
      if(idx<palN){ o[0]=palette[idx][0]; o[1]=palette[idx][1];
                    o[2]=palette[idx][2]; }
      if(idx<trnsN) o[3]=trns[idx];
    } else if(color==2){
      int r=sample(row,px,0),g=sample(row,px,1),
          b=sample(row,px,2);
      o[0]=to8(r); o[1]=to8(g); o[2]=to8(b);
      if(hasTrnsVal&&r==trnsRgb[0]&&g==trnsRgb[1]&&
         b==trnsRgb[2]) o[3]=0;
    } else if(color==4){
      o[0]=o[1]=o[2]=to8(sample(row,px,0));
      o[3]=to8(sample(row,px,1));
    } else {
      o[0]=to8(sample(row,px,0)); o[1]=to8(sample(row,px,1));
      o[2]=to8(sample(row,px,2)); o[3]=to8(sample(row,px,3));
    }
  };
  auto doPass=[&](int x0,int y0,int dx,int dy)->bool{
    int pw=(w-x0+dx-1)/dx, ph=(h-y0+dy-1)/dy;
    if(pw<=0||ph<=0) return true;
    size_t rb=rowBytes(pw);
    std::vector<uint8_t> prev(rb,0), cur(rb,0);
    for(int j=0;j<ph;j++){
      if(cursor+1+rb>raw.size()) return false;
      int filter=raw[cursor++];
      std::memcpy(cur.data(),&raw[cursor],rb); cursor+=rb;
      for(size_t i=0;i<rb;i++){
        int a=i>=(size_t)bpp?cur[i-bpp]:0;
        int b=prev[i];
        int c=i>=(size_t)bpp?prev[i-bpp]:0;
        int v=cur[i];
        switch(filter){
          case 0: break;
          case 1: v+=a; break;
          case 2: v+=b; break;
          case 3: v+=(a+b)/2; break;
          case 4: {
            int p=a+b-c, pa=std::abs(p-a), pb=std::abs(p-b),
                pc=std::abs(p-c);
            v+=(pa<=pb&&pa<=pc)?a:(pb<=pc?b:c);
            break; }
          default: return false;
        }
        cur[i]=(uint8_t)v;
      }
      for(int i=0;i<pw;i++)
        putPixel(x0+i*dx,y0+j*dy,cur.data(),i);
      prev.swap(cur);
    }
    return true;
  };
  if(interlace==1){
    for(auto& p:adam) if(!doPass(p[0],p[1],p[2],p[3])) return 0;
  } else if(!doPass(0,0,1,1)) return 0;
  uint8_t* out=(uint8_t*)std::malloc(rgba.size());
  if(!out) return 0;
  std::memcpy(out,rgba.data(),rgba.size());
  *out_w=w; *out_h=h; *out_rgba=out;
  return 1;
}
int metrone_png_encode(const uint8_t* rgba,int w,int h,
                       uint8_t** out,size_t* out_len){
  if(!rgba||w<=0||h<=0) return 0;
  std::vector<uint8_t> raw;
  raw.reserve((size_t)(w*4+1)*h);
  for(int y=0;y<h;y++){
    raw.push_back(0);
    raw.insert(raw.end(),rgba+(size_t)y*w*4,
               rgba+(size_t)(y+1)*w*4);
  }
  std::vector<uint8_t> z={0x78,0x01};
  for(size_t pos=0;pos<raw.size();){
    size_t n=std::min<size_t>(65535,raw.size()-pos);
    z.push_back(pos+n>=raw.size()?1:0);
    z.push_back((uint8_t)n); z.push_back((uint8_t)(n>>8));
    z.push_back((uint8_t)~n); z.push_back((uint8_t)~(n>>8));
    z.insert(z.end(),raw.begin()+pos,raw.begin()+pos+n);
    pos+=n;
  }
  uint32_t adlerA=1,adlerB=0;
  for(uint8_t byte:raw){
    adlerA=(adlerA+byte)%65521;
    adlerB=(adlerB+adlerA)%65521;
  }
  uint32_t adler=(adlerB<<16)|adlerA;
  for(int i=3;i>=0;i--) z.push_back((uint8_t)(adler>>(8*i)));
  std::vector<uint8_t> png={137,80,78,71,13,10,26,10};
  auto chunk=[&](const char* type,const uint8_t* body,size_t n){
    for(int i=3;i>=0;i--) png.push_back((uint8_t)(n>>(8*i)));
    size_t crcStart=png.size();
    png.insert(png.end(),type,type+4);
    if(n) png.insert(png.end(),body,body+n);
    uint32_t crc=crc32png(&png[crcStart],4+n);
    for(int i=3;i>=0;i--) png.push_back((uint8_t)(crc>>(8*i)));
  };
  uint8_t ihdr[13]={0};
  for(int i=0;i<4;i++){
    ihdr[i]=(uint8_t)(w>>(24-8*i));
    ihdr[4+i]=(uint8_t)(h>>(24-8*i));
  }
  ihdr[8]=8; ihdr[9]=6;
  chunk("IHDR",ihdr,13);
  chunk("IDAT",z.data(),z.size());
  chunk("IEND",nullptr,0);
  uint8_t* buf=(uint8_t*)std::malloc(png.size());
  if(!buf) return 0;
  std::memcpy(buf,png.data(),png.size());
  *out=buf; *out_len=png.size();
  return 1;
}
} // extern "C"

namespace metrone {
bool decodePng(const std::uint8_t* data,size_t len,RgbaImage& out){
  int w=0,h=0; uint8_t* rgba=nullptr;
  if(!metrone_png_decode(data,len,&w,&h,&rgba)) return false;
  out.w=w; out.h=h;
  out.px.assign(rgba,rgba+(size_t)w*h*4);
  metrone_cover_free(rgba);
  return true;
}
bool decodePng(const std::string& bytes,RgbaImage& out){
  return decodePng((const std::uint8_t*)bytes.data(),
                   bytes.size(),out);
}
std::string encodePng(const RgbaImage& img){
  if(!img.valid()) return "";
  uint8_t* buf=nullptr; size_t len=0;
  if(!metrone_png_encode(img.px.data(),img.w,img.h,&buf,&len))
    return "";
  std::string s((const char*)buf,len);
  metrone_cover_free(buf);
  return s;
}
} // namespace metrone
