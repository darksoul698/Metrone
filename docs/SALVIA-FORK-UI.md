# Modificar a interface do próprio Salvia: viabilidade

Pedido do dono em 2026-12-19: em vez de recriar um config externo,
modificar a interface do Salvia — botões modernos, busca libretro de
capas/metadados, tela de detalhes. Pesquisa somente leitura no repo
público `danibiker/Salvia`; nenhum código copiado para o Metrone.

## Veredito em uma frase

**É possível, mas não é um tema: é um fork com build Windows/XDK e
recompilação de todos os cores.** O frontend não é um menu separado
que dá para trocar sozinho — ele está embutido em cada `.xex` de
core. Vale a pena só se o objetivo for "o Salvia vira nosso frontend
retro com cara de Series"; para configurar e enriquecer, o config
externo continua mais barato. O caminho inteligente é híbrido e em
fases, com o primeiro passo sendo compilar o Salvia **sem
modificação** e rodar — se isso não fechar, o resto nem começa.

## 1. Arquitetura: onde a UI mora

Confirmado no `COMPILING.md` do repo, com as palavras do autor:
"Due to the architecture of xbox 360 each core can't be compiled into
a dynamic library and loaded in runtime, so each .xex file integrates
the frontend and each core code."

- **Não há launcher separado.** O pacote é ~35–40 `.xex`, um por
  core (`Snes9x.xex`, `Genesis-Plus-GX.xex`, `pcsxr-360.xex`...),
  cada um com o frontend inteiro linkado dentro. O `default.xex` é
  só mais uma configuração de build (`Release_default` na lista do
  `rebuildAllXbox.bat`), não um menu que chama os outros: abrir
  qualquer core abre o frontend naquele sistema, e trocar de sistema
  relança outro `.xex` com launch data (ver
  `docs/SALVIA-XEX-POR-ROM.md`).
- **Consequência direta:** mudar botão, cor, layout ou busca no
  código da UI exige **relinkar todos os cores** para a mudança
  aparecer em todos. Mudar só o `default.xex` moderniza a porta de
  entrada e deixa o menu feio intacto dentro de cada jogo
  (SELECT+Y) e ao sair para a seleção.
- **UI é código nosso conhecido:** `src/uiobjects/`
  (`listmenu`, `image`, `textarea`, `object`, `tilemap`),
  `src/menus/` (`gamemenu`, `gestormenus`, `menuassetloader`),
  desenho SDL 1.2 (`libSDLx360`, `SDL_gfxPrimitives`,
  `SDL_rotozoom`, `SDL_image`, `SDL_ttf360`) sobre superfícies —
  immediate mode em software, sem GPU/shader na UI. Fonte Arimo
  embutida no binário (`src/font/Arimo_Regular.ttf.h`), cores em
  constantes (`Constant::colors`), sem sistema de tema: `assets/`
  no repo só tem `extra/`, `i18n/` e `shaders/`; fundo/música por
  sistema são arquivos da instalação, não do repo.
- **Rede já existe dentro dele:** `src/http/` com curl + wolfSSL
  (`libs/`), scraper ScreenScraper (`scrapper.cpp`), cheats da
  libretro-database, GameFAQs, RetroAchievements e fila de download
  segura (`safedownloadqueue.h`). Ou seja: HTTPS no console, dentro
  do Salvia, já está resolvido — o que falta para a busca libretro
  é cliente novo, não infraestrutura.

## 2. Build: o gargalo real

Requisitos oficiais (`COMPILING.md`): **Visual Studio 2010 SP1 +
Xbox 360 Extensions 2.0.21256.0** (o XDK). Ordem de build em três
etapas com `.bat`: `libs/rebuildAllXbox.bat` (SDL, curl, wolfSSL,
zlib, rcheevos...), `libretro/rebuildAll.bat` (cada core vira
biblioteca estática, ~35 soluções VS2010), `rebuildAllXbox.bat`
(linka frontend+core em cada `.xex`, 35 configurações
`Release_*` no mesmo `Salvia.vcxproj`, plataforma "Xbox 360").

- **No nosso ambiente Linux/xsdk: não compila.** O projeto é
  `.sln`/`.vcxproj` MSBuild com plataforma Xbox 360 do XDK, SDL
  portado para XDK e cores com projetos VS2010. Portar isso para
  xsdk seria reescrever a camada de plataforma do frontend e de
  cada core — maior que o próprio fork de UI. Descartado.
- **No Windows do dono: compila, se o XDK estiver lá.** O dono já
  teve XDK de projeto paralelo rodando (Metro720). Com VS2010 SP1 +
  XDK 21256 instalados, o build é os três `.bat` em sequência.
  Sem XDK instalado, instalar/licenciar é o primeiro custo — e é
  decisão dele, não nossa.
- **Tempo de build (estimativa honesta, não medida):** libs uma vez;
  cores uma vez (só relinkam quando o frontend muda — a biblioteca
  do core não recompila se só a UI mudar); relink de ~35
  configurações a cada mudança de UI. Na prática: iterar UI =
  compilar 1 configuração (ex. `Release_default` ou
  `Release_Snes9x`), testar no console, e só no fim rodar o
  `rebuildAllXbox.bat` inteiro. Build completo do zero é coisa de
  dezenas de minutos a horas em máquina comum, com os cores grandes
  (MAME, FBNeo, ScummVM, PCSX) dominando.
- **Iteração visual é lenta por natureza:** sem emulador com GPU
  aqui, cada ajuste de botão é build → copiar `.xex` → console →
  foto. A versão Windows do Salvia (mesmo código, `rebuildAllWin.bat`)
  ajuda a iterar layout no PC antes de ir ao console — é o atalho
  de desenvolvimento óbvio.

## 3. O que dá para fazer, item a item

### Botões modernos / visual Series

- **Sem recompilar (fase 1):** fundo e música por sistema,
  idioma, e o que o `salvia.cfg` expõe. Disfarça, não redesenha.
  Ícone, cor de foco e layout continuam os dele.
- **Com fork:** trocar `Constant::colors`, fonte embutida, e o
  desenho do `listmenu` (retângulo de seleção translúcido hoje)
  por cartões com canto arredondado, foco animado e ícones —
  SDL_gfx já tem primitivas (rounded box, etc.) e `SDL_image`
  carrega PNG, então ícone Fluent nosso entra como PNG em
  `assets/` lido em runtime, sem embutir. Limite: desenho em
  software SDL 1.2 a 720p/1080p — blur, sombra suave e animação
  rica custam CPU; visual limpo e chapado estilo Series é viável,
  vidro fosco não.
- **Tela de detalhes por jogo:** é tela nova em `src/menus/`
  reusando `image`/`textarea`/`listmenu` — capa grande, sinopse,
  metadados e ações (jogar, opções, buscar arte). É a peça que
  mais aproxima do Series e a que mais código novo pede.

### Busca libretro (capas/metadados)

- **Já existe scraper ScreenScraper** com conta do usuário e
  credencial de dev embutida (`dev_credentials.h` — num fork,
  isso vira problema: credencial de dev de terceiro não se
  redistribui; usar a nossa ou a do dono).
- **libretro-thumbnails/database como fonte nova:** cliente HTTP
  simples sobre o curl que já está lá; URL estática por sistema +
  nome No-Intro para capa/snap/title, DAT para metadados.
  Identificação pelo conteúdo (CRC/header, nosso desenho em
  `docs/SALVIA-CONFIG-XEX.md`) entra como casamento antes da
  busca — nome de arquivo continua sendo só dica.
- **Cache offline continua valendo:** baixar no console com fila e
  rate limit, gravar ao lado da ROM/no `data/`; biblioteca grande
  pede lote com aprovação, igual ao enriquecedor do PC. A busca
  dentro do Salvia não elimina o enriquecedor — ela o complementa
  para o jogo avulso sem capa.

## 4. Licença e estratégia de fork

- Salvia é **AGPL-3.0**: modificar e distribuir binário obriga
  publicar o fonte correspondente, sob AGPL, com crédito. Uso só
  no console do dono, sem distribuir, não dispara a obrigação na
  prática — mas "Salvia Metrone" para a comunidade, sim.
- **Compatibilidade com cores oficiais:** como frontend e core são
  um binário só, não existe "UI nova + cores oficiais antigos" no
  mesmo `.xex`. O que dá: pasta mista, alguns cores do fork e
  outros oficiais, todos lendo o mesmo `salvia.cfg`/`.opt`/`data/`
  — saves e config sobrevivem à troca, desde que não mudemos
  formato. Regra do fork: **não quebrar formato de arquivo**;
  UI nova, dados iguais.
- **Upstream primeiro:** o autor mantém o projeto ativo e o
  desenho dele já aceita fundo/música por sistema. Propor tema/
  cores configuráveis e busca libretro como PR é o caminho que
  elimina manutenção de fork; fork próprio só se o upstream não
  quiser a direção visual. Mesmo recusado, o PR vira o patch
  mínimo que mantemos.
- **Nome:** fork distribuído não deve se passar pelo original;
  "Salvia Metrone" (ou nome próprio) com crédito ao danibiker e
  link do fonte, como a AGPL pede.

## 5. Plano em fases, com custo honesto

| Fase | O que é | Custo | Prova |
|---|---|---|---|
| 0 | Compilar Salvia **sem modificação** no Windows/XDK do dono (1 core + default) e rodar no console | instalar/conferir VS2010+XDK; build de libs+cores 1× | `.xex` nosso abre, jogo roda, save nasce |
| 1 | Tema sem recompilar: fundos/música por sistema, config | horas, só assets | foto da tela inicial nova |
| 2 | Fork só do visual: cores, fonte, listmenu moderno, ícones PNG; iterar na versão Windows, validar 1 core no console | dias de código SDL; relink de 1 config por iteração | mesmo jogo, menu novo, SELECT+Y novo |
| 3 | Tela de detalhes + busca libretro (thumbnails/DAT) com cache e fila | dias; cliente HTTP novo sobre curl existente | jogo sem capa ganha capa pelo console |
| 4 | Release do fork: relink dos ~35 cores, fonte publicado AGPL, pacote | build completo + teste por sistema | pasta inteira substituindo a oficial sem perder save/config |

Só o console prova: desempenho do desenho SDL com a UI nova,
tempo de relink real na máquina do dono, comportamento do
SELECT+Y com o jogo rodando e se o XDK dele compila o projeto
como está (dependência faltando é o risco da fase 0).

## 6. Veredito: fork vs config externo

- **Para configurar e enriquecer: config externo ganha.** Já está
  prototipado, roda com xsdk no nosso ambiente, não depende de
  XDK, não recompila 35 cores a cada ajuste e não cria obrigação
  AGPL. O menu feio continua existindo, mas o dono quase nunca
  abre ele.
- **Para a experiência dentro do Salvia ser bonita de verdade:
  só o fork resolve.** Quem joga retro todo dia cai no menu dele
  ao sair do jogo e no SELECT+Y; nenhuma tela externa muda isso.
- **Recomendação firme:** não escolher um e matar o outro. Manter
  o config externo como ferramenta de biblioteca/configuração e
  tratar o fork como projeto paralelo com portão de entrada
  claro: **fase 0 primeiro** — compilar sem modificar e rodar.
  Se a fase 0 fechar numa tarde, a fase 2 (visual) é um projeto
  de dias com retorno alto para o dono; se a fase 0 travar em
  XDK/dependência, o fork morre ali sem ter custado o resto.
  Antes de qualquer código de UI, abrir conversa/PR com o autor
  propondo tema configurável — se ele aceitar, metade do fork
  vira contribuição e a manutenção some.

## Fontes

- Salvia: https://github.com/danibiker/Salvia (`COMPILING.md`:
  VS2010 SP1 + XDK 2.0.21256, três `.bat`, "each .xex file
  integrates the frontend and each core code"; `rebuildAllXbox.bat`:
  35 configurações `Release_*`; `src/uiobjects/`, `src/menus/`,
  `src/http/scrapper.cpp`, `src/font/fonts.cpp`)
- Licença AGPL-3.0 do repo; scraper ScreenScraper e cheats
  libretro-database já embutidos (README)
- Nosso contexto: `docs/SALVIA-XEX-POR-ROM.md` §9 (rotas de
  visual), `docs/SALVIA-CONFIG-XEX.md` (identificação por
  conteúdo, fontes de enriquecimento)

## 7. Skins personalizadas estilo Aurora (alternativa do dono)

O dono apontou a alternativa certa de comparar: no Aurora, skin
muda tudo sem recompilar a dash. Como funciona lá, e o que disso
cabe no Salvia:

### Como é no Aurora

- Skin é um pacote **`.xzp`** em `Aurora/Skins/` (ex.
  `Default.xzp`), escolhido no menu da própria dash, com
  `skin.meta` (nome/autor/descrição/data — nome duplicado esconde
  a skin) e `preview.dds` 256×144 para o seletor.
- Dentro vão **cenas XUI compiladas `.xur`** — `Aurora_Skin.xur`
  concentra quase tudo, mais cenas por tela (`Aurora_Main.xur`,
  `Aurora_FileManager.xur`, detalhes, settings...) — imagens
  `.png/.jpg/.dds`, fontes referenciadas e sons `.wav` (boot,
  fundo/BGM, navegação, notificação).
- XUI é o sistema de UI do XDK: árvore de elementos com posição,
  tamanho, cor ARGB, fonte, imagem e **animações por keyframe**
  declaradas na cena. Por isso skin de Aurora muda layout de
  verdade — posição da capa, grade, toolbar, tela de detalhes,
  ícones, cores de botão, animação de entrada — e não só cor:
  a dash é um motor que interpreta a cena; a skin é o desenho.
- Criar skin exige PC Windows: XZP Tool extrai/reempacota,
  XuiTool do XDK + extensão `AuroraElements.xml` edita a cena
  (`.xur` → `.xui` XML → exporta binário). Skin simples (fundo,
  boot, música, preview) é só trocar ~8 arquivos; skin completa
  é trabalho de designer no editor de cenas.

### O que o Salvia tem hoje (não é skin)

- **Nenhum sistema de skins/temas**: busca por `skin` no `src/`
  não encontra nada do tipo. Cores são constantes no código,
  fonte Arimo embutida no binário, layout fixo nos objetos de UI.
- O que já é substituível sem recompilar: fundo animado HLSL
  (`animBG`, shaders embutidos em `src/video/HLSLBackground.h`),
  música de fundo (`musicEnabled/musicFile/musicVolume` no
  `salvia.cfg`), idioma (`assets/i18n/`), shaders de vídeo
  (`assets/shaders/`). É personalização de fundo/som, não de
  interface: botão, lista e foco continuam os mesmos.

### Desenho de skins para o Salvia (no fork)

Não copiar o XUI (é do XDK e o Salvia desenha em SDL): copiar a
**ideia** — desenho fora do binário, em pasta editável:

```
skins/<nome>/
  skin.ini        nome, autor, descrição, versão
  preview.png     para o seletor
  cores.ini       fundo, painel, texto, foco, destaque, borda
  layout.ini      margens, altura da linha, raio do cartão,
                  tamanho da capa, posição da lista/detalhe
  fonte.ttf       opcional (senão Arimo embutida)
  icones/         PNG por ação/sistema (Fluent nosso de fábrica)
  fundo.jpg       ou fundo por sistema em fundos/<sistema>.jpg
  sons/           mover/confirmar/voltar .wav opcionais
```

- Motor: loader de skin no frontend lê `skins/` na abertura,
  seletor no menu de configuração grava `skin=<nome>` no
  `salvia.cfg`; `Constant::colors` e as medidas do `listmenu`
  passam a vir da skin com fallback para os valores atuais —
  skin quebrada cai no padrão, nunca tela preta.
- **Skin padrão moderna nossa** ("Series"): fundo escuro,
  cartões com raio e foco animado, ícones Fluent, capa grande
  no detalhe. Ela nasce como pasta, não como código: ajustar
  visual vira editar PNG/ini e copiar por FTP, sem build.
- Limite honesto vs Aurora: layout continua sendo o que o código
  desenha (lista, detalhe, overlay) — skin muda cor, medida,
  fonte, ícone, fundo e som dentro desse desenho; não inventa
  tela nova nem move elemento para onde o código não prevê.
  Tela de detalhes e busca continuam sendo código (fase 3).

### Custo comparado

| Rota | Custo inicial | Custo de mudar visual depois | Quem pode criar |
|---|---|---|---|
| Assets substituíveis hoje (fundo/música) | zero | trocar arquivo | dono, já |
| Tema fixo no fork (visual no código) | fase 2 do §5 | recompilar + relinkar ~35 cores | só nós |
| **Skin engine no fork + skin padrão** | fase 2 + loader/seletor/fallback (dias a mais) | **editar pasta, sem build** | dono e comunidade |

**Veredito:** skin engine é a forma certa de gastar o fork. O
custo extra sobre o tema fixo é pequeno (loader de ini/PNG que o
SDL_image já carrega, seletor, fallback) e o retorno é o modelo
Aurora inteiro: visual evolui sem recompilar, comunidade cria
skin sem tocar em código, e upstream tem motivo para aceitar —
"suporte a skins" é feature, não gosto pessoal. Entra na
**fase 2**, junto do visual novo, já nascendo como skin padrão
em pasta; busca/detalhes seguem na fase 3. Sem fork, skin não
existe: hoje só fundo e música são trocáveis.

## 8. Downloads e gerador de .xex dentro do menu (pedido do dono)

O dono completou o desenho: no Salvia modificado entram também
os **downloads** — capas, descrições e patches de tradução via
libretro, **nunca ROM** — e o **gerador de .xex por ROM dentro do
próprio menu**. Onde cada função mora e quanto custa:

### Rede: reaproveitar a pilha dele, não a nossa

O Salvia já baixa hoje: cheats da libretro-database, BIOS/SBI,
arte/descrição do ScreenScraper, guias do GameFAQs e badges do
RetroAchievements — tudo sobre **curl + wolfSSL** linkados em cada
core (`libs/`), com fila de download segura
(`src/http/safedownloadqueue.h`). Dentro do fork, portanto,
**não entra BearSSL nosso**: a busca libretro é um cliente novo
sobre a pilha que já funciona no console dele. BearSSL+sockets
continua sendo o caminho do Metrone/OTA, onde não há pilha
pronta. Cuidados herdados: credencial de dev do ScreenScraper
embutida (`dev_credentials.h`) não se redistribui num fork —
trocar pela nossa ou pela conta do dono; rate limit e cache
valem igual (biblioteca grande = lote lento, não rajada).

### Downloads: o que entra, de onde, com aprovação

| Item | Fonte | Casamento | Grava onde |
|---|---|---|---|
| Capa/snap/title | libretro-thumbnails (URL estática) | nome No-Intro via identificação por conteúdo | arte ao lado da ROM / cache do Salvia |
| Descrição/metadados | libretro-database (DAT + `metadat/`) | CRC/serial | banco/cache local da biblioteca |
| Patch de tradução | catálogo local + fonte do grupo (romhacking etc.) | **CRC obrigatório**, selo PT-BR | pasta de patch do core (FBNeo) ou cópia local aprovada |
| Cheats/BIOS/arte SS | já existe no Salvia | — | onde já grava hoje |

Fluxo no menu: jogo em foco → "Buscar capa/descrição/tradução"
(item avulso) ou tela de biblioteca → "Enriquecer" (lote). Toda
gravação passa por **fila de aprovação** — mostra o que achou,
de onde veio e o que vai gravar; nada sobrescreve arte/patch
existente sem o dono confirmar, igual ao enriquecedor do PC
(`docs/SALVIA-CONFIG-XEX.md`). Identificação pelo conteúdo
(header+CRC) é pré-requisito do casamento, não enfeite: capa e
tradução erradas são piores que nenhuma.

### Gerador de .xex por ROM no menu

- **Onde mora:** no frontend, logo em **todos os cores** — o
  menu de qualquer sistema ganha "Gerar executável" no jogo em
  foco e "Gerar para a biblioteca" na tela de lista. Não é
  função do `default.xex` sozinho; como o frontend é o mesmo
  código linkado em cada core, implementa uma vez e relinka tudo
  (o custo já contado no §2).
- **Como gera:** mesmo formato do nosso gerador atual — pasta
  `Retro/<Sistema>/<Nome do jogo>/` com `default.xex` (stub
  nosso, template embutido como recurso do fork ou arquivo ao
  lado em `assets/`), `rom.txt` com runner/ROM/opções do Modal Y
  e **TitleID único remendado no console** com digest
  recalculado (já provado no Salvia Config, ação X).
  Idempotente: não sobrescreve `rom.txt` editado, TitleID gravado
  não muda ao regenerar, fila com aprovação no lote.
- **Licença:** o stub é código nosso (xsdk), não do Salvia;
  embutir o binário dele como recurso num fork AGPL exige
  publicar também a fonte do stub — que já é pública no repo do
  Metrone. Sem mistura de código: o fork só copia o arquivo.
- **Retorno ao gerar:** gerar não lança nada; o atalho gerado
  abre solto em qualquer dash pelo contrato `autoboot.ini` +
  launch data já fechado (`docs/RETRO.md`).

### Ordem de fases revisada (skin, busca, downloads, gerador)

| Fase | Entrega | Custo extra |
|---|---|---|
| 0 | Compilar sem modificação e rodar | portão: XDK no Windows do dono |
| 1 | Tema sem recompilar (fundo/música) | horas, só assets |
| 2 | **Skin engine + skin padrão moderna** (cores/layout/fonte/ícones em pasta) | dias; loader+seletor+fallback |
| 3 | Tela de detalhes + **busca/downloads libretro** (capa/descrição/tradução, fila de aprovação) | dias; cliente novo sobre curl/wolfSSL dele |
| 4 | **Gerador de .xex no menu** (avulso + lote, TitleID no console) | dias; reusa formato/stub já prontos |
| 5 | Release do fork: relink ~35 cores, fonte AGPL publicado | build completo + teste por sistema |

Custo de manutenção que fica: a cada atualização do Salvia,
merge do fork (skin engine + busca + gerador são arquivos
novos/pontos de toque pequenos — desenhar para encostar pouco no
código dele) e relink de todos os cores. Se upstream aceitar
skins e busca libretro como PR, esse custo some e o fork vira
contribuição; gerador de atalho é o item mais "nosso" e o menos
provável de entrar upstream — ele pode viver só no fork ou
continuar no config externo, sem prejuízo.
