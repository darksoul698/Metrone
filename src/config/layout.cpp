#include "config/layout.h"
namespace metrone {
static RowConfig row(RowSource s,const char* t,SortMode so,int lim=0){
  RowConfig r; r.source=s; r.title=t; r.sort=so; r.limit=lim; return r; }
HomeConfig presetShelf(){
  HomeConfig h;
  h.rows.push_back(row(RowSource::Recent,"Continuar jogando",SortMode::Recent,8));
  h.rows.push_back(row(RowSource::Favorites,"Favoritos",SortMode::Name));
  h.rows.push_back(row(RowSource::Shortcuts,"Atalhos",SortMode::Name));
  h.rows.push_back(row(RowSource::MostPlayed,"Mais jogados",SortMode::MostPlayed));
  h.rows.push_back(row(RowSource::Added,"Adicionados",SortMode::Recent));
  h.library.columns=8; h.library.aspect=CardAspect::Portrait;
  return h;
}
HomeConfig presetDenseGrid(){
  HomeConfig h=presetShelf();
  h.library.columns=10; h.library.gap=12.0f;
  h.library.info={CardInfo::Name,CardInfo::Platform};
  for (auto& r:h.rows) r.tileScale=0.85f;
  return h;
}
HomeConfig presetMinimal(){
  HomeConfig h;
  h.rows.push_back(row(RowSource::Recent,"Continuar jogando",SortMode::Recent,6));
  h.rows.push_back(row(RowSource::Favorites,"Favoritos",SortMode::Name));
  for (auto& r:h.rows) r.tileScale=1.2f;
  h.library.columns=6; h.library.aspect=CardAspect::Wide;
  return h;
}
} // namespace metrone
