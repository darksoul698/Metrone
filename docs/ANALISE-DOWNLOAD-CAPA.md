# Análise: download de capa travando ~5 min (2026-12-20)

Relato: "Usar esta capa" levou quase 5 min, interface travada,
HDs USB acessando simultaneamente, nem o botão Xbox respondia.

## Caminho exato (antes)

Modal Alterar capa (`src/app/cover_choice.cpp`) e arte automática
(`src/net/libretro.cpp`), transporte `https_bearssl.cpp` (ssio
bloqueante sobre socket bloqueante), tudo na thread principal.

### 1. Abertura do modal — disco USB antes de qualquer rede
- Lia a ROM inteira (até 64 MB) do USB só para CRC opcional,
  mesmo sem DAT em cache para casar.
- Varredura do scraper: pastas candidatas de assets × tipos
  (box2d/cart/snap/snaptit ou 7 de fundo) × 5 nomes × 3
  extensões, cada `readAlias` tentando vários device paths.
  Centenas de aberturas no USB; até 3 candidatas decodificadas,
  compostas com faixa, codificadas PNG e gravadas.
- Logo relido/redecodificado a cada candidata.

### 2. Rede — timeout por leitura, não total
- `SO_RCVTIMEO=3 s` era por `recv`: servidor gotejando 1 byte
  a cada <3 s segurava indefinidamente; corpo até 8 MB.
- `connect()` bloqueante sem timeout próprio, um por endereço
  do DNS; `getaddrinfo` bloqueante, repetido a cada candidata
  (mesmo host), sem cache. Em rede ruim, DNS+connect de cada
  tentativa pode custar dezenas de segundos.
- Redirects: até 6 saltos, cada um com DNS+connect+TLS novos.
- Progresso só a cada 32–64 KB: sem bytes, sem redesenho —
  present parado por minutos. É isso que mata a interface e
  faz até o botão Xbox parecer morto (o título não apresenta
  quadro nem lê pad; o sistema espera o título).
- Arte automática somava: até 8 tentativas/tipo × 4 tipos
  (caixa, título, fundo, título) + symlink + 4 DATs com
  timeout de 15 s por leitura. Pior caso teórico: dezenas de
  minutos; 5 min observados são perfeitamente plausíveis.
- Cache de falha existia no modal/fundo, mas não na arte
  automática; candidata inexistente era retentada sempre.

### 3. Aplicar a capa — o pior acesso a disco
- `resolveRetroCoverPaths` resolvia a biblioteca INTEIRA:
  por jogo, dezenas a centenas de `exists` (geradas, escolhida,
  box2d/cart/... × 14 nomes × pastas de assets, images.bin,
  fundo idem × 3 extensões), cada um com vários device paths.
  Com centenas de jogos em HD USB: dezenas de milhares de
  aberturas — minutos, com os dois HDs piscando juntos
  (ROM/assets num, cache/capas no outro).
- Decode + composição 424×600 + encode PNG + escrita +
  leitura de volta, tudo síncrono; fundo idem em 720p.

## Correção (orçamento por quadro)

- Transporte novo fatiado (`IHttpJob::step(budgetMs)`): socket
  não-bloqueante + motor BearSSL manual; modal chama
  `step(8 ms)` por quadro, desenha progresso (KB + segundos),
  B cancela o download sem fechar o modal.
- `timeoutSec` virou teto TOTAL (DNS+connect+TLS+corpo+
  redirects): capa 6 s, corpo máx. 3 MB. Gotejamento não
  renova prazo. DNS cacheado por host; connect não-bloqueante
  com poll; log com tempos (total/dns/connect/bytes).
- Caminho síncrono restante (arte automática, fundo, OTA)
  usa o mesmo job em fatias de 50 ms redesenhando a cada
  fatia mesmo sem bytes — nenhuma espera sem present.
- Orçamentos: arte automática máx. 8 tentativas no total e
  12 s de relógio; fundo máx. 4 tentativas; DAT só dentro do
  orçamento. Cache de falha de 7 dias mantido.
- Disco: CRC só se DAT já em cache e ROM ≤ 8 MB e não-disco;
  scraper para na primeira candidata; aplicar capa resolve
  SÓ o jogo alvo (não a biblioteca); logo lido uma vez por
  prévia; escrita única por etapa, sem leitura de volta extra
  além da conferência da capa escolhida.
- Logs de tempo por etapa: abertura do modal, download
  (host/dns/connect/total), decode+faixa+escrita, aplicar.

## Pior caso depois

- Uma candidata de capa: 6 s no máximo, interface viva,
  B cancela na hora. Navegar por 8 candidatas mortas:
  cache de falha marca cada uma; teto 48 s só se o usuário
  insistir em todas, sempre cancelável e redesenhando.
- Arte automática completa: ~12 s de orçamento + decode.
- Aplicar: resolve de 1 jogo (dezenas de `exists`, não
  dezenas de milhares).

## Prova

- Suíte portável completa verde, com regressão de orçamento
  (arte sem rede ≤ 12 chamadas HTTP; fundo ≤ 4).
- Log no console: linhas `metrone: https ... em N ms
  (dns X, connect Y)`, `alterar capa ... em N ms`,
  `capa previa pronta ... total N ms`,
  `capa aplicar resolve 1 jogo N ms`.
- Só o console prova: DNS real da rede dele (única chamada
  ainda bloqueante, agora 1× por host e logada) e fluidez
  do botão Xbox durante o download.
