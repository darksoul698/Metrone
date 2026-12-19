#pragma once
// Tela Biblioteca numa tela so (decisao do dono, 2026-12-19, foto
// do Series360): categorias a esquerda, grade de capas a direita,
// busca/ordenar no topo, opcoes gerais na engrenagem e opcoes do
// jogo em modal. Sem navegacao por RB/LB: a antiga aba Retro vira
// categorias dentro desta tela (Emuladores + um sistema por vez).
// Logica portavel; desenho fica em app.
#include <cstdint>
#include <string>
#include <vector>
#include "config/layout.h"
#include "data/game.h"
#include "platform/platform.h"
#include "retro/retro_tab.h"
namespace metrone {
// Item da biblioteca: jogo do catalogo ou retro da biblioteca.txt,
// com a categoria de exibicao e o indice do sistema retro (p/ o
// gerar executavel saber o display/logo do sistema).
struct LibraryItem {
  Game game;
  std::string categoryLabel;  // Arcade, Megadrive / Genesis...
  std::string description;    // sinopse/formato p/ tela do jogo
  int retroSystem=-1;
};
struct LibraryCategory {
  std::string id;     // todos, favoritos, xbox360, arcade, sega,
                      // emuladores, retro:<sistema>, ocultos...
  std::string label;
  int count=0;
};
std::vector<LibraryItem> buildLibraryItems(
    const GameList& catalog,const std::vector<RetroTabSystem>& retro);
// Categorias da foto, na ordem, + sistemas retro entre Emuladores
// e Ocultos. Contagem ja filtrada (oculto so em Ocultos).
std::vector<LibraryCategory> libraryCategories(
    const std::vector<LibraryItem>& items,
    const std::vector<RetroTabSystem>& retro);
bool libraryItemInCategory(const LibraryItem& item,
                           const std::string& categoryId);
// Itens visiveis: categoria + busca (trecho do nome, sem caixa)
// + ordenacao. Indice devolvido e posicao em items.
std::vector<int> libraryVisible(const std::vector<LibraryItem>& items,
                                const std::string& categoryId,
                                const std::string& query,SortMode sort);
const char* librarySortLabel(SortMode sort);
SortMode libraryNextSort(SortMode sort);
bool isSegaSystem(const std::string& systemId);

enum class LibraryZone { Categories, Grid, Top };
enum class LibraryAction { None, Launch, GameOptions, Search,
                           Settings, Home, Exit };
struct LibraryState {
  int category=0;                 // indice em libraryCategories
  int focus=0;                    // indice na lista visivel
  bool showCategories=true;       // Y mostra/esconde (foto)
  LibraryZone zone=LibraryZone::Grid;
  int topIndex=0;  // 0 home, 1 biblioteca, 2 config, 3 busca, 4 ordenar
  SortMode sort=SortMode::Name;   // Ordenar: A-Z (foto)
  std::string query;
  float scroll=0;                 // rolagem vertical animada (px)
};
// Um frame de controle ja em borda (quem chama aplica repeat).
// LT/RT troca categoria, Y categorias, X opcoes do jogo, A abre
// (nas categorias: volta pras capas), B sai, Start configuracoes.
// Cima da 1a fileira da grade sobe p/ o topo (icones/busca/ordenar);
// esquerda da 1a coluna entra nas categorias.
LibraryAction libraryNavigate(LibraryState& st,const PadState& edge,
                              int categoryCount,int visibleCount,
                              int columns);
// Rolagem alvo p/ a fileira focada caber (2 fileiras visiveis).
float libraryScrollTarget(int focus,int columns,float rowStep);
int libraryColumns(bool showCategories);  // 6 com categorias (foto)

// Opcoes do jogo (modal X): jogar/detalhes/gerar so onde cabe.
struct LibraryOption {
  std::string id,label,group;  // Jogo / Organizar / Aparencia
  std::uint32_t icon=0;        // codepoint Fluent (ui/icons.h)
};
std::vector<LibraryOption> libraryGameOptions(const Game& game);
// Indicador de armazenamento da foto: "USB 1 / 3,3 GB livres de
// 238 GB" + % usado p/ o anel. Sem dados = texto vazio.
struct StorageInfo {
  std::string device; std::uint64_t freeBytes=0,totalBytes=0;
  bool valid=false;
};
int storageUsedPercent(const StorageInfo& s);
std::string storageFreeLine(const StorageInfo& s);
} // namespace metrone
