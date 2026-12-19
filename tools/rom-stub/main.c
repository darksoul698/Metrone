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
// autoboot.ini mora ao lado do runner (game:/Cores/ por padrao);
// rom.txt pode apontar outro caminho com autoboot=<caminho>.
static void autoboot_path(char* out,size_t cap,const char* runner){
  const char* custom=get("autoboot");
  if(custom[0]){ snprintf(out,cap,"%s",custom); return; }
  snprintf(out,cap,"%s",runner);
  char* slash=strrchr(out,'\\');
  char* fslash=strrchr(out,'/');
  if(fslash&&(!slash||fslash>slash)) slash=fslash;
  if(slash) snprintf(slash+1,cap-(size_t)(slash+1-out),"autoboot.ini");
  else snprintf(out,cap,"game:\\Cores\\autoboot.ini");
}
static int write_autoboot(const char* runner,const char* rom){
  char path[1024]; autoboot_path(path,sizeof path,runner);
  FILE* f=fopen(path,"w");
  if(!f){ char b[1100];
    snprintf(b,sizeof b,"autoboot.ini nao gravou em %s "
             "(segue so launch data)",path);
    log_line(b); return 0; }
  fprintf(f,"# Metrone autoboot: contrato dash/stub -> runner Salvia.\n");
  fprintf(f,"versao=1\nrom=%s\nsistema=%s\nrunner=%s\nretorno=%s\n",
          rom,get("sistema"),runner,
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
  if(strlen(rom)+1>XSDK_LAUNCH_DATA_MAX_BYTES){
    log_line("caminho da ROM maior que launch data (1020)"); return 1; }
  FILE* c=fopen(runner,"rb");
  if(!c){ char b[1100]; snprintf(b,sizeof b,"runner nao abre: %s",runner);
          log_line(b); return 1; }
  fclose(c);
  FILE* r=fopen(rom,"rb");
  if(!r){ char b[1100]; snprintf(b,sizeof b,"rom nao abre: %s",rom);
          log_line(b); return 1; }
  fclose(r);
  // modo=launchdata pula o autoboot (core sem patch e sem .cfg).
  if(strcmp(get("modo"),"launchdata"))
    write_autoboot(runner,rom);
  int rc=xsdk_launch(runner,rom,strlen(rom)+1);
  char b[1200]; snprintf(b,sizeof b,"xsdk_launch(%s) -> %d",runner,rc);
  log_line(b);
  return 1;
}
