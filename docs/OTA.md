# OTA — atualização via GitHub Releases

O Metrone se atualiza sozinho a partir das releases do GitHub, com
HTTPS via BearSSL. É o que acelera o teste: publica a release, o
console baixa, confere e relança na versão nova — sem FTP, sem
pendrive, sem tirar o HD.

## Formato da release

Cada release publicada precisa de dois assets, com estes nomes exatos:

- `Metrone.xex` — o título compilado com o xsdk;
- `Metrone.xex.sha256` — texto com o hash, formato `sha256sum`:
  `<64 hex>  Metrone.xex`.

A tag é a versão semver: `v0.2.0` (stable) ou `v0.3.0-beta.1`
(prerelease no GitHub = canal beta). Release sem os dois assets é
ignorada pelo atualizador; draft nunca é oferecido.

## Fluxo no console

```
idle → checking → available → downloading → verifying → ready
     → applying → done (relança)        qualquer etapa → failed
```

1. **checking** — `GET https://api.github.com/repos/{ota_repo}/releases`
   via BearSSL; parser mínimo extrai tag, notas, prerelease e assets.
2. **available** — há versão maior que a atual no canal configurado;
   a dash avisa e mostra as notas. Nada baixa sem o usuário aceitar,
   salvo `ota_automatico=1` (que só automatiza o download).
3. **downloading/verifying** — baixa `Metrone.xex` e o `.sha256`,
   confere tamanho e **SHA-256**. Hash não confere = descarta tudo.
4. **applying** — grava `default.xex.new`, guarda o atual como
   `default.xex.bak`, troca por rename (atômico no mesmo volume),
   escreve o marcador `ota_boot_pending.txt` e relança.
5. **boot** — se a tela inicial aparece, `markBootOk()` apaga o
   marcador. Se um boot inteiro passar sem isso, o boot seguinte
   restaura o `.bak` (rollback) e relança na versão anterior.

## Segurança

- Nunca aplica sem SHA-256 conferido; o hash vem da mesma release,
  então o TLS (BearSSL, certificado verificado) é a raiz de confiança.
- Backup da versão anterior sempre presente (`default.xex.bak`).
- Rollback automático se a versão nova não abrir.
- Nunca atualiza durante jogo; aplicar pede confirmação sempre.
- Falha em qualquer etapa deixa o `default.xex` atual intacto:
  o novo só entra por rename depois de gravado e verificado.
- **Preservação de estado (layout adotado, `docs/ESTRUTURA-SERIES360.md`):**
  o OTA só pode trocar `default.xex` (+ `.new`/`.bak`/marcador) e
  arquivos sob `assets\`. Nunca apaga nem sobrescreve `config.ini`,
  estado `.txt` da raiz (`colecoes.txt`, `recentes.txt`, `tempo.txt`,
  `pastas.txt`, `nomes.txt`, `retorno.txt`, `metrone.log`), nem os
  caches `capas\`, `fundos\` e `cache\`. A regra é código testado:
  `otaMayReplacePath()` em `src/paths/state.cpp`.

## Configuração (`config.ini`)

```ini
ota_repo=darksoul698/Metrone
ota_canal=stable        ; ou beta
ota_automatico=0        ; 1 = baixa sozinho, aplicar continua manual
```

## Publicar uma release de teste

```bash
# 1. compila com o xsdk e gera o hash
sha256sum Metrone.xex > Metrone.xex.sha256
# 2. sobe a versao em src/update/version.h (appVersion)
# 3. cria a release no GitHub com os dois assets
gh release create v0.2.0 Metrone.xex Metrone.xex.sha256 \
  --repo darksoul698/Metrone --notes "o que mudou"
# beta: acrescentar --prerelease
```

## Ciclo de teste

push → compila no Codespace/xsdk → publica release (beta) →
console no canal beta avisa, baixa, confere, relança → testou.
Se a versão nova quebrar na abertura, o rollback volta sozinho
para a anterior; o `.bak` também permite voltar na mão via FTP.

## Estado

Lógica completa e testada fora do console (`tests/test_update.cpp`:
semver, parser JSON, SHA-256, máquina de estados, falha e rollback
com fakes). Falta a camada real: HTTPS BearSSL sobre sockets
XAM/xsdk (`src/update/https_bearssl.cpp`, TODO(xsdk)) e os arquivos
via platform — só valida com xsdk compilado e no console.
