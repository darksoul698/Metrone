#pragma once
#include <memory>
#include "update/ports.h"
namespace metrone {
// Cliente HTTPS real (BearSSL) no build xsdk; nos testes
// portaveis, cliente que falha honesto (sem rede neste build).
std::unique_ptr<IHttpClient> createHttpsClient();
} // namespace metrone
