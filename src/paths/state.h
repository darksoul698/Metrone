#pragma once
// Layout da pasta no console e estado legivel na raiz.
// Pasta unica autossuficiente (ex. Hdd1:\apps\Metrone\), no modelo
// observado no Series360: config/estado .txt ao lado do default.xex,
// assets substituiveis em assets\, cache em capas/fundos/cache.
// Estado so nasce quando a funcao e usada; ausencia nao e erro.
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "config/config.h"
#include "data/game.h"
namespace metrone {
struct Paths {
  std::string root="game:\\";  // pasta do titulo no console
  explicit Paths(std::string r="game:\\"):root(std::move(r)){}
  std::string join(const std::string& rel) const;
  std::string config() const { return join("config.ini"); }
  std::string collections() const { return join("colecoes.txt"); }
  std::string recents() const { return join("recentes.txt"); }
  std::string playTime() const { return join("tempo.txt"); }
  std::string scanFolders() const { return join("pastas.txt"); }
  std::string names() const { return join("nomes.txt"); }
  std::string log() const { return join("metrone.log"); }
  std::string returnMarker() const { return join("retorno.txt"); }
  std::string otaMarker() const { return join("ota_boot_pending.txt"); }
  std::string importMarker() const {
    return join("importado_series360.txt"); }
  std::string assetsDir() const { return join("assets"); }
  std::string coversDir() const { return join("capas"); }
  std::string backgroundsDir() const { return join("fundos"); }
  std::string cacheDir() const { return join("cache"); }
  std::string coverFor(std::uint32_t titleId) const;
  std::string backgroundFor(std::uint32_t titleId) const;
};
// Arquivos injetaveis: console usa StdStateFiles; teste usa fake.
struct StateDirEntry {
  std::string name;
  bool isDir=false;
  std::uint64_t sizeBytes=0;
};
struct IStateFiles {
  virtual ~IStateFiles()=default;
  virtual bool readText(const std::string& path,std::string& out)=0;
  virtual bool writeText(const std::string& path,
                         const std::string& text)=0;
  virtual bool exists(const std::string& path)=0;
  virtual bool ensureDir(const std::string& path)=0;
  // Lista uma pasta (sem recursao). false = pasta nao abre; pasta
  // vazia retorna true com entries vazio. Quem chama traduz alias
  // Aurora (Hdd1:) p/ device path antes (retro/autoboot.h).
  virtual bool listDir(const std::string&,
                       std::vector<StateDirEntry>&){ return false; }
};
class StdStateFiles : public IStateFiles {
 public:
  bool readText(const std::string& path,std::string& out) override;
  bool writeText(const std::string& path,
                 const std::string& text) override;
  bool exists(const std::string& path) override;
  bool ensureDir(const std::string& path) override;
  bool listDir(const std::string& path,
               std::vector<StateDirEntry>& out) override;
};
struct Collection {
  int id=0; std::string name; std::vector<std::string> members;
};
struct RecentEntry { std::uint32_t id=0; std::uint64_t timestamp=0; };
struct ScanFolder { std::string path; int type=7; int depth=0; };
struct UserState {
  std::vector<Collection> collections;      // 0=Favoritos, 999=Ocultos
  std::vector<RecentEntry> recents;         // cronologico
  std::map<std::uint32_t,std::uint64_t> playSeconds;
  std::vector<ScanFolder> scanFolders;
  std::map<std::uint32_t,std::string> names;
};
// Parse/serialize tolerantes: linha quebrada e ignorada, nunca lanca.
std::vector<Collection> parseCollections(const std::string& text);
std::string serializeCollections(const std::vector<Collection>& v);
std::vector<RecentEntry> parseRecents(const std::string& text);
std::string serializeRecents(const std::vector<RecentEntry>& v);
std::map<std::uint32_t,std::uint64_t> parsePlayTime(
    const std::string& text);
std::string serializePlayTime(
    const std::map<std::uint32_t,std::uint64_t>& v);
std::vector<ScanFolder> parseScanFolders(const std::string& text);
std::string serializeScanFolders(const std::vector<ScanFolder>& v);
std::map<std::uint32_t,std::string> parseNames(const std::string& text);
std::string serializeNames(
    const std::map<std::uint32_t,std::string>& v);
// Aplica estado ao catalogo: favoritos/ocultos/colecoes por caminho
// ou TitleID no caminho, nome editado, recentes e tempo.
void applyState(GameList& games,const UserState& state);
class StateStore {
 public:
  StateStore(IStateFiles& files,Paths paths=Paths())
      :files_(files),paths_(std::move(paths)){}
  const Paths& paths() const { return paths_; }
  UserState load() const;              // ausente = vazio, sem criar
  bool saveCollections(const UserState& s);
  bool saveRecents(const UserState& s);
  bool savePlayTime(const UserState& s);
  bool saveScanFolders(const UserState& s);
  bool saveNames(const UserState& s);
  bool saveAll(const UserState& s);
  // Pastas preguiçosas: chamar so quando cache/arte for usado.
  bool ensureCacheDirs();
  bool ensureAssetDirs();
 private:
  IStateFiles& files_; Paths paths_;
};
// Importador somente-leitura do Series360: le a pasta indicada,
// mescla sem apagar estado nosso e nunca escreve nela nem importa
// capas/fundos/assets. Marcador nosso evita reimportar (e ressuscitar
// item apagado) a cada boot. Retorna true se algo foi mesclado.
bool importSeries360(IStateFiles& files,const Paths& ours,
                     const std::string& seriesDir,UserState& state,
                     Config& config);
// OTA so pode trocar executavel/marcador/assets; estado, config,
// capas, fundos e cache sao intocaveis (docs/OTA.md).
bool otaMayReplacePath(const std::string& relativePath);
} // namespace metrone
