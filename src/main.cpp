// Metrone (novo) - dashboard Xbox 360, somente xsdk.
// main enxuto de proposito: inicializa modulos e roda o loop.
// Nenhuma logica de tela/layout aqui (ver src/app, src/ui).
#include <cstdio>
#include <memory>
#include "app/app.h"
#include "platform/platform.h"
int main(int argc,char** argv){
  (void)argc; (void)argv;
  std::unique_ptr<metrone::IPlatform> platform(
      metrone::createPlatform());
  if(!platform||!platform->init()){
    std::fprintf(stderr,"metrone: falha ao iniciar plataforma xsdk\n");
    return 1;
  }
  metrone::App app(*platform);
  if(!app.init()){
    std::fprintf(stderr,"metrone: falha ao iniciar app\n");
    platform->shutdown();
    return 1;
  }
  int status=app.run();
  platform->shutdown();
  return status;
}
