#pragma once
// Estado de navegacao das telas (portavel). Desenho fica em app/render.
#include <vector>
#include "platform/platform.h"
namespace metrone {
enum class Screen { Home, Library, Settings, Network, GamePage,
                    RetroTab };
struct NavState {
  Screen screen=Screen::Home;
  int row=0, col=0;              // foco na estante
  int desiredCol=0;              // coluna lembrada ao trocar de fileira
  int libraryIndex=0;
  int settingsIndex=0;
  int retroRow=0, retroCol=0;    // foco na aba Retro (sistema/jogo)
  int retroDesiredCol=0;
  float retroScroll=0;           // rolagem vertical da aba (px)
  std::vector<float> focusAnims; // por item da fileira atual
  float scroll=0;                // rolagem vertical animada (px)
  PadState prevPad;              // borda/repeat do controle
  int holdFrames=0;              // frames segurando a direcao atual
};
struct NavResult { bool quit=false; bool launch=false; int launchIndex=-1;
  int settingsActivate=-1;  // item de Configuracoes p/ o app executar
  bool retroLaunch=false;   // A na aba Retro: lancar jogo focado
  bool retroGenerate=false; // X na aba Retro: gerar executavel solto
};
// Aplica um frame de controle CRU (D-pad/analogico ja mapeados em
// PadState): borda de subida + repeat (24 frames, depois a cada 6)
// nas direcoes, borda simples nos botoes. rowSizes = itens por
// fileira visivel. Cima/baixo trocam de fileira mantendo a coluna
// desejada (clamp se a fileira de destino for menor) e a rolagem
// vertical acompanha o foco.
NavResult navigate(NavState& nav,const PadState& rawPad,
                   const std::vector<int>& rowSizes,int libraryCount,
                   const std::vector<int>& retroRowSizes=
                       std::vector<int>());
// RB na home entra na aba Retro; B volta. Y na aba e Modal (app).
// Rolagem alvo p/ a fileira ficar visivel (0 nas duas primeiras).
float scrollTargetForNavRow(int row);
} // namespace metrone
