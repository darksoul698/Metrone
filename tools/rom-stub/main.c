// Stub Metrone .xex-por-ROM: abre solto de qualquer dash (Aurora,
// Series360, XeXMenu, Metrone). Le rom.txt ao lado (melhorias do
// Modal Y pre-gravadas pelo gerador/Metrone), grava o MESMO
// autoboot.ini que a dash grava e lanca o runner do Salvia.
// Contrato unico (docs/RETRO.md):
//  - com patch no core: ele le autoboot.ini, pula o menu, aplica
//    shader/controle e devolve p/ o campo retorno ao sair;
//  - sem patch (hoje): launch data nativa = caminho da ROM abre o
//    jogo direto; shader/controle valem pelo .cfg/.opt ja gravados,
//    e sair cai na dash padrao do DashLaunch.
// Sem GPU, sem asset, sem codigo do Salvia (AGPL): so lanca outro
// executavel. Falha grava stub.log ao lado, nunca tela preta muda.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "xsdk/xam.h"

#define MAXF 24
static char keys[MAXF][32], vals[MAXF][1024];
static int nfields;
static const char* get(const char* k){
  for(int i=0;i<nfields;i++) if(!strcmp(keys[i],k)) return vals[i];
  return "";
}
static void log_line(const char* msg){
  FILE* f=fopen("game:\\stub.log","a");
  if(f){ fprintf(f,"rom-stub: %s\n",msg); fclose(f); }
}
static void trim(char* s){
  size_t n=strlen(s);
  while(n&&(s[n-1]=='\n'||s[n-1]=='\r'||s[n-1]==' '||s[n-1]=='\t'))
    s[--n]=0;
}

// Traducao + fallback de dispositivo. Causa raiz (2026-12-19):
// Hdd1:/Usb0: sao aliases do Aurora/DashLaunch; o xsdk NAO os
// resolve (drives dele: hdd:, usb0:...) e o kernel responde
// 0xC000003A. Entao traduzimos para device path do kernel:
//   Hdd1:\ -> \Device\Harddisk0\Partition1\
//   Usb0:\ -> \Device\Mass0\  Usb1:\ -> Mass1  Usb2:\ -> Mass2
// e ainda tentamos os outros dispositivos com o mesmo resto do
// caminho (Salvia pode estar no externo e o rom.txt dizer Hdd1:).
// fopen/xsdk_launch usam device path; launch data e autoboot.ini
// vao no formato que o Salvia monta (Launcher::initDrives):
// Hdd:\, Usb0:\, Usb1:\, Usb2:\. Hdd1: e alias Aurora e o
// Salvia NAO monta -- era o bug 'nao descompactou a rom'
// (2026-12-19): launch data Hdd1:\ nao abria no core.
struct Dev { const char* alias; const char* root; };
static const struct Dev devs[]={
  {"Hdd","\\Device\\Harddisk0\\Partition1"},
  {"Usb0","\\Device\\Mass0"},
  {"Usb1","\\Device\\Mass1"},
  {"Usb2","\\Device\\Mass2"},
  {0,0}};
static int dev_index(const char* name){
  // aceita alias Aurora, drive xsdk e nome do device
  static const char* names[][4]={
    {"Hdd1","Hdd","hdd","Harddisk0"},{"Usb0","usb","usb0","Mass0"},
    {"Usb1","usb1","Mass1",0},{"Usb2","usb2","Mass2",0}};
  for(int i=0;i<4;i++) for(int j=0;j<4&&names[i][j];j++){
    const char* a=names[i][j]; const char* b=name; int eq=1;
    while(*a&&*b){ if(tolower((unsigned char)*a)!=
                      tolower((unsigned char)*b)){ eq=0; break; }
                   a++; b++; }
    if(eq&&!*a&&!*b) return i;
  }
  return -1;
}
// Resolve in -> out_dev (device path p/ fopen/launch) e out_alias
// (Hdd:\... p/ launch data/autoboot). Loga resolvido ou tentados.
static int resolve_path(const char* what,const char* in,
                        char* out_dev,size_t cap_dev,
                        char* out_alias,size_t cap_alias){
  const char* colon=strchr(in,':');
  char orig[32]=""; int first=-1;
  const char* rest=in;
  if(colon&&(size_t)(colon-in)<sizeof orig){
    memcpy(orig,in,(size_t)(colon-in)); orig[colon-in]=0;
    first=dev_index(orig); rest=colon+1;
    while(*rest=='\\'||*rest=='/') rest++;
  }
  if(first<0&&in[0]=='\\'){
    // ja e device path: acha o dispositivo pelo prefixo
    for(int i=0;devs[i].alias;i++){
      size_t n=strlen(devs[i].root);
      if(!strncasecmp(in,devs[i].root,n)){ first=i;
        rest=in+n; while(*rest=='\\'||*rest=='/') rest++; break; }
    }
  }
  char tried[8][1024]; int ntried=0;
  for(int pass=0;pass<2;pass++)
    for(int i=0;i<4;i++){
      if(pass==0&&i!=first) continue;
      if(pass==1&&i==first) continue;
      if(first<0&&pass==0) continue;
      char cand[1024];
      snprintf(cand,sizeof cand,"%s\\%s",devs[i].root,rest);
      if(ntried<8) snprintf(tried[ntried++],sizeof tried[0],"%s",cand);
      FILE* f=fopen(cand,"rb");
      if(f){ fclose(f);
        snprintf(out_dev,cap_dev,"%s",cand);
        snprintf(out_alias,cap_alias,"%s:\\%s",devs[i].alias,rest);
        char b[1400];
        snprintf(b,sizeof b,"%s resolvido: %s (salvia %s)",
                 what,cand,out_alias);
        log_line(b); return 1; }
    }
  if(first<0){  // sem dispositivo conhecido: tenta como esta
    FILE* f=fopen(in,"rb");
    if(f){ fclose(f); snprintf(out_dev,cap_dev,"%s",in);
           snprintf(out_alias,cap_alias,"%s",in); return 1; }
    if(ntried<8) snprintf(tried[ntried++],sizeof tried[0],"%s",in);
  }
  char b[1200];
  snprintf(b,sizeof b,"%s nao abre em nenhum dispositivo; tentados:",
           what);
  log_line(b);
  for(int i=0;i<ntried;i++){
    snprintf(b,sizeof b,"  tentado: %s",tried[i]); log_line(b); }
  return 0;
}
// autoboot.ini mora ao lado do runner (game:/Cores/ por padrao);
// rom.txt pode apontar outro caminho com autoboot=<caminho>.
static void autoboot_path(char* out,size_t cap,const char* runner){
  const char* custom=get("autoboot");
  if(custom[0]){
    // traduz alias Aurora -> device path (arquivo pode nao existir)
    const char* colon=strchr(custom,':'); char nm[32]="";
    if(colon&&(size_t)(colon-custom)<sizeof nm){
      memcpy(nm,custom,(size_t)(colon-custom)); nm[colon-custom]=0;
      int i=dev_index(nm);
      if(i>=0){ const char* rest=colon+1;
        while(*rest=='\\'||*rest=='/') rest++;
        snprintf(out,cap,"%s\\%s",devs[i].root,rest); return; }
    }
    snprintf(out,cap,"%s",custom); return; }
  snprintf(out,cap,"%s",runner);
  char* slash=strrchr(out,'\\');
  char* fslash=strrchr(out,'/');
  if(fslash&&(!slash||fslash>slash)) slash=fslash;
  if(slash) snprintf(slash+1,cap-(size_t)(slash+1-out),"autoboot.ini");
  else snprintf(out,cap,"game:\\Cores\\autoboot.ini");
}
static const char* runner_alias_g="";
static int write_autoboot(const char* runner,const char* rom){
  char path[1024]; autoboot_path(path,sizeof path,runner);
  FILE* f=fopen(path,"w");
  if(!f&&get("autoboot")[0]){
    // autoboot= customizado em dispositivo que nao existe aqui:
    // grava ao lado do runner encontrado.
    char alt[1024]; snprintf(alt,sizeof alt,"%s",runner);
    char* sl=strrchr(alt,'\\'); char* fs=strrchr(alt,'/');
    if(fs&&(!sl||fs>sl)) sl=fs;
    if(sl){ snprintf(sl+1,sizeof alt-(size_t)(sl+1-alt),
                     "autoboot.ini");
      f=fopen(alt,"w"); if(f) snprintf(path,sizeof path,"%s",alt); }
  }
  if(!f){ char b[1100];
    snprintf(b,sizeof b,"autoboot.ini nao gravou em %s "
             "(segue so launch data)",path);
    log_line(b); return 0; }
  fprintf(f,"# Metrone autoboot: contrato dash/stub -> runner Salvia.\n");
  fprintf(f,"versao=1\nrom=%s\nsistema=%s\nrunner=%s\nretorno=%s\n",
          rom,get("sistema"),runner_alias_g,
          get("retorno")[0]?get("retorno"):"game:\\default.xex");
  fprintf(f,"atalho_opcoes=%s\natalho_sair=%s\n",
          get("atalho_opcoes")[0]?get("atalho_opcoes"):"select+y",
          get("atalho_sair")[0]?get("atalho_sair"):"back+start");
  static const char* opt[]={"shader","proporcao","colunas_wide",
    "overclock","fastboot","patch","patch_crc32","patch_idioma",
    "patch_modo","controle","msu1","ra",0};
  for(int i=0;opt[i];i++)
    if(get(opt[i])[0]) fprintf(f,"%s=%s\n",opt[i],get(opt[i]));
  fclose(f);
  { char b[1200]; snprintf(b,sizeof b,"autoboot.ini gravado: %s",path);
    log_line(b); }
  return 1;
}
int main(void){
  FILE* f=fopen("game:\\rom.txt","r");
  if(!f){ log_line("rom.txt nao encontrado ao lado do default.xex");
          return 1; }
  char line[1200];
  while(fgets(line,sizeof line,f)&&nfields<MAXF){
    trim(line);
    if(!line[0]||line[0]=='#') continue;
    char* eq=strchr(line,'='); if(!eq) continue;
    *eq=0;
    snprintf(keys[nfields],sizeof keys[0],"%s",line);
    snprintf(vals[nfields],sizeof vals[0],"%s",eq+1);
    nfields++;
  }
  fclose(f);
  // runner= e o nome novo; core= continua aceito (rom.txt antigo).
  const char* runner=get("runner")[0]?get("runner"):get("core");
  const char* rom=get("rom");
  if(!runner[0]){ log_line("rom.txt sem runner=/core="); return 1; }
  if(!rom[0]){ log_line("rom.txt sem rom="); return 1; }
  char runner_dev[1024], runner_alias[1024];
  char rom_dev[1024], rom_alias[1024];
  if(!resolve_path("runner",runner,runner_dev,sizeof runner_dev,
                   runner_alias,sizeof runner_alias)) return 1;
  if(!resolve_path("rom",rom,rom_dev,sizeof rom_dev,
                   rom_alias,sizeof rom_alias)) return 1;
  runner=runner_dev; rom=rom_alias;
  runner_alias_g=runner_alias; (void)rom_dev;
  if(strlen(rom)+1>XSDK_LAUNCH_DATA_MAX_BYTES){
    log_line("caminho da ROM maior que launch data (1020)"); return 1; }
  // modo=launchdata pula o autoboot (core sem patch e sem .cfg).
  if(strcmp(get("modo"),"launchdata"))
    write_autoboot(runner_dev,rom);
  { char b[1200];
    snprintf(b,sizeof b,"launch data (formato Salvia): %s",rom);
    log_line(b); }
  int rc=xsdk_launch(runner,rom,strlen(rom)+1);
  char b[1200]; snprintf(b,sizeof b,"xsdk_launch(%s) -> %d",runner,rc);
  log_line(b);
  return 1;
}
