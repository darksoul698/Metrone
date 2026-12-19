// Stub Metrone .xex-por-ROM: le rom.txt ao lado, lanca o core do
// Salvia com launch data = caminho da ROM e some. Sem GPU, sem asset,
// sem codigo do Salvia (AGPL) -- so lanca outro executavel.
// Falha grava stub.log ao lado (game:\stub.log), nunca tela preta muda.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "xsdk/xam.h"

static char core_path[512], rom_path[1024];
static void log_fail(const char* msg){
  FILE* f=fopen("game:\\stub.log","a");
  if(f){ fprintf(f,"rom-stub: %s\n",msg); fclose(f); }
}
static void trim(char* s){
  size_t n=strlen(s);
  while(n&&(s[n-1]=='\n'||s[n-1]=='\r'||s[n-1]==' '||s[n-1]=='\t')) s[--n]=0;
}
int main(void){
  FILE* f=fopen("game:\\rom.txt","r");
  if(!f){ log_fail("rom.txt nao encontrado ao lado do default.xex"); return 1; }
  char line[1200];
  while(fgets(line,sizeof line,f)){
    trim(line);
    if(!line[0]||line[0]=='#') continue;
    char* eq=strchr(line,'='); if(!eq) continue;
    *eq=0; const char* v=eq+1;
    if(!strcmp(line,"core")) snprintf(core_path,sizeof core_path,"%s",v);
    else if(!strcmp(line,"rom")) snprintf(rom_path,sizeof rom_path,"%s",v);
    // nome/sistema/titleid/ips/som/filtro/opcoes: metadados p/ Metrone
    // e gerador; o stub nao interpreta (Salvia le .opt/.cht dele).
  }
  fclose(f);
  if(!core_path[0]){ log_fail("rom.txt sem core="); return 1; }
  if(!rom_path[0]){ log_fail("rom.txt sem rom="); return 1; }
  if(strlen(rom_path)+1>XSDK_LAUNCH_DATA_MAX_BYTES){
    log_fail("caminho da ROM maior que launch data (1020)"); return 1; }
  FILE* c=fopen(core_path,"rb");
  if(!c){ char b[600]; snprintf(b,sizeof b,"core nao abre: %s",core_path);
          log_fail(b); return 1; }
  fclose(c);
  FILE* r=fopen(rom_path,"rb");
  if(!r){ char b[1100]; snprintf(b,sizeof b,"rom nao abre: %s",rom_path);
          log_fail(b); return 1; }
  fclose(r);
  int rc=xsdk_launch(core_path,rom_path,strlen(rom_path)+1);
  char b[700]; snprintf(b,sizeof b,"xsdk_launch(%s) -> %d",core_path,rc);
  log_fail(b);
  return 1;
}
