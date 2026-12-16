# third_party

## BearSSL (a adicionar)

TLS para o OTA (`src/update/https_bearssl.cpp`) e futuras chamadas
HTTPS. Licença MIT, código C pequeno e portável, sem dependência de
sistema operacional — combina com o xsdk.

Como entra (quando o dono autorizar baixar):

```bash
git submodule add https://www.bearssl.org/git/BearSSL third_party/bearssl
```

Build: compilar `third_party/bearssl/src/**/*.c` junto do título e
incluir `third_party/bearssl/inc`. Raízes de certificado: embutir as
necessárias para `api.github.com` e o CDN de assets do GitHub,
geradas com a ferramenta `brssl` do próprio BearSSL.

Nada foi baixado ainda; o módulo OTA compila e testa sem ele
(interface `IHttpClient` em `src/update/ports.h`).
