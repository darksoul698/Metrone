#include "update/ota.h"
namespace metrone {
namespace {
const char* kXex="default.xex";
const char* kNew="default.xex.new";
const char* kBak="default.xex.bak";
const char* kMarker="ota_boot_pending.txt";
const char* kAsset="Metrone.xex";
const char* kAssetSha="Metrone.xex.sha256";
} // namespace
OtaUpdater::OtaUpdater(IHttpClient& http,IFileStore& files,
                       ILauncher& launcher,IHasher& hasher,OtaConfig cfg)
    : http_(http),files_(files),launcher_(launcher),hasher_(hasher),
      cfg_(cfg) {}
bool OtaUpdater::fail(const std::string& why){
  state_=OtaState::Failed; error_=why; payload_.clear(); return false;
}
bool OtaUpdater::check(const std::string& currentVersion){
  if(state_!=OtaState::Idle) return false;
  state_=OtaState::Checking; error_.clear();
  std::vector<std::uint8_t> body;
  if(!http_.get(releasesApiUrl(cfg_.repo),body))
    return fail("sem rede ou GitHub inacessivel");
  std::string json(body.begin(),body.end());
  auto releases=parseReleasesJson(json);
  int idx=pickRelease(releases,cfg_.channel,currentVersion);
  if(idx<0){ state_=OtaState::Idle; return true; }  // ja esta atual
  release_=releases[idx];
  state_=OtaState::Available;
  return true;
}
bool OtaUpdater::download(bool userConfirmed){
  if(state_!=OtaState::Available) return false;
  if(!userConfirmed&&!cfg_.automatic)
    return fail("download sem confirmacao");
  const ReleaseAsset* xex=release_.asset(kAsset);
  const ReleaseAsset* sha=release_.asset(kAssetSha);
  if(!xex||!sha) return fail("release sem asset ou sem .sha256");
  state_=OtaState::Downloading;
  std::vector<std::uint8_t> shaBody;
  if(!http_.get(sha->url,shaBody)) return fail("falha ao baixar .sha256");
  if(!http_.get(xex->url,payload_)) return fail("falha ao baixar .xex");
  if(xex->size&&payload_.size()!=xex->size)
    return fail("tamanho baixado difere do asset");
  state_=OtaState::Verifying;
  std::string expected(shaBody.begin(),shaBody.end());
  if(!verifySha256(hasher_,payload_,expected))
    return fail("SHA-256 nao confere: download descartado");
  state_=OtaState::Ready;
  return true;
}
bool OtaUpdater::apply(bool userConfirmed,bool inGame){
  if(state_!=OtaState::Ready) return false;
  if(inGame) return fail("nunca atualizar durante jogo");
  if(!userConfirmed) return fail("aplicar exige confirmacao");
  state_=OtaState::Applying;
  // Grava o novo ao lado, so depois troca: nunca deixa meio arquivo
  // no lugar do default.xex.
  if(!files_.write(path(kNew),payload_))
    return fail("falha ao gravar o novo .xex");
  files_.remove(path(kBak));
  if(files_.exists(path(kXex))&&!files_.rename(path(kXex),path(kBak))){
    files_.remove(path(kNew));
    return fail("falha ao guardar backup da versao atual");
  }
  if(!files_.rename(path(kNew),path(kXex))){
    files_.rename(path(kBak),path(kXex));   // rollback imediato
    return fail("falha na troca do .xex; backup restaurado");
  }
  std::string marker=release_.tag+"\n";
  files_.write(path(kMarker),
               std::vector<std::uint8_t>(marker.begin(),marker.end()));
  payload_.clear();
  state_=OtaState::Done;
  launcher_.launch(path(kXex));   // relanca ja na versao nova
  return true;
}
bool OtaUpdater::bootPending(){ return files_.exists(path(kMarker)); }
void OtaUpdater::markBootOk(){ files_.remove(path(kMarker)); }
bool OtaUpdater::rollbackIfNeeded(){
  if(!bootPending()) return false;
  // Boot anterior nao chegou a markBootOk: versao nova nao abriu.
  if(!files_.exists(path(kBak))) { markBootOk(); return false; }
  files_.remove(path(kXex));
  bool ok=files_.rename(path(kBak),path(kXex));
  markBootOk();
  if(ok) launcher_.launch(path(kXex));
  return ok;
}
void OtaUpdater::reset(){
  if(state_==OtaState::Failed||state_==OtaState::Done){
    state_=OtaState::Idle; error_.clear(); payload_.clear();
  }
}
} // namespace metrone
