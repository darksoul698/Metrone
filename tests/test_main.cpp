// Testes da logica portavel (g++ no Linux, sem xsdk).
#include <cmath>
#include <cstdio>
#include <cstring>
#include "config/config.h"
#include "data/aurora_rxea.h"
#include "data/catalog.h"
#include "net/network.h"
#include "render/quad_batcher.h"
#include "theme/theme.h"
#include "ui/grid.h"
#include "ui/shelf.h"
#include "ui/wallpaper.h"
using namespace metrone;
static int failures=0;
#define CHECK(cond) do{ if(!(cond)){ std::printf("FALHOU %s:%d %s\n",__FILE__,__LINE__,#cond); failures++; } }while(0)
static bool near(float a,float b,float e=0.01f){return std::fabs(a-b)<e;}
int main(){
  // Tema/estante: grade de 8 blocos fecha nas margens
  float right=theme::kMarginX+7*theme::kTileStepX+theme::kTileW;
  CHECK(near(right,1280-theme::kMarginX,1.0f));
  RowConfig cfg; cfg.source=RowSource::Recent;
  RowLayout row=layoutRow(cfg,8,theme::kMainRowBaseY,0,{1,0,0,0,0,0,0,0},true);
  CHECK(row.tiles.size()==8);
  CHECK(near(row.tiles[0].rect.w,theme::kTileW*1.25f));
  CHECK(near(row.tiles[0].rect.bottom(),theme::kMainRowBaseY));
  CHECK(near(row.tiles[1].rect.w,theme::kTileW));
  // Duas fileiras inteiras cabem no canvas 720 (foto 2026-12-16:
  // a 2a nascia cortada embaixo com base 530 + passo 233).
  float row2Base=theme::kMainRowBaseY+rowStepY(cfg);
  RowLayout row2=layoutRow(cfg,8,row2Base,-1,{},false);
  CHECK(row2.tiles[0].rect.bottom()<=theme::kCanvasH-40);
  CHECK(row.tiles[0].rect.y>120);  // titulo acima sem sair da tela
  // Raio SDF com clamp duro: nunca vira pilula.
  QuadBatcher qb; qb.solid({0,0,126,178},0xFF154628u,999.0f);
  CHECK(qb.buildVertices()[0].radius<=theme::kCornerRadiusMax);
  QuadBatcher qb2; qb2.image({0,0,20,20},-1,{0,0,1,1},1.0f,999.0f);
  CHECK(qb2.buildVertices()[0].radius<=6.0f);
  // Fundo padrao e escuro (nunca branco estourado).
  CHECK(((theme::kBgTop>>16)&0xFF)<0x40);
  CHECK(((theme::kBgBottom>>16)&0xFF)<0x40);
  // Blocos com span: atalho 2 + 6 jogos = 8 colunas; o 9o nao entra
  auto blocks=layoutBlocks({2,1,1,1,1,1,1,1},8,theme::kBlocksRowY,0,{0,0,0,0,0,0,0});
  CHECK(blocks.size()==7);
  CHECK(near(blocks[0].rect.w,2*theme::kTileW+theme::kTileGap,1.0f));
  // Grade configuravel
  GridConfig gc; gc.columns=8;
  GridLayout g=computeGrid(gc,1280,720);
  CHECK(g.tileW>120&&g.tileW<135);
  CHECK(near(gridCell(g,69,120,8).y,120+g.stepY));
  CHECK(gridMove(0,-1,0,8,20)==0);
  CHECK(gridMove(7,1,0,8,20)==7);
  CHECK(gridMove(0,0,1,8,20)==8);
  gc.columns=4; GridLayout g4=computeGrid(gc,1280,720);
  CHECK(g4.tileW>g.tileW*1.8f);
  // Wallpaper: crossfade em 14 frames e zoom na faixa medida
  Wallpaper w; w.setTarget(1);
  for(int i=0;i<14;i++) w.step(true);
  CHECK(near(w.fade(),1.0f,0.001f));
  for(int i=0;i<2400;i++){ w.step(true);
    CHECK(w.zoomScale()>=1.03f-0.001f&&w.zoomScale()<=1.17f+0.001f);
    UvRect uv=w.uv(); CHECK(uv.u0>=0&&uv.u1<=1&&uv.v0>=0&&uv.v1<=1); }
  // Config: ida e volta, tolerancia a lixo
  Config c=parseConfig("cor=99\nfundo=3\nlixo=1\ngrade_colunas=6\n");
  CHECK(c.accentIndex==3); CHECK(c.home.library.columns==6);
  Config c2=parseConfig(serializeConfig(c));
  CHECK(c2.accentIndex==c.accentIndex);
  CHECK(c2.home.rows.size()==c.home.rows.size());
  std::vector<RowConfig> rows;
  CHECK(parseRows("recent|Continuar|8|100;collection:retro|Retro|0|85|oculta",rows));
  CHECK(rows.size()==2&&rows[1].key=="retro"&&!rows[1].visible);
  CHECK(!parseRows("fonte_que_nao_existe|X|0|100",rows));
  // Catalogo falso + selecao de fileira
  GameList all=fakeCatalog();
  RowConfig fav; fav.source=RowSource::Favorites;
  CHECK(selectRow(all,fav).size()==4);
  RowConfig rec; rec.source=RowSource::Recent; rec.limit=8;
  GameList r=selectRow(all,rec);
  CHECK(r.size()==8&&r[0].lastPlayedRank==1);
  // RXEA: header sintetico
  std::vector<std::uint8_t> buf(0x800+16,0);
  std::memcpy(buf.data(),"RXEA",4);
  buf[0x10+8+3]=16;                       // payloadSize BE = 16
  std::uint32_t packed=(631)|(447<<13);   // 632x448
  buf[0x10+0x34]=(packed>>24)&0xFF; buf[0x10+0x35]=(packed>>16)&0xFF;
  buf[0x10+0x36]=(packed>>8)&0xFF;  buf[0x10+0x37]=packed&0xFF;
  std::vector<RxeaEntry> entries;
  CHECK(parseRxeaHeader(buf.data(),buf.size(),entries));
  CHECK(entries.size()==1&&entries[0].width==632&&entries[0].height==448);
  CHECK(!parseRxeaHeader(buf.data(),100,entries));
  // Rede: validacao
  CHECK(parseIpv4("192.168.0.10").valid);
  CHECK(!parseIpv4("999.1.1.1").valid);
  CHECK(!parseIpv4("192.168.0").valid);
  NetworkConfig nc; nc.automatic=false;
  std::string err; CHECK(!nc.validate(err));
  nc.address=parseIpv4("192.168.0.10"); nc.mask=parseIpv4("255.255.255.0");
  nc.gateway=parseIpv4("192.168.0.1"); nc.dns1=parseIpv4("8.8.8.8");
  CHECK(nc.validate(err));
  // Batcher: 1 quad = 6 vertices
  QuadBatcher batch; batch.solid({0,0,100,50},0xFFFFFFFFu,4);
  CHECK(batch.buildVertices().size()==6);
  if(failures){ std::printf("%d teste(s) falharam\n",failures); return 1; }
  std::printf("todos os testes passaram\n");
  return 0;
}
