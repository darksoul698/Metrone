// Salvia Config (Metrone): companheiro de enriquecimento/config.
// Le game:\biblioteca.txt (gerado no PC por enriquecer_salvia.py,
// identificacao pelo conteudo/CRC), lista, aprova por item (Y) e
// GERA EXECUTAVEIS no console (X): para cada aprovado (ou o focado,
// se nenhum aprovado) cria Retro/<Sistema>/<Nome do Jogo>/ com
// default.xex (copia do stub template ao lado, TitleID remendado
// aqui mesmo com digest recalculado) + rom.txt com as melhorias do
// Modal Y. O jogo passa a aparecer solto em qualquer dash
// (Aurora/Series360/XeXMenu/Metrone) e abre pelo contrato
// autoboot.ini (docs/RETRO.md). Idempotente: nao sobrescreve
// rom.txt editado nem default.xex existente.
// Config opcional game:\salvia-config.ini: roms_console=,
// cores_console=, retro_console=, retorno=, stub=, modo=.
// Sem rede nesta fase; sem codigo do Salvia (AGPL).
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/stat.h>
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/present.h"
#include "xsdk/text.h"
#include "xsdk/xam.h"
#include "retro/cover_gen.h"

#define MAX_GAMES 512
struct Game { char sistema[24], display[48], nome[96], rom[160];
              char crc[16]; };
static struct Game games[MAX_GAMES];
static int count, focus, detail;
static char approved[MAX_GAMES];
static char status[200] = "";
static char cfg_roms[256] = "Usb0:\\roms";
static char cfg_cores[256] = "game:\\Cores";
static char cfg_retro[256] = "Usb0:\\Retro";
static char cfg_retorno[256] = "game:\\default.xex";
static char cfg_stub[256] = "game:\\rom-stub.xex";
static char cfg_modo[24] = "autoboot";


// Traducao alias Aurora -> device path: Hdd1:/Usb0: nao resolvem
// no xsdk/kernel (0xC000003A). IO local usa device path; o rom.txt
// gerado mantem alias de entrada (stub traduz p/ Hdd:/UsbN:,
// que e o que o Salvia monta; Hdd1: ele nao monta).
static void to_device(const char* in,char* out,size_t cap){
  static const struct { const char* a; const char* r; } devs[]={
    {"Hdd1","\\Device\\Harddisk0\\Partition1"},
    {"Hdd","\\Device\\Harddisk0\\Partition1"},
    {"Usb0","\\Device\\Mass0"},{"Usb1","\\Device\\Mass1"},
    {"Usb2","\\Device\\Mass2"},{0,0}};
  const char* colon=strchr(in,':');
  if(colon){
    char nm[32]; size_t n=(size_t)(colon-in);
    if(n<sizeof nm){ memcpy(nm,in,n); nm[n]=0;
      for(int i=0;devs[i].a;i++){
        const char* a=devs[i].a; const char* b=nm; int eq=1;
        while(*a&&*b){ char ca=*a,cb=*b;
          if(ca>='A'&&ca<='Z')ca+=32; if(cb>='A'&&cb<='Z')cb+=32;
          if(ca!=cb){eq=0;break;} a++; b++; }
        if(eq&&!*a&&!*b){ const char* rest=colon+1;
          while(*rest=='\\'||*rest=='/') rest++;
          snprintf(out,cap,"%s\\%s",devs[i].r,rest); return; }
      }
    }
  }
  snprintf(out,cap,"%s",in);
}
static FILE* fopen_dev(const char* path,const char* mode){
  char dev[768]; to_device(path,dev,sizeof dev);
  return fopen(dev,mode);
}
static void trim(char* s){
  size_t n=strlen(s);
  while(n&&(s[n-1]=='\n'||s[n-1]=='\r'||s[n-1]==' ')) s[--n]=0;
}
static void load_cfg(void){
  FILE* f=fopen("game:\\salvia-config.ini","r");
  if(!f) return;
  char line[600];
  while(fgets(line,sizeof line,f)){
    trim(line); char* eq=strchr(line,'='); if(!eq) continue;
    *eq=0; const char* v=eq+1;
    if(!strcmp(line,"roms_console")) snprintf(cfg_roms,256,"%s",v);
    else if(!strcmp(line,"cores_console")) snprintf(cfg_cores,256,"%s",v);
    else if(!strcmp(line,"retro_console")) snprintf(cfg_retro,256,"%s",v);
    else if(!strcmp(line,"retorno")) snprintf(cfg_retorno,256,"%s",v);
    else if(!strcmp(line,"stub")) snprintf(cfg_stub,256,"%s",v);
    else if(!strcmp(line,"modo")) snprintf(cfg_modo,24,"%s",v);
  }
  fclose(f);
}
static void load(void){
  FILE* f=fopen("game:\\biblioteca.txt","r");
  if(!f) return;
  char buf[512];
  while(count<MAX_GAMES && fgets(buf,sizeof buf,f)){
    trim(buf); if(!buf[0]) continue;
    // v2: sistema|display|nome|rom|crc|capa|traducoes
    char* tok[7]; int n=0; char* p=buf;
    tok[n++]=p;
    for(;*p&&n<7;p++) if(*p=='|'){ *p=0; tok[n++]=p+1; }
    if(n<4) continue;  // formato velho sem sistema/rom: nao gera
    struct Game* g=&games[count];
    snprintf(g->sistema,24,"%s",tok[0]);
    snprintf(g->display,48,"%s",tok[1]);
    snprintf(g->nome,96,"%s",tok[2]);
    snprintf(g->rom,160,"%s",tok[3]);
    snprintf(g->crc,16,"%s",n>4?tok[4]:"");
    count++;
  }
  fclose(f);
}
static void save_approved(void){
  FILE* f=fopen("game:\\aprovados.txt","w");
  if(!f) return;
  for(int i=0;i<count;i++) if(approved[i])
    fprintf(f,"%s|%s|%s\n",games[i].sistema,games[i].nome,games[i].crc);
  fclose(f);
}
// SHA-1 minimo (implementacao propria) p/ recalcular o header
// digest do XEX2 ao remendar o TitleID, igual ao gerador no PC.
struct Sha1 { uint32_t h[5]; uint64_t len; uint8_t buf[64]; int n; };
static uint32_t rol(uint32_t v,int b){ return (v<<b)|(v>>(32-b)); }
static void sha1_block(struct Sha1* s,const uint8_t* p){
  uint32_t w[80];
  for(int i=0;i<16;i++) w[i]=(p[i*4]<<24)|(p[i*4+1]<<16)|(p[i*4+2]<<8)|p[i*4+3];
  for(int i=16;i<80;i++) w[i]=rol(w[i-3]^w[i-8]^w[i-14]^w[i-16],1);
  uint32_t a=s->h[0],b=s->h[1],c=s->h[2],d=s->h[3],e=s->h[4];
  for(int i=0;i<80;i++){
    uint32_t f,k;
    if(i<20){ f=(b&c)|(~b&d); k=0x5A827999; }
    else if(i<40){ f=b^c^d; k=0x6ED9EBA1; }
    else if(i<60){ f=(b&c)|(b&d)|(c&d); k=0x8F1BBCDC; }
    else { f=b^c^d; k=0xCA62C1D6; }
    uint32_t t=rol(a,5)+f+e+k+w[i];
    e=d; d=c; c=rol(b,30); b=a; a=t;
  }
  s->h[0]+=a; s->h[1]+=b; s->h[2]+=c; s->h[3]+=d; s->h[4]+=e;
}
static void sha1_init(struct Sha1* s){
  s->h[0]=0x67452301; s->h[1]=0xEFCDAB89; s->h[2]=0x98BADCFE;
  s->h[3]=0x10325476; s->h[4]=0xC3D2E1F0; s->len=0; s->n=0;
}
static void sha1_update(struct Sha1* s,const uint8_t* p,size_t len){
  s->len+=len;
  while(len){
    int take=64-s->n; if(take>(int)len) take=(int)len;
    memcpy(s->buf+s->n,p,take); s->n+=take; p+=take; len-=take;
    if(s->n==64){ sha1_block(s,s->buf); s->n=0; }
  }
}
static void sha1_final(struct Sha1* s,uint8_t out[20]){
  uint64_t bits=s->len*8;
  uint8_t pad=0x80; sha1_update(s,&pad,1);
  uint8_t zero=0; while(s->n!=56) sha1_update(s,&zero,1);
  // len ja cresceu com o padding; grava bits originais na mao
  for(int i=0;i<8;i++) s->buf[56+i]=(uint8_t)(bits>>(56-8*i));
  sha1_block(s,s->buf);
  for(int i=0;i<5;i++) for(int j=0;j<4;j++)
    out[i*4+j]=(uint8_t)(s->h[i]>>(24-8*j));
}
static uint32_t be32(const uint8_t* p){
  return (p[0]<<24)|(p[1]<<16)|(p[2]<<8)|p[3];
}
static void put_be32(uint8_t* p,uint32_t v){
  p[0]=v>>24; p[1]=v>>16; p[2]=v>>8; p[3]=v;
}
// Remenda TitleID no execution info e recalcula digest (mesmo
// algoritmo do gerador PC/elf2xex). 0 = ok.
static int patch_title_id(uint8_t* xex,size_t size,uint32_t tid){
  if(size<0x200||memcmp(xex,"XEX2",4)) return -1;
  uint32_t header_size=be32(xex+8), security=be32(xex+16);
  uint32_t count_h=be32(xex+20);
  if(header_size>size||security+0x17C>size) return -1;
  int found=0;
  for(uint32_t i=0;i<count_h;i++){
    uint32_t key=be32(xex+0x18+8*i), value=be32(xex+0x1C+8*i);
    if(key==0x00040006&&value+16<=size){
      put_be32(xex+value+12,tid); found=1;
    }
  }
  if(!found) return -1;
  struct Sha1 s; sha1_init(&s);
  sha1_update(&s,xex+security+0x17C,header_size-(security+0x17C));
  sha1_update(&s,xex,security+8);
  uint8_t digest[20]; sha1_final(&s,digest);
  memcpy(xex+security+0x164,digest,20);
  return 0;
}
static uint32_t fnv1a(const char* s){
  uint32_t h=0x811C9DC5;
  for(;*s;s++){ h^=(uint8_t)*s; h*=0x01000193; }
  return h;
}
// TitleID estavel igual ao PC: 0x4D54xxxx, tabela titleids.txt ao
// lado p/ anti-colisao e nunca mudar depois de gerado.
static uint32_t title_id_for(const struct Game* g){
  char key[160]; snprintf(key,sizeof key,"%s/%s",g->sistema,g->nome);
  for(char* p=key;*p;p++) if(*p>='A'&&*p<='Z') *p+=32;
  uint32_t used[MAX_GAMES]; int nused=0; uint32_t mine=0;
  FILE* f=fopen("game:\\titleids.txt","r");
  if(f){ char line[256];
    while(fgets(line,sizeof line,f)){
      trim(line); char* eq=strrchr(line,'='); if(!eq) continue;
      *eq=0; uint32_t tid=(uint32_t)strtoul(eq+1,0,16);
      if(nused<MAX_GAMES) used[nused++]=tid;
      if(!strcmp(line,key)) mine=tid;
    }
    fclose(f);
  }
  if(mine) return mine;
  uint32_t tid=0x4D540000|(fnv1a(key)&0xFFFF);
  for(;;){ int clash=0;
    for(int i=0;i<nused;i++) if(used[i]==tid) clash=1;
    if(!clash) break;
    tid=0x4D540000|((tid+1)&0xFFFF);
  }
  f=fopen("game:\\titleids.txt","a");
  if(f){ fprintf(f,"%s=%08X\n",key,tid); fclose(f); }
  return tid;
}
static void mkdirs(const char* path){
  char buf[512]; to_device(path,buf,sizeof buf);
  for(char* p=buf+1;*p;p++)
    if(*p=='\\'||*p=='/'){ *p=0; mkdir(buf,0777); *p='\\'; }
  mkdir(buf,0777);
}
static int exists(const char* path){
  FILE* f=fopen_dev(path,"rb"); if(f){ fclose(f); return 1; }
  return 0;
}
// Nomes exatos na pasta Salvia360 do dono (foto 2026-12-19).
static const char* runner_for(const char* sistema){
  if(!strcmp(sistema,"nes")) return "Nestopia.xex";
  if(!strcmp(sistema,"snes")) return "Snes9x.xex";
  if(!strcmp(sistema,"genesis")||!strcmp(sistema,"megadrive")||
     !strcmp(sistema,"sms")) return "Genesis-Plus-GX.xex";
  if(!strcmp(sistema,"gb")) return "Gambatte.xex";
  if(!strcmp(sistema,"gba")) return "mgba.xex";
  if(!strcmp(sistema,"pce")) return "beetle-pce.xex";
  if(!strcmp(sistema,"psx")||!strcmp(sistema,"ps1"))
    return "pcsxr-360.xex";
  if(!strcmp(sistema,"n64")) return "xbox64.xex";
  if(!strcmp(sistema,"arcade")||!strcmp(sistema,"fbneo")||
     !strcmp(sistema,"neogeo")) return "mame-2003-plus.xex";
  return "default.xex";
}
static int shader_for(const char* sistema){
  if(!strcmp(sistema,"gb")||!strcmp(sistema,"gba")) return 8;
  if(!strcmp(sistema,"arcade")||!strcmp(sistema,"fbneo")) return 6;
  if(!strcmp(sistema,"psx")||!strcmp(sistema,"ps1")||
     !strcmp(sistema,"n64")) return 2;
  return 1;
}
static uint8_t* read_file(const char* path,size_t* out_len){
  FILE* f=fopen_dev(path,"rb"); if(!f) return 0;
  fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET);
  if(n<=0){ fclose(f); return 0; }
  uint8_t* buf=malloc((size_t)n);
  if(!buf||fread(buf,1,(size_t)n,f)!=(size_t)n){
    fclose(f); free(buf); return 0; }
  fclose(f); *out_len=(size_t)n; return buf;
}
static int write_file(const char* path,const uint8_t* data,
                      size_t len){
  FILE* f=fopen_dev(path,"wb"); if(!f) return 0;
  int ok=fwrite(data,1,len,f)==len; fclose(f); return ok;
}
// Capa completa no console: logo title.png + arte box2d ->
// cartucho (cart/cartridge/box3d/support/media) -> snap dos
// assets do Salvia dele; sem arte/logo, procedural/texto.
// Grava capa.png 424x600 + <TitleID>.bin S3DV ao lado do stub.
static int generate_cover(const struct Game* g,const char* dir,
                          uint32_t tid){
  char stem[160]; snprintf(stem,sizeof stem,"%s",g->rom);
  char* dot=strrchr(stem,'.'); if(dot) *dot=0;
  char path[768];
  uint8_t *logo=0,*art=0; int lw=0,lh=0,aw=0,ah=0;
  size_t len=0; uint8_t* bytes;
  snprintf(path,sizeof path,"%s\\assets\\%s\\title.png",
           cfg_cores,g->sistema);
  bytes=read_file(path,&len);
  if(bytes){ metrone_png_decode(bytes,len,&lw,&lh,&logo);
             free(bytes); }
  static const char* art_dirs[]={"box2d","cart","cartridge",
    "box3d","support","media","snaptit","snap",0};
  for(int i=0;art_dirs[i]&&!art;i++){
    snprintf(path,sizeof path,"%s\\assets\\%s\\%s\\%s.png",
             cfg_cores,g->sistema,art_dirs[i],stem);
    bytes=read_file(path,&len);
    if(bytes){ metrone_png_decode(bytes,len,&aw,&ah,&art);
               free(bytes); }
  }
  uint8_t* cover=0;
  int ok=metrone_cover_compose(g->sistema,g->display,g->nome,
                               logo,lw,lh,art,aw,ah,&cover);
  metrone_cover_free(logo); metrone_cover_free(art);
  if(!ok) return 0;
  uint8_t* png=0; size_t png_len=0;
  ok=metrone_png_encode(cover,METRONE_COVER_W,METRONE_COVER_H,
                        &png,&png_len);
  if(ok){ snprintf(path,sizeof path,"%s\\capa.png",dir);
          ok=write_file(path,png,png_len); }
  metrone_cover_free(png);
  uint8_t* bin=0; size_t bin_len=0;
  if(ok&&metrone_s3dv_pack(cover,METRONE_COVER_W,
                           METRONE_COVER_H,&bin,&bin_len)){
    snprintf(path,sizeof path,"%s\\%08X.bin",dir,tid);
    ok=write_file(path,bin,bin_len);
  } else ok=0;
  metrone_cover_free(bin); metrone_cover_free(cover);
  return ok;
}
// Pasta de saida: UM componente por nivel, mesma regra do
// Metrone/gerador PC. Sistema = primeiro segmento antes de '/'
// ou '\' com trim ("Megadrive / Genesis" -> "Megadrive"; barra
// crua aninhava Retro\Megadrive \ Genesis\<Jogo>). Jogo
// sanitizado p/ FATX; display/nome completos seguem na tela,
// capa e rom.txt.
static void sanitize_folder(char* out,size_t cap,const char* in,
                            const char* fallback){
  size_t n=0;
  for(const unsigned char* p=(const unsigned char*)in;*p;p++){
    unsigned char c=*p;
    if(c<0x20||c==0x7F) c=' ';
    else if(c=='\\'||c=='/'||c==':'||c=='*'||c=='?'||c=='"'||
            c=='<'||c=='>'||c=='|') c='-';
    if(c==' '&&(n==0||out[n-1]==' ')) continue;
    if(n+1<cap) out[n++]=(char)c;
  }
  out[n]=0;
  while(n&&(out[n-1]==' '||out[n-1]=='.')) out[--n]=0;
  size_t a=0;
  while(out[a]==' '||out[a]=='.') a++;
  if(a) memmove(out,out+a,strlen(out+a)+1);
  if(!out[0]) snprintf(out,cap,"%s",fallback);
}
static void system_folder(char* out,size_t cap,const char* display){
  char seg[96];
  const char* p=display;
  for(;;){
    const char* slash=p;
    while(*slash&&*slash!='/'&&*slash!='\\') slash++;
    size_t len=(size_t)(slash-p);
    if(len>=sizeof seg) len=sizeof seg-1;
    memcpy(seg,p,len); seg[len]=0;
    char* s=seg; while(*s==' ') s++;
    char* e=s+strlen(s);
    while(e>s&&e[-1]==' ') *--e=0;
    if(*s){ sanitize_folder(out,cap,s,"Retro"); return; }
    if(!*slash){ snprintf(out,cap,"Retro"); return; }
    p=slash+1;
  }
}
// Gera um jogo. Retorna 1 gerado, 0 ja existia, -1 erro.
static int generate_one(const struct Game* g,const uint8_t* stub,
                        size_t stub_size){
  char dir[512], xex_path[640], txt_path[640];
  char sys_dir[96], game_dir[160];
  system_folder(sys_dir,sizeof sys_dir,g->display);
  sanitize_folder(game_dir,sizeof game_dir,g->nome,"Jogo");
  snprintf(dir,sizeof dir,"%s\\%s\\%s",cfg_retro,sys_dir,game_dir);
  mkdirs(dir);
  snprintf(xex_path,sizeof xex_path,"%s\\default.xex",dir);
  snprintf(txt_path,sizeof txt_path,"%s\\rom.txt",dir);
  int made=0;
  uint32_t tid=title_id_for(g);
  if(!exists(xex_path)){
    uint8_t* copy=malloc(stub_size);
    if(!copy) return -1;
    memcpy(copy,stub,stub_size);
    if(patch_title_id(copy,stub_size,tid)){ free(copy); return -1; }
    FILE* f=fopen_dev(xex_path,"wb");
    if(!f){ free(copy); return -1; }
    fwrite(copy,1,stub_size,f); fclose(f); free(copy); made=1;
  }
  if(!exists(txt_path)){  // nao sobrescreve edicao do dono
    FILE* f=fopen_dev(txt_path,"w");
    if(!f) return -1;
    fprintf(f,"# Gerado no console pelo Salvia Config (Metrone).\n");
    fprintf(f,"nome=%s\nsistema=%s\n",g->nome,g->sistema);
    fprintf(f,"runner=%s\\%s\n",cfg_cores,runner_for(g->sistema));
    fprintf(f,"rom=%s\\%s\\%s\n",cfg_roms,g->sistema,g->rom);
    fprintf(f,"titleid=%08X\nmodo=%s\nretorno=%s\n",tid,cfg_modo,
            cfg_retorno);
    fprintf(f,"shader=%d\nproporcao=0\ncolunas_wide=0\noverclock=100\n",
            shader_for(g->sistema));
    fprintf(f,"fastboot=0\npatch=\npatch_crc32=\npatch_idioma=pt-BR\n");
    fprintf(f,"patch_modo=0\ncontrole=0\nmsu1=0\nra=1\n");
    fprintf(f,"atalho_opcoes=select+y\natalho_sair=back+start\n");
    fclose(f); made=1;
  }
  if(!generate_cover(g,dir,tid)) return -1;  // capa sempre regerada
  return made;
}
static void generate(void){
  FILE* f=fopen_dev(cfg_stub,"rb");
  if(!f){ snprintf(status,sizeof status,
    "Sem stub template em %s (copie rom-stub.xex ao lado)",cfg_stub);
    return; }
  fseek(f,0,SEEK_END); long size=ftell(f); fseek(f,0,SEEK_SET);
  uint8_t* stub=malloc(size>0?size:1);
  if(!stub||fread(stub,1,size,f)!=(size_t)size){
    fclose(f); free(stub);
    snprintf(status,sizeof status,"Stub template ilegivel"); return; }
  fclose(f);
  int any_approved=0;
  for(int i=0;i<count;i++) if(approved[i]) any_approved=1;
  int made=0, existed=0, errors=0;
  for(int i=0;i<count;i++){
    if(any_approved&&!approved[i]) continue;
    if(!any_approved&&i!=focus) continue;
    int r=generate_one(&games[i],stub,(size_t)size);
    if(r>0) made++; else if(r==0) existed++; else errors++;
  }
  free(stub);
  snprintf(status,sizeof status,
    "Executaveis+capas: %d gerado(s), %d ja existia(m), %d erro(s) em %s",
    made,existed,errors,cfg_retro);
}
int main(void){
  load_cfg(); load();
  if(xsdk_gpu_open()) return 1;
  uint32_t w=0,h=0,addr=0;
  if(xsdk_present_open(XSDK_DISPLAY_720P,2,1,&w,&h)) return 1;
  xsdk_text_open();
  uint16_t prev=0;
  for(;;){
    INPUT_STATE in={0};
    uint16_t b=0;
    if(XamInputGetState(0,0,&in)==0) b=in.gamepad.buttons;
    uint16_t edge=b&~prev; prev=b;
    if(edge&INPUT_GAMEPAD_BACK){ if(detail) detail=0; else break; }
    if(!detail && count){
      if(edge&INPUT_GAMEPAD_DPAD_DOWN) focus=(focus+1)%count;
      if(edge&INPUT_GAMEPAD_DPAD_UP) focus=(focus+count-1)%count;
      if(edge&INPUT_GAMEPAD_A) detail=1;
      if(edge&INPUT_GAMEPAD_Y){ approved[focus]=!approved[focus];
                                 save_approved(); }
      if(edge&INPUT_GAMEPAD_X) generate();
    }
    xsdk_gpu_wait(xsdk_gpu_fence(),1000);
    if(xsdk_present_begin(&addr,5000)) break;
    xsdk_text_draw(69,40,3,0xFFFFFFFFu,"SALVIA CONFIG");
    xsdk_text_draw(69,110,1,0xFF9FB7C9u,
      "A detalhe  Y aprovar  X gerar executaveis+capas  Back sair");
    if(status[0]) xsdk_text_draw(69,660,1,0xFFFFC46Bu,status);
    if(!count)
      xsdk_text_draw(69,200,2,0xFFFFC46Bu,
        "Sem biblioteca.txt: gere no PC com enriquecer_salvia.py");
    if(detail && count){
      char row[300];
      snprintf(row,sizeof row,"%s / %s",games[focus].display,
               games[focus].nome);
      xsdk_text_draw(69,200,2,0xFFFFFFFFu,row);
      snprintf(row,sizeof row,"rom=%s crc=%s",games[focus].rom,
               games[focus].crc);
      xsdk_text_draw(69,260,1,0xFF9FB7C9u,row);
      xsdk_text_draw(69,320,1,0xFF9FB7C9u,
        "X gera default.xex + rom.txt + capa.png (logo/cartucho do Salvia)");
    } else {
      int start=focus>14?focus-14:0;
      for(int i=start;i<count && i<start+15;i++){
        char row[300];
        snprintf(row,sizeof row,"%s %s %s / %s",i==focus?">":" ",
                 approved[i]?"[x]":"[ ]",games[i].display,
                 games[i].nome);
        xsdk_text_draw(69,160+(i-start)*32,1,
                       i==focus?0xFFFFFFFFu:0xFFB8C7D6u,row);
      }
    }
    xsdk_gpu_resolve(addr,w,h,0xFF0B0F14u);
    xsdk_present_end();
  }
  xsdk_text_close(); xsdk_present_close(); xsdk_gpu_close();
  return 0;
}
