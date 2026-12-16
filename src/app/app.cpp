#include "app/app.h"
#include <cstdio>
#include "theme/theme.h"
#include "ui/grid.h"
#include "render/text.h"
#include "ui/shelf.h"
#include "ui/cover.h"
#include "system/settings_menu.h"
namespace metrone {
namespace th=theme;
bool App::init(){
  catalog_=fakeCatalog();  // M3: varredura real + Aurora
  std::string text;
  if(files_.readText(store_.paths().config(),text))
    config_=parseConfig(text);
  state_=store_.load();  // ausente = vazio; nada e criado no boot
  if(importSeries360(files_,store_.paths(),config_.importSeries360,
                     state_,config_)){
    // So grava categoria que ganhou conteudo (criacao preguicosa).
    if(!state_.collections.empty()) store_.saveCollections(state_);
    if(!state_.recents.empty()) store_.saveRecents(state_);
    if(!state_.playSeconds.empty()) store_.savePlayTime(state_);
    if(!state_.scanFolders.empty()) store_.saveScanFolders(state_);
    if(!state_.names.empty()) store_.saveNames(state_);
    files_.writeText(store_.paths().config(),
                     serializeConfig(config_));
  }
  applyState(catalog_,state_);
  assets_.loadFont(config_);   // fallback embutido se faltar
  const Font& font=assets_.font();
  fontTextureId_=platform_.uploadTexture(font.atlasW,font.atlasH,true,
                                         font.atlas.data());
  std::printf("metrone: fonte %s atlas %dx%d subfontes=%u textura=%d\n",
              assets_.fontFromFile()?"do arquivo":"FALLBACK (sem assets?)",
              font.atlasW,font.atlasH,(unsigned)font.subfonts.size(),
              fontTextureId_);
  return true;
}
static int bannerTexture(IPlatform& platform,Assets& assets,
                         const Config& cfg,Platform p,
                         std::map<std::string,int>& cache){
  std::string path=bannerAssetPath(cfg,p);
  auto it=cache.find(path);
  if(it!=cache.end()) return it->second;
  const Image& img=assets.banner(cfg,p);
  std::vector<std::uint32_t> argb=img.toArgb();
  int id=platform.uploadTexture(img.w,img.h,false,
                                (const std::uint8_t*)argb.data());
  cache[path]=id;
  return id;
}
int App::run(){
  while(true){
    PadState pad=platform_.readPad();
    std::vector<int> rowSizes;
    for(const RowConfig& r:config_.home.rows)
      if(r.visible) rowSizes.push_back((int)selectRow(catalog_,r).size());
    NavResult res=navigate(nav_,pad,rowSizes,(int)catalog_.size());
    if(res.quit) return 0;
    if(res.settingsActivate>=0){
      SystemUiResult uiResult;
      // Itens "original" chamam o XAM; stub retorna Unsupported e
      // a dash segue viva (M5: avisar na tela). Ver docs/XAM-CONFIG.md
      activateSettingsItem(res.settingsActivate,systemUi_,uiResult);
    }
    if(res.launch&&res.launchIndex>=0&&
       res.launchIndex<(int)catalog_.size()){
      const Game& g=catalog_[res.launchIndex];
      if(g.titleId){
        state_.recents.push_back({g.titleId,platform_.nowMs()});
        store_.saveRecents(state_);  // recentes.txt nasce no uso
      }
      platform_.launchTitle(g.path);
    }
    if(!platform_.beginFrame()) return 1;
    frame(pad);
    platform_.endFrame();
  }
}
void App::frame(const PadState&){
  wallpaper_.step(config_.animatedBackground);
  QuadBatcher batch;
  // Fundo escuro: UM quad com gradiente por vertice (sem banding).
  batch.gradient({0,0,th::kCanvasW,th::kCanvasH},
                 th::kBgTop,th::kBgBottom);
  bool splash=frames_<72&&!config_.debugVisual;
  if(splash) drawSplash(batch);
  else if(config_.debugVisual) drawDebug(batch);
  else if(nav_.screen==Screen::Library) drawLibrary(batch);
  else drawHome(batch);
  platform_.drawQuads(batch.buildVertices(),batch.quads());
  if(splash&&!assets_.fontFromFile()){
    float a=splashAlpha();
    std::uint32_t argb=((std::uint32_t)(a*255.0f)<<24)|0x00FFFFFFu;
    platform_.drawText(430,320,6,argb,"METRONE");
  }
  frames_++;
  // Texto reserva do xsdk: se a fonte .bin nao carregou (pasta sem
  // assets), a dash continua legivel em vez de blocos sem nome.
  if(!splash&&(config_.debugVisual||!assets_.fontFromFile())){
    platform_.drawText(16,16,2,0xFFFFFFFFu,"METRONE"); // sobre fundo escuro
    platform_.drawText(16,64,1,0xFFFFFF00u,
        assets_.fontFromFile()?"fonte .bin OK":"FONTE FALLBACK: confira assets/fontes/");
  }
}
float App::splashAlpha() const {
  if(frames_<18) return frames_/18.0f;          // fade-in
  if(frames_>54) return (72-frames_)/18.0f;     // fade-out
  return 1.0f;
}
void App::drawSplash(QuadBatcher& batch){
  float a=splashAlpha();
  std::uint32_t white=((std::uint32_t)(a*255.0f)<<24)|0x00FFFFFFu;
  if(assets_.fontFromFile()){
    float w=measureText(assets_.font(),44,"METRONE",2.0f);
    drawTextQuads(batch,assets_.font(),44,"METRONE",
                  (th::kCanvasW-w)*0.5f,380,white,fontTextureId_,2.0f);
  }
  // Barra de destaque sob o nome, crescendo com o fade.
  float bw=320.0f*a;
  std::uint32_t acc=(th::kAccents[config_.accentIndex].light&0x00FFFFFFu)
                    |((std::uint32_t)(a*255.0f)<<24);
  batch.solid({(th::kCanvasW-bw)*0.5f,404,bw,4},acc,2);
}
// Tile da estante: capa procedural (cor do hash + inicial grande)
// ate o M3, faixa lateral, nome DENTRO com scrim e truncado na
// largura util (nunca vaza p/ o vizinho), foco com borda branca.
void App::drawTile(QuadBatcher& batch,const Rect& r,const Game& game,
                   bool focused,float focusAnim){
  if(focused){  // borda: quad branco maior atras do tile ampliado
    float bw=th::kFocusBorderW;
    std::uint32_t a=(std::uint32_t)((0.45f+0.55f*focusAnim)*255.0f);
    batch.solid({r.x-bw,r.y-bw,r.w+2*bw,r.h+2*bw},
                (a<<24)|0x00FFFFFFu,th::kCornerRadius+bw);
  }
  batch.solid({r.x+th::kShadowDx,r.y+th::kShadowDy,r.w,r.h},
              0x5A000000u,th::kCornerRadius);
  batch.gradient(r,coverColorLight(game),coverColor(game));
  float bannerW=0;
  if(config_.showBanner){
    bannerW=r.h*th::kBannerRatio;
    int tex=bannerTexture(platform_,assets_,config_,game.platform,
                          bannerTextureIds_);
    batch.image({r.x,r.y,bannerW,r.h},tex,{0,0,1,1},1.0f,
                th::kCornerRadius);
  }
  // Inicial grande centrada na area livre (fora da faixa).
  std::string initial=coverInitial(game.name);
  float iw=measureText(assets_.font(),44,initial,1.6f);
  float cx=r.x+bannerW+(r.w-bannerW)*0.5f;
  drawTextQuads(batch,assets_.font(),44,initial,cx-iw*0.5f,
                r.y+r.h*0.58f,0xD9FFFFFFu,fontTextureId_,1.6f);
  // Nome dentro do tile: scrim na base + texto truncado com pad.
  batch.solid({r.x,r.bottom()-th::kTileScrimH,r.w,th::kTileScrimH},
              0xB3000000u,th::kCornerRadius);
  float textX=r.x+bannerW+th::kTileNamePad;
  float maxW=r.right()-th::kTileNamePad-textX;
  int nominal=focused?17:15;
  std::string name=truncateText(assets_.font(),nominal,game.name,maxW);
  drawTextQuads(batch,assets_.font(),nominal,name,textX,
                r.bottom()-9,0xFFFFFFFFu,fontTextureId_);
}
void App::drawHome(QuadBatcher& batch){
  float baseY=th::kMainRowBaseY-nav_.scroll;
  int visibleRow=0;
  for(const RowConfig& cfg:config_.home.rows){
    if(!cfg.visible) continue;
    GameList games=selectRow(catalog_,cfg);
    bool main=(visibleRow==0);
    float tileH=rowTileH(cfg,main);
    // So desenha fileira inteira no canvas: titulo sempre ACIMA dos
    // proprios tiles, nada de titulo orfao espiando embaixo.
    if(rowFullyVisible(baseY,tileH)){
      RowLayout layout=layoutRow(cfg,(int)games.size(),baseY,
          visibleRow==nav_.row?nav_.col:-1,
          visibleRow==nav_.row?nav_.focusAnims:std::vector<float>(),
          main);
      if(cfg.showTitle&&!cfg.title.empty())
        drawTextQuads(batch,assets_.font(),22,cfg.title,th::kMarginX,
                      rowTitleBaseline(baseY,tileH),0xFFFFFFFFu,
                      fontTextureId_);
      // Foco por ultimo: ampliado+borda por cima dos vizinhos.
      for(int pass=0;pass<2;pass++)
        for(const TilePlacement& t:layout.tiles){
          bool focused=visibleRow==nav_.row&&t.index==nav_.col;
          if(focused!=(pass==1)) continue;
          if(t.index>=(int)games.size()) continue;
          if(t.rect.x>=th::kCanvasW) continue;
          drawTile(batch,t.rect,games[t.index],focused,t.focusAnim);
        }
    }
    baseY+=rowStepY(cfg);
    visibleRow++;
  }
}
void App::drawLibrary(QuadBatcher& batch){
  GridLayout g=computeGrid(config_.home.library,th::kCanvasW,th::kCanvasH);
  for(size_t i=0;i<catalog_.size();i++){
    Rect cell=gridCell(g,th::kMarginX,120.0f,(int)i);
    if(cell.bottom()>th::kCanvasH) continue;
    drawTile(batch,cell,catalog_[i],
             (int)i==nav_.libraryIndex,1.0f);
  }
}
void App::drawDebug(QuadBatcher& batch){
  // Geometria conhecida: se isto nao aparecer como retangulos, o
  // problema e geometria/shader; se aparecer sem texto, e fonte/atlas.
  batch.solid({0,0,th::kCanvasW,th::kCanvasH},0xFF202830u);
  batch.solid({69,120,300,180},0xFFE5343Cu,4);
  batch.solid({400,120,300,180},0xFF2F8CF0u,4);
  batch.solid({731,120,300,180},0xFF43943Fu,4);
  batch.solid({69,340,962,60},0xFFFFFFFFu,4);
  drawTextQuads(batch,assets_.font(),44,"Metrone AaBbCc 123",
                69,500,0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),22,"Continuar jogando",
                69,560,0xFFFFFF00u,fontTextureId_);
}
} // namespace metrone
