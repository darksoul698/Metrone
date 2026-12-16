#pragma once
#include <string>
#include <vector>
#include "update/ports.h"
#include "update/release.h"
#include "update/sha256.h"
namespace metrone {
enum class OtaState { Idle, Checking, Available, Downloading, Verifying,
                      Ready, Applying, Done, Failed };
struct OtaConfig {
  std::string repo="darksoul698/Metronone";
  OtaChannel channel=OtaChannel::Stable;
  bool automatic=false;   // false = so avisar; true = baixar sozinho
                          // (aplicar continua pedindo confirmacao)
  std::string installDir="game:/";   // onde mora o default.xex
};
// Maquina de estados do OTA. Regras de seguranca (docs/OTA.md):
// nunca aplica sem SHA-256 conferido; backup da versao anterior;
// marcador de boot p/ rollback; confirmacao do usuario por padrao.
class OtaUpdater {
 public:
  OtaUpdater(IHttpClient& http,IFileStore& files,ILauncher& launcher,
             IHasher& hasher,OtaConfig cfg);
  OtaState state() const { return state_; }
  const Release* available() const {
    return state_==OtaState::Available||state_==OtaState::Ready
               ?&release_:nullptr; }
  const std::string& error() const { return error_; }
  // idle -> checking -> available | idle (sem novidade) | failed
  bool check(const std::string& currentVersion);
  // available -> downloading -> verifying -> ready | failed
  // Exige confirmacao, salvo ota_automatico (so o download).
  bool download(bool userConfirmed);
  // ready -> applying -> done (relanca) | failed (com rollback)
  // Nunca chamar durante jogo: so na dash, com confirmacao.
  bool apply(bool userConfirmed,bool inGame);
  // Boot: se ha marcador pendente, esta versao ainda nao provou que
  // abre. markBootOk() apos a tela inicial aparecer; se o marcador
  // sobreviver a um boot inteiro sem markBootOk, rollbackIfNeeded()
  // restaura o backup no boot seguinte.
  bool bootPending();
  void markBootOk();
  bool rollbackIfNeeded();
  void reset();  // failed/done -> idle
 private:
  bool fail(const std::string& why);
  std::string path(const std::string& name) const {
    return cfg_.installDir+name; }
  IHttpClient& http_; IFileStore& files_;
  ILauncher& launcher_; IHasher& hasher_;
  OtaConfig cfg_;
  OtaState state_=OtaState::Idle;
  Release release_;
  std::vector<std::uint8_t> payload_;
  std::string error_;
};
} // namespace metrone
