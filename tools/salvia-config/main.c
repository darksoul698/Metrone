// Salvia Config (Metrone): companheiro de enriquecimento/config.
// Esqueleto v0.1: le game:\biblioteca.txt (gerado no PC por
// tools/enriquecer_salvia.py), lista a biblioteca, detalhe por jogo
// e marca aprovacao em game:\aprovados.txt. Sem rede nesta fase
// (BearSSL e a fase 2, mesma base do OTA) e sem codigo do Salvia:
// so le/escreve arquivos dele (.opt/salvia.cfg nas fases seguintes).
#include <stdio.h>
#include <string.h>
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/present.h"
#include "xsdk/text.h"
#include "xsdk/xam.h"

#define MAX_GAMES 512
static char lines[MAX_GAMES][256];
static int count, focus, detail;
static char approved[MAX_GAMES];

static void load(void){
  FILE* f=fopen("game:\\biblioteca.txt","r");
  if(!f) return;
  char buf[256];
  while(count<MAX_GAMES && fgets(buf,sizeof buf,f)){
    buf[strcspn(buf,"\r\n")]=0;
    if(buf[0]) snprintf(lines[count++],256,"%s",buf);
  }
  fclose(f);
}
static void save_approved(void){
  FILE* f=fopen("game:\\aprovados.txt","w");
  if(!f) return;
  for(int i=0;i<count;i++) if(approved[i]) fprintf(f,"%s\n",lines[i]);
  fclose(f);
}
int main(void){
  load();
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
    }
    xsdk_gpu_wait(xsdk_gpu_fence(),1000);
    if(xsdk_present_begin(&addr,5000)) break;
    xsdk_text_draw(69,40,3,0xFFFFFFFFu,"SALVIA CONFIG");
    xsdk_text_draw(69,110,1,0xFF9FB7C9u,
      "Biblioteca enriquecida (offline)  A detalhe  Y aprovar  Back sair");
    if(!count)
      xsdk_text_draw(69,200,2,0xFFFFC46Bu,
        "Sem biblioteca.txt: gere no PC com enriquecer_salvia.py");
    if(detail && count){
      xsdk_text_draw(69,200,2,0xFFFFFFFFu,lines[focus]);
      xsdk_text_draw(69,280,1,0xFF9FB7C9u,
        "Fase 2: capa, descricao, traducao por CRC e opcoes .opt aqui.");
    } else {
      int start=focus>14?focus-14:0;
      for(int i=start;i<count && i<start+15;i++){
        char row[300];
        snprintf(row,sizeof row,"%s %s %s",i==focus?">":" ",
                 approved[i]?"[x]":"[ ]",lines[i]);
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
