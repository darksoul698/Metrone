#pragma once
#include <string>
namespace metrone {
// Versao atual do Metrone (sobe a cada release publicada).
inline const char* appVersion() { return "0.1.0"; }
// Semver simples: [v]MAJOR.MINOR.PATCH[-prerelease][+build]
struct Version {
  int major=0, minor=0, patch=0;
  std::string prerelease;   // vazio = release estavel
  bool valid=false;
};
Version parseVersion(const std::string& text);
// -1 se a<b, 0 se igual, 1 se a>b. Prerelease < mesma versao estavel;
// prereleases comparam por identificadores separados por ponto.
int compareVersions(const Version& a, const Version& b);
bool isNewer(const std::string& candidate, const std::string& current);
} // namespace metrone
