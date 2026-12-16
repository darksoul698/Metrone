#pragma once
// Layout orientado a dados: fileira e grade sao objetos de configuracao,
// nao telas hardcoded. Serializavel em texto (ver config.cpp).
#include <string>
#include <vector>
namespace metrone {
enum class RowSource { Recent, Favorites, MostPlayed, Added, All, Hidden,
                       Collection, Category, Folder, Platform, Shortcuts };
enum class SortMode { Name, Recent, MostPlayed, Size, Platform };
enum class CardAspect { Portrait, Square, Wide };
enum class CardInfo { Name, Platform, Size, LastPlayed, PlayCount };
struct RowConfig {
  RowSource source=RowSource::Recent;
  std::string key;             // colecao/categoria/pasta quando aplicavel
  std::string title;
  SortMode sort=SortMode::Recent;
  int limit=0;                 // 0 = sem limite
  float tileScale=1.0f;        // multiplica o bloco do tema
  float gapScale=1.0f;
  bool visible=true, showTitle=true;
};
struct GridConfig {
  int columns=8;
  CardAspect aspect=CardAspect::Portrait;
  float gap=19.0f;
  std::vector<CardInfo> info{CardInfo::Name};
  SortMode sort=SortMode::Name;
  bool showBanner=true;        // faixa lateral da plataforma
};
struct HomeConfig {
  int blocksColumns=8;         // 2a fileira: atalho span 2, jogo span 1
  std::vector<RowConfig> rows;
  GridConfig library;
};
HomeConfig presetShelf();      // estante estilo Series (padrao)
HomeConfig presetDenseGrid();  // grade densa tipo Aurora
HomeConfig presetMinimal();    // poucas fileiras, blocos grandes
} // namespace metrone
