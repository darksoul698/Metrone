#pragma once
// Download libretro direto no console (prioridade do dono,
// 2026-12-19; o Salvia dele nao baixou arte): capa (Named_Boxarts),
// fundo (Named_Snaps/Titles) e descricao (metadat do
// libretro-database: developer/publisher/releaseyear/genre).
// Fonte primaria raw.githubusercontent.com (o servidor
// thumbnails.libretro.com estava vazio em 2026-12-19; fica como
// reserva). Cache uma vez por jogo em capas/ fundos/ cache/ por
// TitleID; depois tudo offline. Nunca baixa ROM, so arte/texto.
#include <string>
#include <vector>
#include "config/config.h"
#include "data/game.h"
#include "paths/state.h"
#include "update/ports.h"
namespace metrone {
// Nomes candidatos No-Intro: nome do jogo, stem da ROM, limpo e
// variantes de regiao (USA > USA,Europe > World > Europe > Japan
// > Brazil), sem repetir.
std::vector<std::string> libretroNameCandidates(
    const std::string& gameName,const std::string& romPath);
// Com nome canonico do DAT (CRC): sugestao extra no fim;
// baixar pelo nome nao exige casamento por CRC.
std::vector<std::string> libretroNameCandidates(
    const std::string& gameName,const std::string& romPath,
    const std::string& canonical);
// URLs em ordem p/ um tipo (Named_Boxarts/Snaps/Titles).
std::vector<std::string> libretroThumbUrls(
    const std::string& thumbSystem,const std::string& kind,
    const std::vector<std::string>& names);
std::string libretroDatUrl(const std::string& kind,
                           const std::string& thumbSystem);
// Extrai campo (developer/publisher/releaseyear/genre) do DAT
// metadat p/ o jogo (comment casa com candidato ou titulo limpo,
// preferindo entrada sem Beta/Proto).
std::string parseDatField(const std::string& dat,
                          const std::string& field,
                          const std::vector<std::string>& names);
struct LibretroArtResult {
  bool ok=false;             // capa baixada ou ja em cache
  std::string coverPath;     // capas\<TitleID>.png (arte crua)
  std::string backgroundPath;// fundos\<TitleID>.png
  std::string description;   // cache\<TitleID>.txt
  std::string message;       // curto p/ tela/log
};
// Baixa o que faltar (cache primeiro). progress recebe texto
// curto de etapa; falha de rede = ok=false honesto, sem travar.
LibretroArtResult downloadLibretroArt(
    IHttpClient& http,IStateFiles& files,const Paths& paths,
    const Game& game,
    const std::function<void(const std::string&)>& progress=nullptr);
// So o fundo 720p do focado (Named_Snaps -> Named_Titles pelo
// nome), cache fundos/<TitleID>.png + cache de falha de 7 dias.
// Chamado sob demanda quando o scraper nao tem background;
// teto curto de tentativas p/ nao travar a interface.
LibretroArtResult downloadLibretroBackground(
    IHttpClient& http,IStateFiles& files,const Paths& paths,
    const Game& game,
    const std::function<void(const std::string&)>& progress=nullptr);
} // namespace metrone
