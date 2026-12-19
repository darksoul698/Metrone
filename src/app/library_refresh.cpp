#include "app/app.h"
#include <cstdio>
// Biblioteca automatica no App: abertura pelo indice (rapida),
// revarredura automatica logo depois do splash e comando manual
// em Configuracoes > Atualizar biblioteca. biblioteca.txt e so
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
  // Indice abre rapido; a revarredura automatica roda logo apos
  // a abertura e pega ROM/capa nova sem o dono fazer nada.
  pendingLibraryRescan_=r.fromCache?150:-1;
  for(RetroTabSystem& s:retroTab_){
    applyState(s.games,state_);
    if(!s.coreFile.empty()&&!config_.retroRunners.count(s.id))
      config_.retroRunners[s.id]=s.coreFile;
  }
  std::printf("metrone: biblioteca inicial %d jogo(s) em %d "
              "sistema(s)%s\n",r.gameCount,r.systemCount,
              r.fromCache?" (indice)":" (varredura)");
}
void App::refreshRetroLibrary(bool forceScan,bool announce){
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
  if(announce||r.added>0||r.removed>0) retroStatus_=r.message;
  rebuildLibrary();
  std::printf("metrone: %s\n",r.message.c_str());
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
