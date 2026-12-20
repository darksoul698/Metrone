#pragma once
// Aba Retro integrada a dash (decisao do dono, 2026-12-19): o
// Salvia Config vira aba do Metrone. Sistemas e jogos vem de
// biblioteca.txt (enriquecedor no PC, identificacao por CRC);
// A lanca via autoboot, Y abre o Modal, X gera executavel solto,
// B volta p/ a home. Sair do jogo reabre a dash na mesma aba
// (retorno.txt), parecendo que nunca saiu -- ciclo completo exige
// Metrone como dash padrao do DashLaunch (docs/RETRO.md).
#include <cstdint>
#include <string>
#include <vector>
#include "config/config.h"
#include "data/game.h"
#include "paths/state.h"
#include "retro/retro.h"
#include "retro/systems.h"
namespace metrone {
struct RetroTabSystem {
  std::string id;       // genesis, snes...
  std::string display;  // Megadrive / Genesis, Super Nintendo...
  GameList games;
  // Reaproveitado da instalacao do Salvia (somente leitura):
  std::string coreFile;       // Genesis-Plus-GX.xex
  std::string formatLine;     // 4:3 - 320x224 - cartucho - A B C
  std::string assetsDir;      // assets= resolvido (c/ arte)
  std::string titleBkgDir;    // title_bkg_assets= resolvido
  std::string titlePath;      // <assets>\title.png (logo do console)
  std::string backgroundPath; // <assets>\background.jpg
  std::string musicFile;      // music_file= (fundo musical do sistema)
  bool hasTitle=false, hasBackground=false, hasPackedArt=false;
};
// Uma aba do Salvia como esta na instalacao do dono:
// salvia.cfg (emulators=ordem) + config/<emu>.cfg por sistema.
// name= e o nome exato da aba; assets=/title_bkg_assets= guardam
// title.png, background.jpg, box2d/snap/snaptit/synopsis ou o
// pacote images.bin; rom_directory= casa com a pasta da ROM.
struct SalviaEmuConfig {
  std::string internalName;  // nome do arquivo config/<emu>.cfg
  std::string name, system, description, executable, romDirectory;
  std::string assets, titleBkgAssets, musicFile;
};
std::vector<std::string> parseSalviaEmulatorList(
    const std::string& salviaCfgText);
SalviaEmuConfig parseSalviaEmuConfig(const std::string& internalName,
                                     const std::string& text);
// Casa cada sistema da aba com a config do Salvia (pasta da ROM,
// executavel ou nome interno), troca o nome da fileira pelo name=
// dele e aponta capa/fundo p/ a arte ja baixada (box2d/snap) e
// save/state/cheat/.opt existentes viram selo no jogo. Le da
// pasta dele em tempo de execucao; nada e copiado p/ o repo.
// exists recebe caminho alias (Hdd1:\...); quem chama traduz.
void applySalviaConfigs(std::vector<RetroTabSystem>& tab,
                        const Config& cfg,
                        const std::vector<SalviaEmuConfig>& emus,
                        const FileExists& exists);
// Caminhos candidatos da arte de um jogo na pasta assets do emu.
// Pastas onde a arte do scraper pode morar, na ordem: assets=,
// title_bkg_assets=, assets/<sistema|pasta|apelidos|mame|fbn>.
// cfg real varia (fbneo: assets=assets\mame, title_bkg=assets\fbn)
// e assets= pode vir pelado/game:\/relativo (2026-12-19).
std::vector<std::string> salviaAssetDirs(
    const Config& cfg,const RetroTabSystem& sys);
std::string salviaBoxArtPath(const std::string& assetsDir,
                             const std::string& romFileName);
// Miniatura do cartucho/midia: candidatos na ordem cart/,
// cartridge/, box3d/, support/, media/ e box2d/ (no Salvia o
// box2d ja e a imagem da caixa/cartucho, README dele). Arte
// por tipo mora em assets/<emu>/: title.png=logo do console,
// box2d/<rom>.png=capa/cartucho, snap/<rom>.png=screenshot,
// snaptit/<rom>.png=tela de titulo, synopsis/<rom>.txt.
std::vector<std::string> salviaCartArtPaths(
    const std::string& assetsDir,const std::string& romFileName);
std::string salviaSnapPath(const std::string& assetsDir,
                           const std::string& romFileName);
// biblioteca.txt v2: sistema|display|nome|rom|crc32|capa|traducoes
// ROM mora em <retro_cores_pasta>\roms\<pasta>\<rom>; pasta do dono
// preserva caixa (Genesis com G maiusculo). Linha quebrada ignora.
std::string retroRomFolder(const std::string& systemId);
std::vector<RetroTabSystem> parseRetroLibrary(const std::string& text,
                                              const Config& cfg);
// Pasta de saida retro: UM componente por nivel, nunca o display
// cru. Sistema = primeiro segmento antes de '/' ou '\' com trim
// ("Megadrive / Genesis" -> "Megadrive"; sem barra, mantem e so
// sanitiza). Jogo = nome sanitizado p/ FATX (sem \ / : * ? " < > |
// nem controle, espacos colapsados, sem ponto/espaco no fim).
// Display/nome completos seguem na tela, capa e rom.txt; so o
// componente de pasta muda (barra crua aninhava um nivel a mais:
// Games\Retro\Megadrive \ Genesis\<Jogo>).
std::string retroSystemFolderName(const std::string& display);
std::string retroGameFolderName(const std::string& name);
// X na aba: executavel solto do jogo focado, mesmo formato do
// Salvia Config/gerador PC: <retro_saida>\<Sistema limpo>\
// <Jogo sanitizado>\default.xex (copia do stub template, TitleID
// remendado) + rom.txt. Idempotente: nao sobrescreve o que ja
// existe.
std::uint32_t retroTitleId(const std::string& systemId,
                           const std::string& name);
bool patchXexTitleId(std::vector<std::uint8_t>& xex,
                     std::uint32_t titleId);
struct RetroGenerateResult {
  bool ok=false; bool created=false;
  std::string dir, message;
};
RetroGenerateResult generateRetroShortcut(
    IStateFiles& files,const Config& cfg,const Game& game,
    const std::string& display);
// Geracao completa no console (X da aba): stub + rom.txt +
// capa.png 424x600 com faixa/logo + <TitleID>.bin S3DV ao lado,
// tudo no app, sem PC. Logo de sys.titlePath (assets do Salvia
// dele); arte box2d -> cartucho -> snap; sem arte/logo, fallback
// procedural/texto e aviso na mensagem. Capa sempre regerada;
// stub/rom.txt idempotentes (nao sobrescreve edicao do dono).
// withCover=false: so stub+rom.txt, sem mexer na capa (acao
// "Gerar executavel" separada de "Alterar capa", 2026-12-19).
RetroGenerateResult generateRetroShortcut(
    IStateFiles& files,const Config& cfg,const Game& game,
    const RetroTabSystem& sys,bool withCover=true);
} // namespace metrone
