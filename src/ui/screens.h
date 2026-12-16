#pragma once
// Estado de navegacao das telas (portavel). Desenho fica em app/render.
#include <vector>
#include "platform/platform.h"
namespace metrone {
enum class Screen { Home, Library, Settings, Network, GamePage };
struct NavState {
  Screen screen=Screen::Home;
  int row=0, col=0;              // foco na estante
  int libraryIndex=0;
  int settingsIndex=0;
  std::vector<float> focusAnims; // por item da fileira atual
  float scroll=0;
};
struct NavResult { bool quit=false; bool launch=false; int launchIndex=-1;
  int settingsActivate=-1; }; // item de Configuracoes p/ o app executar
// Aplica um frame de controle. rowSizes = itens por fileira visivel.
NavResult navigate(NavState& nav,const PadState& pad,
                   const std::vector<int>& rowSizes,int libraryCount);
} // namespace metrone
