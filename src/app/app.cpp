#include "app/app.h"
#include <algorithm>
#include <cstdio>
#include "theme/theme.h"
#include "ui/grid.h"
#include "render/text.h"
#include "ui/shelf.h"
#include "ui/cover.h"
#include "system/settings_menu.h"
#include "retro/cover_gen.h"
#include "retro/jpeg_min.h"
#include "update/sha256.h"
#include "update/version.h"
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
  { std::string cache;
    if(files_.readText(store_.paths().join("retro.cache"),cache))
      retroCache_=parseRetroCache(cache); }
  loadRetroLibraryInitial();  // varredura Salvia + indice
  http_=createHttpsClient();
  rebuildLibrary();
  restoreReturnMarker();
  assets_.loadFont(config_);   // fallback embutido se faltar
  const Font& font=assets_.font();
  fontTextureId_=platform_.uploadTexture(font.atlasW,font.atlasH,true,
                                         font.atlas.data());
  std::printf("metrone: fonte %s atlas %dx%d subfontes=%u "
              "icones=%u textura=%d\n",
              assets_.fontFromFile()?"do arquivo":"FALLBACK (sem assets?)",
              font.atlasW,font.atlasH,(unsigned)font.subfonts.size(),
              font.icons()?(unsigned)font.icons()->glyphs.size():0u,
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
const Game* App::focusedGame() const {
  if(nav_.screen==Screen::RetroTab){
    if(nav_.retroRow>=0&&nav_.retroRow<(int)retroTab_.size()){
      const GameList& games=retroTab_[nav_.retroRow].games;
      if(nav_.retroCol>=0&&nav_.retroCol<(int)games.size())
        return &games[nav_.retroCol];
    }
    return nullptr;
  }
  if(nav_.screen==Screen::Library){
    const LibraryItem* it=focusedLibraryItem();
    return it?&it->game:nullptr;
  }
  int visibleRow=0;
  for(const RowConfig& cfg:config_.home.rows){
    if(!cfg.visible) continue;
    if(visibleRow==nav_.row){
      GameList games=selectRow(catalog_,cfg);
      if(nav_.col>=0&&nav_.col<(int)games.size()){
        // selectRow copia: devolve o gemeo no catalogo pelo caminho.
        for(const Game& g:catalog_)
          if(g.path==games[nav_.col].path&&g.name==games[nav_.col].name)
            return &g;
      }
      return nullptr;
    }
    visibleRow++;
  }
  return nullptr;
}
RetroGameOptions App::optionsFor(const Game& g) const {
  auto it=retroCache_.find(g.path);
  RetroGameOptions o=it!=retroCache_.end()?it->second
                                          :defaultRetroOptions(g.systemId);
  if(g.msu1) o.msu1=true;
  return sanitizeRetroOptions(g.systemId,o);
}
void App::saveRetroCache(){
  files_.writeText(store_.paths().join("retro.cache"),
                   serializeRetroCache(retroCache_));
}
bool App::launchRetro(const Game& g){
  ReturnMarker marker;
  marker.systemId=g.systemId; marker.game=g.name;
  if(nav_.screen==Screen::Library){
    marker.screen="biblioteca"; marker.focus=lib_.focus;
    marker.scroll=(int)lib_.scroll;
    marker.category=lib_.category>=0&&
        lib_.category<(int)libCats_.size()
        ?libCats_[lib_.category].id:"retro:"+g.systemId;
  } else if(nav_.screen==Screen::RetroTab){
    marker.screen="retro"; marker.row=nav_.retroRow;
    marker.focus=nav_.retroCol; marker.scroll=(int)nav_.retroScroll;
    marker.category="retro:"+g.systemId;
  } else {
    marker.screen=nav_.screen==Screen::Library?"biblioteca":"home";
    marker.row=nav_.row; marker.focus=nav_.col;
    marker.scroll=(int)nav_.scroll;
  }
  // Runner do cfg do Salvia (executable=) manda: e o core que
  // abre direto la. Tabela so como reserva (bug SNES).
  std::string coreFile;
  for(const RetroTabSystem& sys:retroTab_)
    if(sys.id==g.systemId&&!sys.coreFile.empty()){
      coreFile=sys.coreFile; break; }
  auto existsFn=[this](const std::string& p){
    for(const std::string& c:devicePathCandidates(p))
      if(files_.exists(c)) return true;
    return false; };
  RetroLaunchPlan plan=buildRetroLaunchPlan(config_,g,optionsFor(g),marker,
      existsFn,coreFile);
  bool runnerOk=existsFn(plan.runnerPath);
  bool romOk=existsFn(g.path);
  std::printf("metrone: lancar %s sistema=%s runner=%s (%s) "
              "rom=%s (%s) launchData=%s\n",
              g.name.c_str(),g.systemId.c_str(),
              plan.runnerPath.c_str(),runnerOk?"ok":"NAO EXISTE",
              g.path.c_str(),romOk?"ok":"NAO EXISTE",
              plan.launchData.c_str());
  // FAIL-OPEN (regressao 2026-12-20: nenhuma ROM abria):
  // existencia via ifstream em device path pode falhar p/ .xex
  // mesmo com o arquivo la; gate duro bloqueava tudo. Avisa no
  // log e tenta lancar mesmo assim -- quem decide e o kernel.
  if(!romOk||!runnerOk)
    std::printf("metrone: lancar AVISO existencia rom=%d "
        "runner=%d, tentando mesmo assim\n",romOk,runnerOk);
  retroStatus_="Abrindo "+g.name+" via "+
      plan.runnerPath.substr(
          plan.runnerPath.find_last_of("\\/")+1)+"...";
  // Escrita de autoboot/cfg nunca bloqueia: launch data e o
  // caminho provado (Vectorman abriu por ela).
  if(!writeRetroLaunchPlan(files_,plan,
                           store_.paths().returnMarker()))
    std::printf("metrone: autoboot/cfg nao gravou, lancando "
        "pela launch data mesmo assim\n");
  // Token RA nunca no log: so usuario mascarado.
  std::printf("metrone: retro %s via %s (modo %s, ra %s)\n",
              g.name.c_str(),plan.runnerPath.c_str(),
              plan.useAutoboot?"autoboot":"launchdata",
              maskSecret(config_.raToken).c_str());
  std::printf("metrone: launchData=%s autoboot=%s\n",
              plan.launchData.c_str(),plan.autobootFile.c_str());
  return platform_.launchTitle(plan.runnerPath,plan.launchData);
}
void App::restoreReturnMarker(){
  std::string text; ReturnMarker m;
  if(!files_.readText(store_.paths().returnMarker(),text)||
     !parseReturnMarker(text,m)) return;
  if(m.screen=="retro"||m.screen=="biblioteca"){
    // Retorno cai na Biblioteca, mesma categoria e jogo focado.
    nav_.screen=Screen::Library;
    std::string cat=m.category.empty()&&!m.systemId.empty()
        ?"retro:"+m.systemId:m.category;
    for(int i=0;i<(int)libCats_.size();i++)
      if(libCats_[i].id==cat) lib_.category=i;
    lib_.focus=m.focus; lib_.scroll=(float)m.scroll;
    lib_.zone=LibraryZone::Grid;
    if(!libCats_.empty()){
      std::vector<int> vis=libraryVisible(
          libItems_,libCats_[lib_.category].id,lib_.query,lib_.sort);
      for(int i=0;i<(int)vis.size();i++)
        if(libItems_[vis[i]].game.name==m.game) lib_.focus=i;
    }
    std::printf("metrone: retorno p/ biblioteca (%s)\n",
                m.game.c_str());
  } else {
    nav_.row=m.row; nav_.col=m.focus; nav_.desiredCol=m.focus;
    nav_.scroll=(float)m.scroll;
  }
  // Consome o marcador: proxima abertura comeca na home, salvo
  // novo lancamento gravar outro retorno.
  ReturnMarker home; home.screen="home";
  files_.writeText(store_.paths().returnMarker(),
                   serializeReturnMarker(home));
}

void App::openRetroModal(const Game& g,const char* origem){
  std::printf("metrone: Y (%s) -> modal retro %s\n",origem,
              g.name.c_str());
  retroModalOpen_=true; retroModalField_=0;
  retroModalRom_=g.path; gameModalOpen_=false;
}
void App::netProgress(const std::string& msg){
  netStatus_=msg;
  std::printf("metrone: rede %s\n",msg.c_str());
  if(platform_.beginFrame()){ frame(prevPad_); platform_.endFrame(); }
}
LibretroArtResult App::ensureLibretroArt(const Game& g){
  if(!http_) http_=createHttpsClient();
  LibretroArtResult r=downloadLibretroArt(
      *http_,files_,store_.paths(),g,
      [this](const std::string& m){ netProgress(m); });
  netStatus_.clear();
  if(r.ok){
    // Reflete na aba/biblioteca e invalida a textura antiga
    // (inclusive o -1 cacheado de quando nao havia capa).
    for(RetroTabSystem& sys:retroTab_)
      for(Game& gg:sys.games)
        if(gg.path==g.path){
          Game before=gg;
          gg.coverPath=r.coverPath; gg.hasCover=true;
          if(!r.backgroundPath.empty()){
            gg.backgroundPath=r.backgroundPath;
            gg.hasBackground=true;
          }
          invalidateCoverTextures(before,gg);
        }
    pngTextureIds_.erase(r.coverPath);
    pngTextureIds_.erase(r.backgroundPath);
    // Arte baixada NUNCA entra limpa: compoe faixa+logo ja.
    // So o jogo alvo (biblioteca inteira = minutos no USB).
    for(RetroTabSystem& sys:retroTab_){
      std::vector<RetroTabSystem> one; one.push_back(sys);
      one[0].games.clear();
      for(const Game& gg:sys.games)
        if(gg.path==g.path) one[0].games.push_back(gg);
      if(one[0].games.empty()) continue;
      resolveRetroCoverPaths(files_,config_,store_.paths(),one);
      for(Game& gg:sys.games)
        if(gg.path==g.path){
          gg.coverPath=one[0].games[0].coverPath;
          gg.hasCover=one[0].games[0].hasCover;
        }
    }
    for(RetroTabSystem& sys:retroTab_)
      for(Game& gg:sys.games)
        if(gg.path==g.path) pngTextureIds_.erase(gg.coverPath);
    rebuildLibrary();
  }
  retroStatus_=r.message;
  return r;
}
// Fundo 720p cover-crop (sem deformar) + escurecimento p/
// leitura; crossfade ao trocar o focado, como o Series360.
static UvRect coverCropUv(int w,int h){
  if(w<=0||h<=0) return {0,0,1,1};
  float target=th::kCanvasW/th::kCanvasH;
  float aspect=(float)w/(float)h;
  if(aspect>target){
    float m=(1.0f-target/aspect)*0.5f;
    return {m,0,1.0f-m,1};
  }
  float m=(1.0f-aspect/target)*0.5f;
  return {0,m,1,1.0f-m};
}
void App::drawGameBackground(QuadBatcher& batch,const Game& g,
                             float alpha){
  if(g.backgroundPath!=bgCurrPath_){
    bgPrevPath_=bgCurrPath_;
    bgCurrPath_=g.backgroundPath;
    bgFade_=bgPrevPath_.empty()?1.0f:0.0f;
  }
  auto drawOne=[&](const std::string& path,float a){
    if(path.empty()||a<=0.01f) return;
    int w=0,h=0;
    int tex=pngTexture(path,w,h);
    if(tex>=0)
      batch.image({0,0,th::kCanvasW,th::kCanvasH},tex,
                  coverCropUv(w,h),a);
  };
  drawOne(bgPrevPath_,alpha*(1.0f-bgFade_));
  drawOne(bgCurrPath_,alpha*bgFade_);
  // Escurecimento: gradiente mais forte embaixo (nome/dicas).
  batch.gradient({0,0,th::kCanvasW,th::kCanvasH},
                 0x59000000u,0xA6000000u);
}
void App::maybeDownloadFocusedBackground(){
  if(coverChoiceOpen_||cheatModalOpen_) return;
  const LibraryItem* it=focusedLibraryItem();
  if(!it||it->game.platform!=Platform::Retro||
     !config_.retroDownloadCovers){
    bgFocusKey_.clear(); bgFocusFrames_=0; return;
  }
  const Game& g=it->game;
  // Scraper primeiro: se ja tem fundo dele (ou escolhido), nao
  // baixa nada. So o fallback do sistema nao conta.
  if(g.hasBackground&&!g.backgroundFallback) return;
  if(bgFocusKey_!=g.path){
    bgFocusKey_=g.path; bgFocusFrames_=0; return;
  }
  if(++bgFocusFrames_<45) return;  // foco estavel ~0,75 s
  if(bgTried_[g.path]) return;
  bgTried_[g.path]=true;
  if(!http_) http_=createHttpsClient();
  netDiscreet_=true;
  LibretroArtResult r=downloadLibretroBackground(
      *http_,files_,store_.paths(),g,
      [this](const std::string& m){ netProgress(m); });
  netDiscreet_=false;
  netStatus_.clear();
  if(r.ok&&!r.backgroundPath.empty()){
    for(RetroTabSystem& sys:retroTab_)
      for(Game& gg:sys.games)
        if(gg.path==g.path){
          gg.backgroundPath=r.backgroundPath;
          gg.hasBackground=true;
          gg.backgroundFallback=false;
        }
    pngTextureIds_.erase(r.backgroundPath);
    bgCurrPath_.clear();  // crossfade p/ o fundo novo
    rebuildLibrary();
    retroStatus_="Fundo baixado: "+g.name;
  }
  std::printf("metrone: fundo sob demanda %s: %s\n",
              g.name.c_str(),r.message.c_str());
}
RetroGenerateResult App::generateExecutable(
    const Game& g,const RetroTabSystem& sys){
  // Acao separada (2026-12-19): so stub+rom.txt. Capa e do
  // "Alterar capa" (scraper -> libretro, modal com faixa).
  RetroGenerateResult gen=generateRetroShortcut(
      files_,config_,g,sys,false);
  retroStatus_=gen.message;
  return gen;
}
namespace {
// Adaptadores OTA sobre arquivos/platform da dash.
struct OtaFiles : IFileStore {
  IStateFiles& f; explicit OtaFiles(IStateFiles& ff):f(ff){}
  bool read(const std::string& p,
            std::vector<std::uint8_t>& o) override {
    std::string t; if(!f.readText(p,t)) return false;
    o.assign(t.begin(),t.end()); return true; }
  bool write(const std::string& p,
             const std::vector<std::uint8_t>& d) override {
    return f.writeText(p,std::string(d.begin(),d.end())); }
  bool rename(const std::string& a,const std::string& b) override {
    std::string t; if(!f.readText(a,t)) return false;
    if(!f.writeText(b,t)) return false;
    return remove(a); }
  bool remove(const std::string& p) override {
    return std::remove(p.c_str())==0; }
  bool exists(const std::string& p) override { return f.exists(p); }
};
struct OtaLauncher : ILauncher {
  IPlatform& p; explicit OtaLauncher(IPlatform& pp):p(pp){}
  bool launch(const std::string& path) override {
    return p.launchTitle(path); }
};
} // namespace
void App::otaFrame(bool xEdge,bool aEdge){
  if(!xEdge&&!aEdge) return;
  if(!http_) http_=createHttpsClient();
  if(!ota_){
    static OtaFiles files(files_);
    static OtaLauncher launcher(platform_);
    static Sha256Hasher hasher;
    OtaConfig cfg; cfg.repo=config_.otaRepo;
    cfg.channel=config_.otaChannel==1?OtaChannel::Beta
                                     :OtaChannel::Stable;
    cfg.automatic=config_.otaAutomatic;
    cfg.installDir=store_.paths().root;
    ota_=std::make_unique<OtaUpdater>(*http_,files,launcher,
                                      hasher,cfg);
    if(ota_->bootPending()){
      // Boot anterior nao provou abrir: rollback automatico.
      if(ota_->rollbackIfNeeded()){
        otaStatus_="OTA: versao nova nao abriu, rollback feito";
        return;
      }
      ota_->markBootOk();
    }
  }
  if(xEdge){
    netProgress("OTA: verificando GitHub Releases...");
    bool ok=ota_->check(appVersion());
    netStatus_.clear();
    if(!ok) otaStatus_="OTA: "+ota_->error();
    else if(ota_->available())
      otaStatus_="OTA: "+ota_->available()->tag+
          " disponivel. A baixa e confere o SHA-256.";
    else otaStatus_="OTA: ja esta na versao mais nova ("+
        std::string(appVersion())+").";
    std::printf("metrone: %s\n",otaStatus_.c_str());
    return;
  }
  // A: confirmacao explicita, um passo por aperto.
  if(ota_->state()==OtaState::Available){
    netProgress("OTA: baixando "+ota_->available()->tag+"...");
    bool ok=ota_->download(true);
    netStatus_.clear();
    otaStatus_=ok?"OTA: download conferido (SHA-256 ok). "
                  "A aplica e relanca; B cancela."
                 :"OTA: "+ota_->error();
  } else if(ota_->state()==OtaState::Ready){
    netProgress("OTA: aplicando (backup + rollback prontos)...");
    bool ok=ota_->apply(true,false);
    netStatus_.clear();
    otaStatus_=ok?"OTA: aplicado, relancando..."
                 :"OTA: "+ota_->error();
  } else {
    otaStatus_="OTA: aperte X p/ verificar atualizacao.";
  }
  std::printf("metrone: %s\n",otaStatus_.c_str());
}

int App::run(){
  while(true){
    PadState pad=platform_.readPad();
    bool yEdge=pad.y&&!prevPad_.y, aEdge=pad.a&&!prevPad_.a;
    bool bEdge=pad.b&&!prevPad_.b;
    bool upEdge=pad.up&&!prevPad_.up, downEdge=pad.down&&!prevPad_.down;
    bool leftEdge=pad.left&&!prevPad_.left;
    bool rightEdge=pad.right&&!prevPad_.right;
    bool rbEdge=pad.rb&&!prevPad_.rb;
    bool xEdge=pad.x&&!prevPad_.x;
    prevPad_=pad;
    // Modal Y aberto: ele consome o controle, estante parada.
    if(retroModalOpen_){
      nav_.prevPad=pad;
      const Game* g=focusedGame();
      if(!g||g->platform!=Platform::Retro){ retroModalOpen_=false; }
      else {
        auto fields=retroModalFields(g->systemId,optionsFor(*g),
                                     retroBadges(*g,0,optionsFor(*g)));
        int count=(int)fields.size();
        if(downEdge) retroModalField_=(retroModalField_+1)%count;
        if(upEdge) retroModalField_=(retroModalField_+count-1)%count;
        if(leftEdge||rightEdge){
          RetroGameOptions o=optionsFor(*g);
          retroModalAdjust(g->systemId,o,
                           fields[retroModalField_].id,
                           rightEdge?1:-1);
          retroCache_[g->path]=o; saveRetroCache();
        }
        if(bEdge||yEdge) retroModalOpen_=false;
        else if(aEdge){
          if(fields[retroModalField_].id=="jogar"){
            retroModalOpen_=false; launchRetro(*g);
          }
        }
      }
      if(!platform_.beginFrame()) return 1;
      frame(pad); platform_.endFrame(); continue;
    }
    if(nav_.screen==Screen::Library&&!retroModalOpen_){
      libraryFrame(pad);
      maybeDownloadFocusedBackground();
      if(!platform_.beginFrame()) return 1;
      frame(pad); platform_.endFrame(); continue;
    }
    // Y em jogo retro abre o Modal (nao a biblioteca). Y nunca e
    // mudo: log sempre, aviso na tela quando nao ha jogo retro.
    if(yEdge){
      const Game* g=focusedGame();
      std::printf("metrone: Y apertado tela=%d jogo=%s\n",
                  (int)nav_.screen,g?g->name.c_str():"(nenhum)");
      if(g&&g->platform==Platform::Retro){
        openRetroModal(*g,"home/aba");
        nav_.prevPad=pad;
        if(!platform_.beginFrame()) return 1;
        frame(pad); platform_.endFrame(); continue;
      }
      if(nav_.screen==Screen::RetroTab)
        retroStatus_="Y: nenhum jogo retro focado";
      // Home sem retro: Y abre a Biblioteca (navigate abaixo).
    }
    if(nav_.screen==Screen::Settings){
      if(xEdge||(aEdge&&ota_&&
          (ota_->state()==OtaState::Available||
           ota_->state()==OtaState::Ready))){
        otaFrame(xEdge,aEdge);
        nav_.prevPad=pad;
        if(!platform_.beginFrame()) return 1;
        frame(pad); platform_.endFrame(); continue;
      }
    }
    if(rbEdge&&nav_.screen==Screen::Home){
      // Atalho da home cai na categoria Emuladores da Biblioteca.
      rebuildLibrary();
      for(int i=0;i<(int)libCats_.size();i++)
        if(libCats_[i].id=="emuladores") lib_.category=i;
      lib_.focus=0; lib_.zone=LibraryZone::Grid;
    }
    std::vector<int> rowSizes;
    for(const RowConfig& r:config_.home.rows)
      if(r.visible) rowSizes.push_back((int)selectRow(catalog_,r).size());
    std::vector<int> retroSizes;
    for(const RetroTabSystem& s:retroTab_)
      retroSizes.push_back((int)s.games.size());
    NavResult res=navigate(nav_,pad,rowSizes,(int)catalog_.size(),
                           retroSizes);
    if(res.retroLaunch){
      const Game* g=focusedGame();
      if(g) launchRetro(*g);  // grava retorno aba+foco antes
    }
    if(res.retroGenerate){
      const Game* g=focusedGame();
      if(g&&nav_.retroRow<(int)retroTab_.size()){
        RetroGenerateResult gen=generateExecutable(
            *g,retroTab_[nav_.retroRow]);
        retroStatus_=gen.message;
        std::printf("metrone: %s\n",gen.message.c_str());
      }
    }
    if(res.quit) return 0;
    if(res.settingsActivate>=0){
      SystemUiResult uiResult;
      // Itens "original" chamam o XAM; stub retorna Unsupported e
      // a dash segue viva (M5: avisar na tela). Ver docs/XAM-CONFIG.md
      SettingsAction action=activateSettingsItem(
          res.settingsActivate,systemUi_,uiResult);
      if(action==SettingsAction::RefreshLibrary)
        refreshRetroLibrary(true,true);
    }
    if(res.launch&&res.launchIndex>=0&&
       res.launchIndex<(int)catalog_.size()){
      const Game& g=catalog_[res.launchIndex];
      if(g.titleId){
        state_.recents.push_back({g.titleId,platform_.nowMs()});
        store_.saveRecents(state_);  // recentes.txt nasce no uso
      }
      const Game* focused=focusedGame();
      if(focused&&focused->platform==Platform::Retro)
        launchRetro(*focused);  // autoboot.ini + runner Salvia
      else platform_.launchTitle(g.path);
    }
    if(!platform_.beginFrame()) return 1;
    frame(pad);
    platform_.endFrame();
  }
}
void App::frame(const PadState&){
  wallpaper_.step(config_.animatedBackground);
  if(bgFade_<1.0f){
    bgFade_+=th::kCrossfadeStep;
    if(bgFade_>1.0f) bgFade_=1.0f;
  }
  QuadBatcher batch;
  // Fundo escuro: UM quad com gradiente por vertice (sem banding).
  batch.gradient({0,0,th::kCanvasW,th::kCanvasH},
                 th::kBgTop,th::kBgBottom);
  bool splash=frames_<72&&!config_.debugVisual;
  if(splash) drawSplash(batch);
  else if(config_.debugVisual) drawDebug(batch);
  else if(nav_.screen==Screen::Library) drawLibrary(batch);
  else if(nav_.screen==Screen::Settings||
          nav_.screen==Screen::Network) drawSettings(batch);
  else if(nav_.screen==Screen::RetroTab) drawRetroTab(batch);
  else drawHome(batch);
  if(retroModalOpen_&&!splash) drawRetroModal(batch);
  if(!netStatus_.empty()&&!splash&&netDiscreet_){
    // Progresso discreto (fundo sob demanda): pilula no canto,
    // sem escurecer a tela nem bloquear a leitura.
    float w=measureText(assets_.font(),15,netStatus_)+36;
    batch.solid({th::kCanvasW-th::kMarginX-w,664,w,36},
                0xE6141C26u,18);
    drawTextQuads(batch,assets_.font(),15,netStatus_,
        th::kCanvasW-th::kMarginX-w+18,688,0xFFD7E2EEu,
        fontTextureId_);
  } else if(!netStatus_.empty()&&!splash){
    batch.solid({0,0,th::kCanvasW,th::kCanvasH},0x8C000000u);
    batch.solid({240,300,800,110},0xF2141C26u,10);
    drawTextQuads(batch,assets_.font(),22,"Rede",
                  280,348,0xFFFFFFFFu,fontTextureId_);
    drawTextQuads(batch,assets_.font(),17,
        truncateText(assets_.font(),17,netStatus_,720),
        280,382,0xFFB9C6D4u,fontTextureId_);
  }
  platform_.drawQuads(batch.buildVertices(),batch.quads());
  if(splash&&!assets_.fontFromFile()){
    float a=splashAlpha();
    std::uint32_t argb=((std::uint32_t)(a*255.0f)<<24)|0x00FFFFFFu;
    platform_.drawText(430,320,6,argb,"METRONE");
  }
  if(frames_==72&&ota_) ota_->markBootOk();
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
int App::pngTexture(const std::string& alias,int& w,int& h){
  w=h=0;
  if(alias.empty()) return -1;
  auto it=pngTextureIds_.find(alias);
  if(it!=pngTextureIds_.end()){
    w=it->second.second.first; h=it->second.second.second;
    return it->second.first;
  }
  int id=-1; RgbaImage img; std::string bytes;
  for(const std::string& cand:devicePathCandidates(alias))
    if(files_.readText(cand,bytes)&&decodeImageAuto(bytes,img))
      break;
  if(img.valid()){
    std::vector<std::uint32_t> argb((size_t)img.w*img.h);
    for(size_t i=0;i<argb.size();i++){
      const std::uint8_t* q=&img.px[i*4];
      argb[i]=((std::uint32_t)q[3]<<24)|((std::uint32_t)q[0]<<16)|
              ((std::uint32_t)q[1]<<8)|q[2];
    }
    id=platform_.uploadTexture(img.w,img.h,false,
                               (const std::uint8_t*)argb.data());
    if(id>=0){ w=img.w; h=img.h; }
  }
  pngTextureIds_[alias]={id,{w,h}};
  return id;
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
  if(game.platform==Platform::Retro){
    int cw=0,ch=0;
    int tex=pngTexture(game.coverPath,cw,ch);
    if(tex<0) tex=pngTexture(game.cartPath,cw,ch);
    if(tex>=0){
      batch.image(r,tex,{0,0,1,1},1.0f,th::kCornerRadius);
      batch.solid({r.x,r.bottom()-th::kTileScrimH,r.w,
                   th::kTileScrimH},0xB3000000u,th::kCornerRadius);
      int nominal=focused?17:15;
      std::string name=truncateText(assets_.font(),nominal,
          game.name,r.w-2*th::kTileNamePad);
      drawTextQuads(batch,assets_.font(),nominal,name,
                    r.x+th::kTileNamePad,r.bottom()-9,
                    0xFFFFFFFFu,fontTextureId_);
      return;
    }
  }
  if(config_.showBanner&&game.platform!=Platform::Retro){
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
  drawTextQuads(batch,assets_.font(),17,"Y  Biblioteca",
                th::kCanvasW-220,64,0xFFB9C6D4u,fontTextureId_);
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
void App::drawRetroTab(QuadBatcher& batch){
  drawTextQuads(batch,assets_.font(),44,"Retro",th::kMarginX,84,
                0xFFFFFFFFu,fontTextureId_);
  drawTextQuads(batch,assets_.font(),17,
      "A jogar   Y opcoes   X gerar executavel+capa   B voltar",
      th::kMarginX,116,0xFFB9C6D4u,fontTextureId_);
  if(retroTab_.empty()){
    // Tela vazia honesta, nunca preta: falta a biblioteca.
    drawTextQuads(batch,assets_.font(),22,
        "Sem biblioteca retro ainda.",th::kMarginX,220,
        0xFFFFFFFFu,fontTextureId_);
    drawTextQuads(batch,assets_.font(),17,
        "Copie as ROMs para as pastas do Salvia",
        th::kMarginX,262,0xFFB9C6D4u,fontTextureId_);
    drawTextQuads(batch,assets_.font(),17,
        "(Salvia360\\roms\\<sistema>) e aperte",
        th::kMarginX,290,0xFFB9C6D4u,fontTextureId_);
    drawTextQuads(batch,assets_.font(),17,
        "Configuracoes > Atualizar biblioteca.",
        th::kMarginX,318,0xFFB9C6D4u,fontTextureId_);
    return;
  }
  RowConfig cfg; cfg.title=""; cfg.showTitle=false;
  float baseY=th::kMainRowBaseY-nav_.retroScroll;
  for(int row=0;row<(int)retroTab_.size();row++){
    const RetroTabSystem& sys=retroTab_[row];
    float tileH=rowTileH(cfg,row==0);
    if(rowFullyVisible(baseY,tileH)){
      RowLayout layout=layoutRow(cfg,(int)sys.games.size(),baseY,
          row==nav_.retroRow?nav_.retroCol:-1,
          row==nav_.retroRow?nav_.focusAnims
                            :std::vector<float>(),row==0);
      float titleW=(float)sys.display.size()*11.0f;
      int lw=0,lh=0;
      int logoTex=sys.hasTitle?pngTexture(sys.titlePath,lw,lh):-1;
      if(logoTex>=0&&lw>0&&lh>0){
        float logoH=34.0f, logoW=logoH*lw/lh;
        if(logoW>340){ logoW=340; logoH=logoW*lh/lw; }
        batch.image({th::kMarginX,
                     rowTitleBaseline(baseY,tileH)-logoH+6,
                     logoW,logoH},logoTex,{0,0,1,1});
        titleW=logoW;
      } else {
        drawTextQuads(batch,assets_.font(),22,sys.display,
                      th::kMarginX,rowTitleBaseline(baseY,tileH),
                      0xFFFFFFFFu,fontTextureId_);
      }
      if(!sys.formatLine.empty())
        drawTextQuads(batch,assets_.font(),15,sys.formatLine,
            th::kMarginX+18+titleW,
            rowTitleBaseline(baseY,tileH),0xFF8FA3B8u,
            fontTextureId_);
      for(int pass=0;pass<2;pass++)
        for(const TilePlacement& tp:layout.tiles){
          bool focused=row==nav_.retroRow&&tp.index==nav_.retroCol;
          if(focused!=(pass==1)) continue;
          if(tp.index>=(int)sys.games.size()) continue;
          if(tp.rect.x>=th::kCanvasW) continue;
          drawTile(batch,tp.rect,sys.games[tp.index],focused,
                   tp.focusAnim);
        }
    }
    baseY+=rowStepY(cfg);
  }
  if(!retroStatus_.empty())
    drawTextQuads(batch,assets_.font(),17,
        truncateText(assets_.font(),17,retroStatus_,1100),
        th::kMarginX,700,0xFFFFFF00u,fontTextureId_);
}
void App::drawRetroModal(QuadBatcher& batch){
  const Game* g=focusedGame();
  if(!g) return;
  RetroGameOptions o=optionsFor(*g);
  auto fields=retroModalFields(g->systemId,o,retroBadges(*g,0,o));
  float x=290,y=60,w=700,h=96+38*(float)fields.size();
  batch.solid({0,0,th::kCanvasW,th::kCanvasH},0xA6000000u);
  batch.solid({x,y,w,h},0xF2141C26u,8);
  drawTextQuads(batch,assets_.font(),22,g->name,x+28,y+42,
                0xFFFFFFFFu,fontTextureId_);
  if(const RetroSystem* rs=findRetroSystem(g->systemId)){
    std::string line=rs->name+" - "+retroFormatLine(*rs);
    std::string seals;
    if(g->hasSave) seals+=" [save]";
    if(g->hasState) seals+=" [state - continuar]";
    if(g->hasCheat) seals+=" [cheats]";
    if(g->hasOpt) seals+=" [opcoes do core]";
    if(g->hasCart) seals+=" [cartucho]";
    drawTextQuads(batch,assets_.font(),15,
        truncateText(assets_.font(),15,line+seals,w-56),
        x+28,y+68,0xFF8FA3B8u,fontTextureId_);
  }
  { int cw=0,ch=0;
    int cartTex=pngTexture(g->cartPath,cw,ch);
    if(cartTex>=0&&cw>0&&ch>0){
      float cartW=170.0f, cartH=cartW*ch/cw;
      if(cartH>220){ cartH=220; cartW=cartH*cw/ch; }
      batch.image({x+w-cartW-24,y+76,cartW,cartH},cartTex,
                  {0,0,1,1});
    } }
  for(size_t i=0;i<fields.size();i++){
    float fy=y+110+38*(float)i;
    bool sel=(int)i==retroModalField_;
    if(sel) batch.solid({x+16,fy-27,w-32,38},0xFF1F6F43u,4);
    drawTextQuads(batch,assets_.font(),17,fields[i].label,x+28,fy,
                  0xFFB9C6D4u,fontTextureId_);
    drawTextQuads(batch,assets_.font(),17,fields[i].value,x+360,fy,
                  0xFFFFFFFFu,fontTextureId_);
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
