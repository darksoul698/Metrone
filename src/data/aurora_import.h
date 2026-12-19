#pragma once
// Importacao do acervo Aurora para cache local (ideia do Metro720
// v0.4.3, docs/IDEIAS-METRO720.md): NUNCA montar .asset RXEA ao vivo
// durante a rolagem (criar/liberar textura fisica + varrer FATX com
// a GPU ativa derrubava o console). Importa uma vez, fora do loop
// de renderizacao, para capas//fundos/ do Metrone em formato
// pronto; a navegacao so le caminho direto do cache local.
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
// Raizes candidatas do GameData do Aurora, na ordem de procura.
std::vector<std::string> auroraGameDataRoots();
// Caminho do .asset de um titulo numa raiz: GC=capa, BK=fundo.
// dbid e o id interno do Aurora (pasta <TitleID>_<dbid>).
std::string auroraAssetPath(const std::string& root,
                            std::uint32_t titleId,std::uint32_t dbId,
                            bool background);
// Cache local do Metrone (dual resolution da capa: grade + destaque).
struct AuroraCachePaths {
  std::string cover;       // capas/<TitleID>.bin (224x304)
  std::string coverBig;    // capas/<TitleID>_big.bin (448x608)
  std::string background;  // fundos/<TitleID>.bin (1280x720)
};
AuroraCachePaths auroraCachePaths(const std::string& coversDir,
                                  const std::string& backgroundsDir,
                                  std::uint32_t titleId);
// Placeholder padrao da Xbox Live: rejeitar, nao e arte do jogo.
bool isXboxLivePlaceholder(std::uint64_t fileSize);
// Capa aberta (frente+verso): recorte da face frontal.
bool isOpenCover(int width,int height);
float openCoverFrontU0();  // 0.52667 medido no Metro720
// Prioridade de fonte da capa: customizada do dono > Aurora local
// > XboxUnity > boxart Xbox Live. Devolve a primeira disponivel.
enum class CoverSource { None, Custom, Aurora, XboxUnity, XboxLive };
CoverSource pickCoverSource(bool custom,bool aurora,bool unity,
                            bool live);
// Plano de importacao de um titulo: o que falta no cache local.
// Importador (thread fora do render) executa; navegacao nunca varre.
struct AuroraImportItem {
  std::uint32_t titleId=0, dbId=0;
  bool needCover=true, needBackground=true;
};
std::vector<AuroraImportItem> auroraImportPlan(
    const std::vector<AuroraImportItem>& titles,
    const std::vector<std::uint32_t>& cachedCovers,
    const std::vector<std::uint32_t>& cachedBackgrounds);
} // namespace metrone
