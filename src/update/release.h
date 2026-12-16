#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
enum class OtaChannel { Stable, Beta };
struct ReleaseAsset {
  std::string name;        // ex.: Metrone.xex, Metrone.xex.sha256
  std::string url;         // browser_download_url
  std::uint64_t size=0;
};
struct Release {
  std::string tag;         // ex.: v0.2.0
  std::string name;
  std::string notes;       // body da release
  bool prerelease=false;
  bool draft=false;
  std::vector<ReleaseAsset> assets;
  const ReleaseAsset* asset(const std::string& fileName) const;
};
// Parser minimo e tolerante do JSON da API de releases do GitHub
// (GET /repos/{owner}/{repo}/releases). Extrai so os campos usados;
// campo ausente/estranho nao quebra. Sem biblioteca JSON.
std::vector<Release> parseReleasesJson(const std::string& json);
// Melhor release para o canal: stable ignora prerelease; beta aceita.
// Retorna indice ou -1. Draft nunca entra.
int pickRelease(const std::vector<Release>& releases,OtaChannel channel,
                const std::string& currentVersion);
std::string releasesApiUrl(const std::string& repo);  // owner/nome
} // namespace metrone
