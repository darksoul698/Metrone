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
#include "ui/cover.h"
#include "ui/screens.h"
#include "render/text.h"
#include "render/texture_slots.h"
#include "data/aurora_import.h"
#include <set>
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

  // --- Polimento pos-foto 2026-12-16 ---
  // Nome truncado cabe na largura util do tile, com reticencias.
  {
    Font f=fallbackFont();
    std::string s=truncateText(f,15,"Forza Motorsport 4",80);
    CHECK(measureText(f,15,s)<=80);
    CHECK(s.size()>3&&s.compare(s.size()-3,3,"\xE2\x80\xA6")==0);
    CHECK(truncateText(f,15,"Fez",80)=="Fez");
    CHECK(truncateText(f,15,"Forza",1).empty());
    // Largura util real: tile 126 - faixa ~32 - pads = ~78px.
    float usable=theme::kTileW-178*theme::kBannerRatio-16;
    CHECK(measureText(f,15,truncateText(f,15,
          "Red Dead Redemption",usable))<=usable);
  }
  // Titulo acima da propria fileira; 2a fileira = Favoritos;
  // fileira fora do canvas nao desenha (sem titulo orfao).
  {
    HomeConfig h=presetShelf();
    CHECK(h.rows[0].title=="Continuar jogando");
    CHECK(h.rows[1].title=="Favoritos");
    float base=theme::kMainRowBaseY;
    for(size_t i=0;i<h.rows.size();i++){
      float th=rowTileH(h.rows[i],i==0);
      CHECK(rowTitleBaseline(base,th)<base-th);  // acima dos tiles
      if(i<2) CHECK(rowFullyVisible(base,th));
      if(i==2) CHECK(!rowFullyVisible(base,th)); // 3a fora: nao espia
      base+=rowStepY(h.rows[i]);
    }
  }
  // Foco 1.25 nao estoura margem esquerda/direita.
  {
    RowLayout r=layoutRow(cfg,8,theme::kMainRowBaseY,0,{1,0,0,0,0,0,0,0},true);
    CHECK(r.tiles[0].rect.x>=theme::kMarginX-0.01f);
    RowLayout r7=layoutRow(cfg,8,theme::kMainRowBaseY,7,{0,0,0,0,0,0,0,1},true);
    CHECK(r7.tiles[7].rect.right()<=1280-theme::kMarginX+0.01f);
    CHECK(near(r7.tiles[7].rect.w,theme::kTileW*1.25f));
    RowLayout r2=layoutRow(cfg,8,660,0,{1,0,0,0,0,0,0,0},false);
    CHECK(near(r2.tiles[0].rect.w,theme::kTileW*1.07f,0.1f));
  }
  // Gradiente: um quad, vertices de cima != de baixo (sem banding).
  {
    QuadBatcher gb; gb.gradient({0,0,1280,720},theme::kBgTop,theme::kBgBottom);
    auto v=gb.buildVertices();
    CHECK(v.size()==6);
    CHECK(v[0].r!=v[2].r||v[0].g!=v[2].g||v[0].b!=v[2].b);
    CHECK(near(v[0].b,((theme::kBgTop&0xFF)/255.0f),0.01f));
    CHECK(near(v[2].b,((theme::kBgBottom&0xFF)/255.0f),0.01f));
  }
  // Capa procedural: cor estavel, variada, inicial certa.
  {
    std::set<std::uint32_t> colors;
    for(const Game& g:fakeCatalog()){
      colors.insert(coverColor(g));
      CHECK(coverColor(g)==coverColor(g));
      CHECK(coverColorLight(g)!=coverColor(g));
    }
    CHECK(colors.size()>=6);
    CHECK(coverInitial("Forza Motorsport 4")=="F");
    CHECK(coverInitial("  limbo")=="L");
    CHECK(coverInitial("")=="?");
  }
  // Navegacao vertical: desce p/ Favoritos, sobe, clamp de coluna
  // com memoria, bordas, repeat segurando e rolagem acompanhando.
  {
    NavState n; std::vector<int> rows={8,4,12};
    PadState down; down.down=true; PadState up; up.up=true;
    PadState right; right.right=true; PadState none;
    navigate(n,down,rows,12); CHECK(n.row==1);       // Favoritos
    navigate(n,none,rows,12);
    navigate(n,up,rows,12); CHECK(n.row==0);
    navigate(n,none,rows,12);
    navigate(n,up,rows,12); CHECK(n.row==0);         // borda superior
    for(int i=0;i<7;i++){ navigate(n,right,rows,12);
                          navigate(n,none,rows,12); }
    CHECK(n.col==7);
    navigate(n,down,rows,12);                        // fileira menor
    CHECK(n.row==1&&n.col==3);                       // clamp
    navigate(n,none,rows,12);
    navigate(n,up,rows,12);
    CHECK(n.row==0&&n.col==7);                       // coluna lembrada
    navigate(n,none,rows,12);
    navigate(n,down,rows,12); navigate(n,none,rows,12);
    navigate(n,down,rows,12); CHECK(n.row==2);
    for(int i=0;i<60;i++) navigate(n,none,rows,12);
    CHECK(near(n.scroll,scrollTargetForNavRow(2),0.6f));
    CHECK(n.scroll>200);                             // rolou p/ caber
    navigate(n,none,rows,12);
    navigate(n,down,rows,12); CHECK(n.row==2);       // borda inferior
    // Repeat: segurar direita anda mais de uma casa sem soltar.
    NavState n2;
    for(int i=0;i<40;i++) navigate(n2,right,rows,12);
    CHECK(n2.col>=3);
    // Botao nao repete: segurar A lanca uma vez so.
    NavState n3; PadState a; a.a=true; int launches=0;
    for(int i=0;i<40;i++) if(navigate(n3,a,rows,12).launch) launches++;
    CHECK(launches==1);
  }

  // Ideias Metro720: slots fixos de textura, sem free na navegacao
  TextureSlots slots(2);
  bool up=false;
  int bg=slots.acquire(TextureSlotKind::Background,"jogo1",up);
  CHECK(bg==0&&up);
  int bg2=slots.acquire(TextureSlotKind::Background,"jogo1",up);
  CHECK(bg2==bg&&!up);  // mesmo dono: reusa, sem upload
  int bg3=slots.acquire(TextureSlotKind::Background,"jogo2",up);
  CHECK(bg3==bg&&up);   // troca conteudo no mesmo slot fisico
  int slot1=slots.acquire(TextureSlotKind::Cover,"a",up);
  int slot2=slots.acquire(TextureSlotKind::Cover,"b",up);
  int slot3=slots.acquire(TextureSlotKind::Cover,"c",up);
  CHECK(slot1!=slot2&&(slot3==slot1||slot3==slot2));  // LRU recicla, nunca libera
  CHECK(slots.slot(bg).width==1280&&slots.slot(1).width==448);
  LatestRequest worker;
  worker.request("jogo1"); worker.request("jogo2");
  worker.request("jogo3");
  std::string taken;
  CHECK(worker.take(taken)&&taken=="jogo3");  // so o ultimo vale
  CHECK(worker.dropped()==2&&!worker.pending());
  // Importacao Aurora p/ cache local (nunca ao vivo na rolagem)
  CHECK(auroraGameDataRoots().size()==5);
  CHECK(auroraAssetPath("Hdd1:/Aurora/Data/GameData",0x4D5307E6,0x12,
        false)=="Hdd1:/Aurora/Data/GameData/4D5307E6_00000012/"
                "GC4D5307E6.asset");
  auto cachePaths=auroraCachePaths("capas","fundos",0x4D5307E6);
  CHECK(cachePaths.cover=="capas/4D5307E6.bin");
  CHECK(cachePaths.coverBig=="capas/4D5307E6_big.bin");
  CHECK(cachePaths.background=="fundos/4D5307E6.bin");
  CHECK(isXboxLivePlaceholder(0x80ae)&&!isXboxLivePlaceholder(12345));
  CHECK(isOpenCover(900,600)&&!isOpenCover(424,600));
  CHECK(pickCoverSource(false,true,true,true)==CoverSource::Aurora);
  CHECK(pickCoverSource(true,true,true,true)==CoverSource::Custom);
  auto plan=auroraImportPlan({{1,0,true,true},{2,0,true,true}},
                             {1},{1,2});
  CHECK(plan.size()==1&&plan[0].titleId==2&&plan[0].needCover);
  // Faixa pela categoria real do titulo
  CHECK(platformForContentType(0x584108A7,0)==Platform::Xbla);
  CHECK(platformForContentType(0x4D5307E6,0x000D0000)==Platform::Xbla);
  CHECK(platformForContentType(0x4D5307E6,0x00005000)==
        Platform::XboxOriginal);
  CHECK(platformForContentType(0x4D5307E6,0x00007000)==
        Platform::Xbox360);
  if(failures){ std::printf("%d teste(s) falharam\n",failures); return 1; }
  std::printf("todos os testes passaram\n");
  return 0;
}
