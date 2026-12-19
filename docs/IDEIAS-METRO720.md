# Ideias do Metro720 incorporadas ao Metrone

Documento do dono recebido em 2026-12-19
(`documenta_o_e_arquitetura_do_projeto_metro_720.md`, 122 linhas):
"incorporar as ideias que achar válidas". Regra combinada: **ideias
e arquitetura liberadas; código e visual rejeitado, não** — a
decisão de 16/12 (refazer do zero, main pequeno, sem copiar o
Metro720) segue valendo. Nada aqui foi copiado; cada item foi
reimplementado ou registrado como desenho nosso.

## Veredito por item

| Ideia do Metro720 | Veredito | Estado no Metrone |
|---|---|---|
| Home Series UI, prateleiras, Continuar jogando | **Já temos** | Estante estilo Series360/Series, fileiras configuráveis, foco 1,25× |
| Proporção real de caixa ~0,73, capa integral sem decepar topo | **Incorporar** | Tile retrato ×1,41 (0,71) já é a régua; `COVER_CROP=0` vira regra quando a capa real entrar (M3): arte integral, faixa é overlay, nunca corte do topo |
| 4 cards inferiores (Aparência/Arquivos/Console/Todos) com fade na rolagem | **Roadmap** | Boa navegação; entra com Arquivos/Console reais, não como enfeite vazio |
| Barra superior: avatar+gamertag, versão/resolução, 3 ícones Fluent | **Roadmap** | Ícones Fluent já empacotados; barra entra com perfil real (XAM estágio 2) |
| Toast de progresso (OTA/importação) | **Incorporar** | Desenho registrado; entra junto do OTA ligado e da importação Aurora |
| Modal "Quem está jogando?" | **Roadmap** | Depende de signin XAM validado no console; não travar o boot atrás de modal |
| Gaveta lateral Back com 10 ações | **Incorporar (adaptado)** | Back hoje sai da home; gaveta é melhor uso. Ações que já existem (Início/Biblioteca/Configurações/Importar Aurora/OTA) primeiro; bandeja SMC/reiniciar/desligar só com prova no console e confirmação |
| Wallpaper hero Ken Burns na GPU (UV, zoom ~6%) | **Já temos** | Zoom lento medido do Series360 (1,10+0,07·sin) + crossfade; UV na GPU quando a arte real entrar |
| Degradê inferior limpo (só metade de baixo) | **Incorporar** | Fundo atual é gradiente inteiro; com wallpaper real, degradê só embaixo preserva o topo |
| Filtro anti-placeholder Xbox Live (0x80ae) | **Incorporado agora** | `isXboxLivePlaceholder()` em `src/data/aurora_import.*`, testado |
| Overscan no shader | **Já temos** | Config de overscan existe; aplicar no shader é o passo M3 |
| Capas HD dupla resolução (224x304 + 448x608 destaque) | **Incorporado (modelo)** | Slot `BigCover` 448x608 no pool de texturas + cache `_big.bin`; Catmull-Rom/sharpen na importação, não no frame |
| Prioridade de capa: custom > Aurora > XboxUnity > Xbox Live | **Incorporado agora** | `pickCoverSource()` testado; download Unity/Live é fase rede |
| Faixas por categoria (360/XBLA/clássico/indie/homebrew) | **Já temos + agora** | Faixas `.bin` próprias já desenhadas; detecção por `content_type`/prefixo 0x5841 em `platformForContentType()` |
| Faixa S3CV binário + PNG transparente fallback | **Roadmap** | Nosso MTBX já é o binário pronto; PNG do dono como fallback é boa personalização futura |
| Faixas retro por sistema (SNES/MD/PS1/...) | **Roadmap** | Casa com o Modal Y/autoboot; gerar do nosso atlas, sem asset alheio |
| Importação Aurora p/ cache local vs leitura ao vivo | **Incorporado (desenho+modelo)** | Decisão adotada como regra: nunca montar RXEA na rolagem. Raízes candidatas, caminhos GC/BK, cache dual-res e plano de importação em `aurora_import.*`, testados; executor na thread de importação é o M3 |
| RXEA nativo (header, tiling, 8IN16/8IN32) | **Parcial** | Parser de header já existia; offsets `off+0x04/0x08`, fetch constants e untiling ficam para o executor M3, validados contra arquivo real do dono |
| Recorte capa aberta u0=0,52667 | **Incorporado agora** | `isOpenCover()` + `openCoverFrontU0()`, testados |
| Fundo DXT1 fast-path sem perda (~5 ms) | **Roadmap** | Vale quando o executor importar BK 1280x720; manter blocos, só untiling |
| Texturas de endereço físico fixo, zero free na navegação | **Incorporado agora** | `TextureSlots` (fundo/big/capas, LRU, geração) + `IPlatform::updateTexture()` (upload+invalidate no mesmo slot), testados |
| Worker único persistente de wallpaper, descarta intermediários | **Incorporado (modelo)** | `LatestRequest` (só o último vale, conta descartados), testado; thread persistente na platform é o passo seguinte |
| Zero opendir/readdir no loop de render | **Adotado como regra** | Navegação só lê cache local/caminho direto; varredura fica na importação/scanner fora do frame |
| Sem SMC bloqueante no loop (temperatura/rede) | **Adotado como regra** | Monitoramento do Console entra fora do render, com cache e intervalo |
| OTA GitHub + backup default.bak | **Já temos** | Módulo OTA com SHA-256, backup e rollback; falta ligar BearSSL |
| Winchester/BadUpdate: memória física rigorosa | **Adotado como regra** | Sem realocação brusca de página GPU em runtime; slots fixos são a consequência prática |
| `-mcpu=cell -O2 -Werror` | **Descartar por ora** | Toolchain xsdk já compila e avisa; Werror só depois de limpar warnings herdados, sem quebrar build do dono |
| Selawik como fonte | **Descartar** | Fonte é asset da Microsoft; seguimos com fontes abertas no nosso `.bin` |
| Visual/layout exato do Metro720 | **Descartar** | Visual rejeitado pelo dono em 16/12; a régua continua Series360/Series |

## O que entrou nesta etapa (código)

- `src/render/texture_slots.*` — pool fixo fundo 1280x720, capa
  grande 448x608, capas 224x320 com LRU; `LatestRequest` do worker.
- `IPlatform::updateTexture()` + implementação xsdk — reuso de
  textura sem create/free durante a navegação.
- `src/data/aurora_import.*` — raízes GameData, caminhos GC/BK,
  cache local dual-res, anti-placeholder, capa aberta, prioridade
  de fonte e plano de importação (só o que falta).
- `platformForContentType()` — faixa pela categoria real do título.
- Testes portáveis cobrindo os quatro itens; `check_sizes` ok.

## Roadmap que sai daqui

1. Executor de importação Aurora fora do render (RXEA untiling,
   dual-res, toast de progresso, ação na gaveta Back).
2. Gaveta Back com as ações que já existem; SMC/reiniciar/desligar
   só com prova e confirmação.
3. Barra superior com perfil real + cards inferiores com
   Arquivos/Console de verdade.
4. Faixas retro por sistema + PNG do dono como fallback.
5. Capa real no tile com `COVER_CROP=0` e degradê inferior do hero.
