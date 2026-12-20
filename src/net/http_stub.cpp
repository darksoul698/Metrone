#include "net/http_factory.h"
namespace metrone {
namespace {
struct NoNetworkClient : IHttpClient {
  bool get(const std::string&,std::vector<std::uint8_t>&,
           const HttpProgress&,std::size_t,int,
           const HttpCancel&) override {
    return false; }
  std::string lastError() const override {
    return "sem rede neste build (teste portavel)"; }
};
} // namespace
std::unique_ptr<IHttpClient> createHttpsClient(){
  return std::make_unique<NoNetworkClient>();
}
} // namespace metrone
