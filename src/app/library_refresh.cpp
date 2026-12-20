#include "app/app.h"
#include <cstdio>
#include "theme/theme.h"
#include "render/text.h"
// Biblioteca no App: abertura SOMENTE pelo indice/cache, sem
// varrer pastas (a varredura na abertura travava a interface,
// pedido do dono 2026-12-19). Varredura so no comando manual
// Configuracoes > Atualizar biblioteca. biblioteca.txt e so
// complemento; quem manda sao as pastas de ROM do Salvia.
namespace metrone {
static std::vector<RetroTabSystem> complementLibrary(
    IStateFiles& files,const Config& cfg){
  std::string lib;
  if(files.readText(cfg.retroLibrary,lib))
    return parseRetroLibrary(lib,cfg);
  return {};
}
void App::loadRetroLibraryInitial(){
  RetroLibraryLoadResult r=loadRetroLibrary(
      files_,config_,store_.paths(),
      complementLibrary(files_,config_),{},false);
  retroTab_=r.systems;
  libraryStatus_=r.message;
  libraryDiag_=r.diagnostic;
  if(r.needsManualUpdate) retroStatus_=r.message;
  for(RetroTabSystem& s:retroTab_){
    applyState(s.games,state_);
    if(!s.coreFile.empty()&&!config_.retroRunners.count(s.id))
      config_.retroRunners[s.id]=s.coreFile;
  }
  std::printf("metrone: biblioteca inicial %d jogo(s) em %d "
              "sistema(s)%s\n",r.gameCount,r.systemCount,
              r.fromCache?" (indice)":
              r.needsManualUpdate?" (sem indice, manual)":"");
}
void App::refreshRetroLibrary(bool forceScan,bool announce){
  // Unico caminho de varredura: comando manual. Overlay antes
  // p/ a tela nao parecer travada durante a varredura.
  if(forceScan)
    netProgress("Atualizando biblioteca: varrendo as pastas "
                "de ROM do Salvia...");
  RetroLibraryLoadResult r=loadRetroLibrary(
      files_,config_,store_.paths(),
      complementLibrary(files_,config_),retroTab_,forceScan);
  // Capa que mudou de caminho: textura velha nao pode ficar.
  for(const RetroTabSystem& s:r.systems)
    for(const Game& g:s.games)
      for(const RetroTabSystem& os:retroTab_)
        for(const Game& og:os.games)
          if(og.path==g.path&&og.coverPath!=g.coverPath)
            invalidateCoverTextures(og,g);
  retroTab_=r.systems;
  for(RetroTabSystem& s:retroTab_){
    applyState(s.games,state_);
    if(!s.coreFile.empty()&&!config_.retroRunners.count(s.id))
      config_.retroRunners[s.id]=s.coreFile;
  }
  libraryStatus_=r.message;
  libraryDiag_=r.diagnostic;
  netStatus_.clear();
  if(announce||r.added>0||r.removed>0||r.scanEmptyKept)
    retroStatus_=r.message;
  rebuildLibrary();
  std::printf("metrone: %s\n",r.message.c_str());
}
// Diagnostico da biblioteca no rodape de Configuracoes: foto
// da TV substitui o metrone.log (2026-12-19). 1a linha e o
// aviso; depois total/build e sistemas que falharam.
void App::drawLibraryDiag(QuadBatcher& batch){
  namespace th=theme;
  float y=532;
  size_t pos=0;
  bool first=true;
  while(pos<=libraryDiag_.size()&&y<688){
    size_t nl=libraryDiag_.find('\n',pos);
    std::string line=libraryDiag_.substr(
        pos,nl==std::string::npos?std::string::npos:nl-pos);
    if(!line.empty())
      drawTextQuads(batch,assets_.font(),first?17:15,
          truncateText(assets_.font(),first?17:15,line,1180),
          th::kMarginX,y,first?0xFFFFFF00u:0xFFD7E2EEu,
          fontTextureId_);
    y+=first?24:21;
    first=false;
    if(nl==std::string::npos) break;
    pos=nl+1;
  }
  if(!otaStatus_.empty()&&y<688)
    drawTextQuads(batch,assets_.font(),15,
        truncateText(assets_.font(),15,otaStatus_,1180),
        th::kMarginX,y,0xFFFFFF00u,fontTextureId_);
}
void App::invalidateCoverTextures(const Game& before,
                                  const Game& after){
  pngTextureIds_.erase(before.coverPath);
  pngTextureIds_.erase(after.coverPath);
  pngTextureIds_.erase(before.cartPath);
  pngTextureIds_.erase(after.cartPath);
  pngTextureIds_.erase(before.backgroundPath);
  pngTextureIds_.erase(after.backgroundPath);
}
} // namespace metrone
