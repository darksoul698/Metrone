# Um .xex por ROM, com Salvia de backend (pesquisa + desenho)

Pedido do dono em 2026-12-19: cada ROM vira um título lançável
próprio — aparece em Aurora/Series360/Metrone como jogo, com nome e
capa próprios — e ao abrir, entrega a ROM ao Salvia/core certo.
Isto é pesquisa e desenho; o gerador ainda não foi implementado.

## Veredito em uma frase

**Viável e mais simples do que parecia**: o Salvia já aceita ser
lançado direto num jogo via *launch data* — é o mecanismo que ele
mesmo usa para trocar de core. Um stub nosso mínimo lê um `rom.txt`
ao lado, chama `xsdk_launch(core.xex, caminho_da_rom)` e some. Não
precisa de argv, arquivo de comando global, nem código do Salvia.

## 1. Como o Salvia lança conteúdo (confirmado no código público)

Fonte: repo `danibiker/Salvia` (AGPL-3.0), README e `src/` lidos em
2026-12-19. Nada foi copiado; só o comportamento foi observado.

- **Cada core é um `.xex` próprio** com o frontend embutido
  (`Nestopia.xex`, `Snes9x.xex` etc. lado a lado na pasta do
  Salvia). Não existe um `salvia.xex` único: abrir qualquer core
  abre o frontend naquele sistema, e de dentro dá para trocar de
  emulador. O pacote de release é a pasta com todos os cores,
  `assets/`, `system/` (BIOS), `data/` (saves/states/cheats) e
  `salvia.cfg`.
- **ROMs** ficam em `usb:\roms\<sistema>\` ou `game:\roms\<sistema>\`
  (configurável em `salvia.cfg`, chave `roms_path`; `usb:` detecta
  a porta, `Hdd:` para disco interno). Uma pasta por sistema, com
  as extensões de cada core documentadas no README.
- **Lançamento direto existe e é oficial no código**: ao abrir, o
  Salvia lê a launch data do título (`XGetLaunchData`); se houver
  uma string, trata como caminho da ROM e carrega o jogo direto,
  sem passar pelo menu (`loadGameAtStart`). No Windows o
  equivalente é `argv[1]`.
- **É assim que ele troca de core**: quando o jogo escolhido é de
  outro sistema, o frontend faz `XSetLaunchData(caminho_da_rom)` +
  `XLaunchNewImage(core_certo.xex)`. Ou seja, o contrato público
  de fato é: *lançar o `.xex` do core com launch data = caminho
  completo da ROM, string terminada em zero*.
- **Saves/states/cheats são por core + nome da ROM**, não por
  título: `data/saves/<core>/<nome>.srm`,
  `data/states/<core>/<nome>.<ext>`, `data/cheats/<core>/<nome>.cht`
  (o nome é o arquivo da ROM sem extensão). Opções de core por
  jogo: `<jogo>.opt` ao lado da ROM. RetroAchievements identifica
  o jogo pelo conteúdo/hash da ROM, como em qualquer frontend
  libretro — TitleID do stub não interfere.
- **Sair do jogo** (SELECT+START) volta para a tela de seleção do
  Salvia, não para a dash. Sair do Salvia cai onde o DashLaunch
  mandar (a dash padrão). Isso importa para o retorno, ver §5.
- Mouse/lightgun exigem plugin DashLaunch (`hidmouse.xex`) e
  kernel 17559 — ortogonal ao stub, mas o plugin precisa estar no
  `launch.ini` para valer também no lançamento direto.

### O que depende da "solução" que o dono traria

Em 2026-12-16 o dono disse que o Salvia "tem uma solução" de
lançamento que ele recuperaria. Publicamente, a solução é a launch
data descrita acima — não há arquivo de comando nem handoff JSON no
Salvia oficial. (Um projeto de terceiros, 360Central, anuncia um
`salvia_handoff.json`, mas isso é convenção dele, não do Salvia;
não adotar sem prova.) Se a solução do dono for outra — build
modificada, plugin, atalho pronto — ela substitui o §2 sem mudar o
resto do desenho: stub, pastas, TitleID e gerador continuam iguais,
só muda como o caminho da ROM é entregue.

## 2. O stub .xex por ROM

Executável mínimo nosso, compilado com xsdk (mesma toolchain do
Metrone), sem GPU, sem fonte, sem asset: abre, lê a config, lança,
morre. O xsdk já expõe exatamente a peça necessária:
`xsdk_launch(path, data, size)` com launch data de até 1020 bytes —
caminho de ROM cabe com folga.

Fluxo do stub:

1. Lê `game:\rom.txt` (ao lado do próprio `default.xex`).
2. Monta/valida: caminho do core e caminho da ROM existem?
3. `xsdk_launch(core, rom, strlen(rom)+1)`.
4. Se algo falhar, grava `stub.log` ao lado com o motivo e volta
   para a dash (nunca tela preta muda).

Formato do `rom.txt` (legível, editável por FTP, mesmo espírito do
estado `.txt` do Metrone):

```
nome=Super Mario World
sistema=snes
core=Hdd1:\Apps\Salvia360\Snes9x.xex
rom=Usb0:\roms\snes\Super Mario World (USA).sfc
```

### Três variantes comparadas

| | (a) Stub genérico + `rom.txt` | (b) Caminho embutido no .xex | (c) Contêiner GOD/Content |
|---|---|---|---|
| Como gera | copia o mesmo `default.xex`, escreve o txt | ferramenta remenda string no binário ou recompila | empacota STFS com TitleID, nome e ícone |
| Tamanho por jogo | stub (dezenas de KB) + txt | igual | contêiner pequeno, mas estrutura Content inteira |
| Atualizar stub | trocar um arquivo em todas as pastas (script) | regenerar todos | reempacotar todos |
| Mover ROM/core de lugar | editar txt | regenerar | regenerar |
| Nome na dash | nome da pasta (Aurora/Series360/Metrone) | idem | nome dentro do contêiner (dash original também vê) |
| Capa | arquivo ao lado / cache da dash por TitleID | idem | ícone 64×64 no contêiner; capa continua da dash |
| Risco | baixo | remendo em binário assinado/criptografado do XEX2 é frágil | gerar STFS válido sem SDK oficial é o caminho mais trabalhoso |

**Recomendação: (a).** É o único em que atualizar, corrigir caminho
e auditar são triviais, e o `rom.txt` legível combina com o resto
do Metrone. (c) só vale se um dia quisermos os jogos na dash
original da Microsoft — aí o caminho conhecido é atalho estilo
Shortcut360/QuickBoot apontando para o stub, não GOD do jogo.

### Como cada dash enxerga

- **Aurora**: varre pastas com `default.xex` nos scan paths; nome
  inicial vem da pasta, arte vem do cache `Data\GameData\<TitleID>_…`
  ou do XboxUnity pelo TitleID. Sem TitleID próprio (homebrew sem
  execution ID), todos os stubs colidem no mesmo balde de arte —
  por isso o TitleID por ROM do §3 importa mesmo na variante (a).
- **Series360**: idem, pasta + `capas\<TitleID>.bin` /
  `fundos\<TitleID>.bin` no cache dele.
- **Metrone**: nós controlamos — lê `rom.txt` e capa ao lado
  (`capa.png`/`fundo.png` na pasta do jogo) e trata como título
  nativo, com recentes/tempo/favoritos do nosso estado.
- **XeXMenu**: só lista arquivo; funciona, sem nome bonito.
- **Recentes/tempo**: cada dash conta pelo caminho/TitleID que ela
  lançou; o stub sendo o título lançado, o tempo conta para o
  jogo certo em Aurora/Series360/Metrone. Dentro do Salvia, quem
  manda é nome da ROM + core (saves não mudam).

## 3. TitleID por ROM

Sem TitleID próprio, Aurora/Series360 não distinguem capa, fundo,
recentes nem tempo entre 500 stubs idênticos. Com TitleID único por
jogo, cada um vira cidadão de primeira classe.

- **Onde mora**: no header de execução do XEX2 (execution ID) —
  homebrew normalmente não tem; o gerador precisa gravar um. Se a
  toolchain xsdk não expuser isso, o gerador remenda o header do
  stub copiado (campo conhecido, sem tocar no código) — validar no
  teste mínimo. Alternativa fraca: aceitar colisão no Aurora e
  depender só do Metrone; não recomendado.
- **Como gerar**: hash determinístico de `sistema + nome limpo da
  ROM` (ex.: FNV-1a 32 bits) dentro de uma faixa improvável de
  colidir com jogo retail/XBLA — homebrew costuma usar prefixos
  como `FFFFxxxx`. Proposta: `0xFFFF` + 16 bits do hash é pouco
  (65 mil, colisão real com centenas de jogos); melhor faixa
  própria de 32 bits com prefixo fixo de 8–12 bits e o resto do
  hash, com tabela de colisão no gerador: se dois jogos caírem no
  mesmo ID, o gerador detecta e desloca deterministicamente,
  gravando o ID final no `rom.txt` (`titleid=`) para nunca mudar
  depois. ID estável = capa/recentes/save da dash não quebram ao
  regenerar.
- **Saves/conquistas**: não são afetados — Salvia guarda por
  core+nome da ROM, RetroAchievements por hash do conteúdo.
  TitleID aqui é só identidade visual/organizacional nas dashes.
  (Save de perfil do Xbox, se um dia o stub criar, aí sim seria
  por TitleID — não criar.)
- **Multidisco/playlist**: um stub por jogo, ROM = `.m3u` quando
  houver; o Salvia troca de disco pelo menu dele. Disco 2 não
  ganha stub próprio. `.cue`+`.bin`: stub aponta para o `.cue`.

## 4. Ferramenta geradora

Dois lugares, um formato só:

- **No PC (principal)**: script nosso (Python, em `tools/` do
  Metrone) que varre a árvore de ROMs no formato do Salvia
  (`roms/<sistema>/`), e para cada jogo gera
  `Retro/<Sistema>/<Nome do jogo>/default.xex` (stub) +
  `rom.txt` + `capa.png`/`fundo.png` se houver arte local
  (libretro-thumbnails ou pasta de capas do dono). Idempotente:
  rodar de novo só cria o que falta e atualiza o que mudou; nunca
  apaga pasta de jogo sem confirmação; `--dry-run` lista o plano.
  Nenhuma ROM é copiada — o stub aponta para onde ela já está.
- **No console (depois)**: função do Metrone "gerar atalhos retro"
  fazendo o mesmo com as pastas que ele já varre, para quem não
  quer PC no meio. Mesmo `rom.txt`, mesmo stub embutido como
  recurso do Metrone para copiar.

Mapa sistema→core sai da estrutura do Salvia (pasta decide o
sistema, como no nosso `docs/RETRO.md`), com tabela configurável
para core alternativo (ex.: Snes9x2010.xex em vez de Snes9x.xex). Nome
limpo da ROM vira nome da pasta, com a limpeza que o Metrone já
faz (`(USA) [!]` fora, `(Disc 1)` mantido só se não houver .m3u).

## 5. Riscos e limites

- **Licença**: Salvia é AGPL-3.0. O stub é código nosso que só
  lança outro executável e passa um caminho — sem embutir, linkar
  ou copiar código dele. Não redistribuir o Salvia junto; o dono
  instala o Salvia dele, o gerador só aponta para ele.
- **Caminho absoluto**: `rom.txt` guarda caminho completo
  (`Usb0:`/`Hdd1:`). Trocar a ROM de USB quebra o atalho até
  regenerar/editar. Mitigação: gerador rápido de rodar de novo e
  stub com log claro quando o caminho some. Caminho relativo ao
  stub só funciona se ROM morar junto do atalho — opção futura
  `rom=@relativo`, não padrão.
- **Retorno**: sair do jogo cai no menu do Salvia; sair do Salvia
  cai na dash padrão do DashLaunch. Se o Metrone for a dash
  padrão, o ciclo fecha; se o dono lançou pelo Aurora, volta para
  o Metrone, não para o Aurora. Aceitar e documentar; não há
  "voltar para quem chamou" no 360 sem plugin.
- **Varredura das dashes**: centenas de pastas com `default.xex`
  pesam no scan do Aurora/Series360 (é o mesmo custo de uma
  biblioteca grande de jogos 360). Manter atalhos numa árvore
  separada (`Retro/`) para ligar/desligar o scan path, e não
  misturar com `Games/`.
- **Stub idêntico, TitleID remendado**: se o remendo de header
  invalidar assinatura/checagem em algum caminho (DashLaunch
  costuma ignorar), o teste mínimo descobre antes de gerar 500.
- **Core errado/ausente**: stub valida existência e loga; core que
  não reconhece a ROM abre o frontend e mostra erro dele — não é
  tela preta nossa.
- **Plugin de mouse** e outros plugins DashLaunch continuam
  valendo, pois o título final é o core do Salvia.

## 6. Teste mínimo no console (antes de gerar a biblioteca)

1. Instalar Salvia numa pasta conhecida (ex.: `Usb0:\Salvia\`) e
   uma ROM de teste em `Usb0:\roms\snes\`.
2. Criar à mão `Retro\SNES\<Jogo>\` com stub + `rom.txt`
   apontando core e ROM.
3. Lançar pelo **XeXMenu** (prova stub+launch data), pelo
   **Aurora** com scan path em `Retro\` (prova nome/capa/TitleID)
   e pelo **Metrone** (prova nosso caminho).
4. Conferir: jogo abre direto sem menu do Salvia; save `.srm`
   nasce em `data/saves/<core>/`; SELECT+START volta ao menu do
   Salvia; sair do Salvia cai na dash padrão; `stub.log` limpo.
5. Repetir com TitleID remendado e capa ao lado; conferir arte
   separada no Aurora para dois jogos diferentes.

Se o passo 3 falhar na launch data, o plano B é o arquivo de
comando que o dono traria da solução dele — o resto do desenho não
muda.

## Fontes

- Salvia: https://github.com/danibiker/Salvia (README: cores,
  pastas de ROM, hotkeys, saves/cheats; `src/so/launcher.cpp` e
  `src/salvia.cpp`: launch data como caminho da ROM)
- Release v1.1.2: https://github.com/danibiker/Salvia/releases/tag/v1.1.2
- Aurora scan paths/arte por TitleID:
  https://github.com/VEXN0IR/Olympus360 e
  https://www.cloudspress.com/how-to-add-games-to-aurora-xbox-360/
- Atalhos na dash original (Shortcut360):
  https://consolemods.org/wiki/Xbox_360:Shortcut360
- xsdk local: `include/xsdk/xam.h` (`xsdk_launch`, launch data
  até 1020 bytes)
- Nosso desenho anterior: `docs/RETRO.md` (scanner, sistemas,
  capas) — o stub por ROM complementa, não substitui: Metrone
  continua podendo lançar direto sem atalho.

## 7. IPS, melhoria de som e opções por jogo (mapeado 2026-12-19)

Lido no código público atual do Salvia (`src/io/cfgloader.cpp`,
`src/menus/gestormenus.cpp`, `src/io/hotkeys.cpp`) e na doc do
FBNeo libretro. Nada copiado.

- **IPS é do core FBNeo, não do frontend**: patches em
  `system/fbneo/ips/<driver>/*.ips` (+ `.dat`), viram core options
  na categoria `ips`; ativar no menu e reiniciar o jogo aplica em
  runtime, **sem alterar a ROM**. Não há downloader de IPS no
  Salvia (download automático existe para cheats `.cht`, BIOS/SBI
  e arte do scraper). Fora do FBNeo, softpatch IPS/BPS/UPS genérico
  não existe no frontend — tradução de SNES/NES continua exigindo
  ROM já patcheada ou suporte do próprio core.
- **Opções do core por jogo**: `<jogo>.opt` ao lado da ROM,
  formato `chave=indice` (índice na lista de valores do core, com
  comentário `#valor1 | valor2` acima). Camadas na carga: defaults
  do core → `config/core_<core>.opt` (geral do core) → `<jogo>.opt`
  (sobrescreve). Lido **antes** de `retro_load_game`, a cada
  lançamento — editar externamente com o Salvia fechado é seguro e
  vale no próximo boot do jogo. É aqui que mora "melhoria de som"
  quando ela é opção do core (interpolação, sample rate etc.).
- **Som do frontend**: menu Áudio (SELECT+Y) com MIDI/SoundFont
  `.sf2`, Roland MT-32/CM-32L e SC-55 emulados, volumes — chaves
  `midiEnabled/midiSoundfont/midiVolume/midiModule/music*` no
  `salvia.cfg` (global, `chave=valor`, bool `yes/no`). Filtro/
  shader, escala, sync e RetroAchievements (`enableAchievements`,
  `hardcoreRA`, usuário/senha) também são globais no `salvia.cfg`,
  lido na abertura do core e regravado pelo menu "salvar config" —
  **não editar com o Salvia aberto**, ele sobrescreve ao salvar.
- **rom.txt ganhou** `titleid=`, `ips=`, `som=`, `filtro=`,
  `opcoes=` como metadados: o stub ignora, o Metrone usa para
  mostrar e, na tela de configuração, editar os arquivos certos
  (`.opt` do jogo / `salvia.cfg`) sem inventar formato novo.

## 8. Atalho de configuração dentro do jogo

Documentado e confirmado no código: **SELECT + Y** abre o overlay
de opções com o jogo rodando (SELECT é o modificador; SELECT+START
sai para a seleção, SELECT+B troca shader, SELECT+A proporção,
SELECT+L/R savestate). O menu contém: Vídeo, Áudio, Emulação
(sync, fast-forward, discos, overrides), Input (mapeamento,
hotkeys, rapid-fire), **Core Options** (inclui categoria IPS do
FBNeo; salvar geral ou **por jogo** grava o `<jogo>.opt`), Cheats
(com download), Savestates, Scraper, RetroAchievements, Guias,
Atualizações e Salvar config (`salvia.cfg`). Como o stub lança o
core do Salvia, o atalho continua funcionando igual — e o que for
salvo por jogo cai no mesmo `<jogo>.opt` que o Metrone editaria.

## 9. Visual da configuração do Salvia: rotas e veredito

O dono acha o menu "muito mas muito feio". Comparação firme:

1. **Tema/skin nativo: quase não existe.** Cores são constantes no
   código (`Constant::colors`), fonte Arimo embutida no binário,
   layout fixo. Configurável de verdade: imagem de fundo por
   sistema (`assets/<sistema>/background.jpg`), animação do fundo
   (`animBG`), música de fundo por sistema, idioma e suavização
   de fonte. Dá para disfarçar, não para redesenhar.
2. **Fork com UI refeita: caro e permanente.** Frontend+core são
   um `.xex` só por sistema: mudar a UI significa recompilar
   **todos os cores** a cada atualização do Salvia, manter merge
   com upstream ativo e, pela AGPL-3.0, publicar o fonte do fork.
   Só vale se um dia o Metrone virar frontend libretro próprio.
3. **Tela bonita no Metrone editando os arquivos dele:
   recomendado.** As opções moram em texto simples e são relidas
   a cada lançamento (`.opt` por jogo/core) ou na abertura
   (`salvia.cfg`). O Metrone ganha uma tela de configuração por
   jogo no nosso visual (filtro, som/MIDI, core options conhecidas,
   IPS do FBNeo, conquistas) que escreve nesses arquivos; o dono
   quase nunca abre o menu feio — só cai nele ao sair do jogo
   (SELECT+START) ou se quiser o SELECT+Y. Custo: mapear chaves e
   índices por core (o `.opt` guarda índice, não valor — a tela
   precisa da lista de valores, que o próprio arquivo comenta).
4. **Overlay/plugin por cima: inviável na prática.** Plugin
   DashLaunch desenhar UI sobre outro título exigiria hook de
   GPU/input frágil e preso a kernel; o SELECT+Y já é o overlay
   dele. Descartado.

Desenho da rota 3 (não implementado): no foco de um jogo retro,
botão de opções abre a tela do Metrone; ela lê `rom.txt` +
`<jogo>.opt` + `config/core_<core>.opt` + `salvia.cfg`, mostra o
efetivo por camada e grava só a camada escolhida (jogo/core/
global), com backup `.bak` e escrita atômica. Editar só com o
Salvia fechado (é o estado normal: quem edita é a dash).

## 10. Protótipo implementado (2026-12-19)

- `tools/rom-stub/` — stub xsdk sem GPU (413.696 bytes, XEX2,
  SHA-256 `e8ee86e4…37ad`): lê `rom.txt`, valida core+ROM, lança
  com launch data, falha grava `stub.log`. TitleID base
  `0x4D54524F` remendável no execution info (`0x00040006`, +12)
  com digest recalculado pelo gerador.
- `tools/gerar_rom_xex.py` — varre `roms/<sistema>/`, gera
  `Retro/<Sistema>/<Jogo>/default.xex+rom.txt` (+`capa.png` se
  houver), TitleID `0x4D54xxxx` determinístico anti-colisão com
  tabela `titleids.json`, idempotente (não sobrescreve `rom.txt`
  editado), `--dry-run`, nenhuma ROM copiada. Testes em
  `tests/test_gerar_rom_xex.py` (5 testes, passando).
- `dist/rom-stub-teste.zip` — 1 jogo de exemplo + LEIA-ME com o
  roteiro XeXMenu/Aurora/Metrone, save, IPS, som e retorno.
  Sem ROM incluída.
- Só prova no console: launch data abrindo direto, TitleID
  remendado aceito pelas dashes, nomes reais dos cores no pacote
  do dono (ajustar com `--core-map` se diferirem).

## 11. Uso em qualquer dash: Series360 com foto e descrição (2026-12-19)

Pedido do dono: por enquanto os stubs são para usar em qualquer
dash, começando pela biblioteca do Series360, com foto e descrição.

### Formatos fechados (medidos nos zips reais dele, só formato)

- **Capa** `capas/<TitleID>.bin`: header 8 B `S3DV` + u16be w/h,
  DXT1 com palavras **big-endian**, sem mipmaps. Típico 424×600
  (127.208 B), variante 448×632 (141.576 B). Nome do arquivo é o
  TitleID (confere com o campo de título do `jogos.txt`).
- **Fundo** `fundos/<TitleID>.bin`: idem, magic `S3DB`, 1280×720
  (460.808 B). Variantes ARGB cruas `S3CV`/`S3BG` existem; DXT1
  basta e é o que o cache dele usa.
- **Nome exibido**: pasta do jogo / `titulos.bin`; override em
  `nomes.txt` (`<id>|<nome>`), cuja chave é um id interno por
  cópia (hash não fechado; observada também a forma `T<TitleID>`).
  Como a pasta já tem o nome limpo, override é opcional.
- **Faixa lateral**: automática pelo tipo; override em
  `faixas.txt` (`<id>|<variante>`, 3 = homebrew observado).
- **Coleções**: `colecoes.txt`, `#<id> <nome>` + caminho completo
  do `default.xex` por linha (0 Favoritos, 999 Ocultos, 1000+ do
  usuário). É o caminho seguro para agrupar os retro.
- **Descrição**: **não mora em arquivo do Series360**. A tela do
  jogo lê descrição/desenvolvedora/distribuidora/data do banco do
  Aurora (`Data/Databases/content.db`, tabela `ContentItems`,
  colunas `Description/Developer/Publisher/ReleaseDate`), só
  leitura, com `usar_aurora.txt=1` e `importado_aurora.txt`
  registrando a importação. Arte do Aurora fica em
  `Data/GameData/<TitleID>_<dbid>/GC|BK|GL|SS<TitleID>.asset`
  (RXEA), que o Series360 também lê — mas capa/fundo próprios em
  `capas/`/`fundos/` têm prioridade prática e são o nosso caminho.
  `Plugins/UserData/<TitleID>/` é do guia Nova (screenshots/
  live.json), não descrição. XboxUnity é a fonte online que o
  Aurora usa para preencher o banco; TitleID nosso não existe lá,
  então a descrição precisa ser injetada localmente.

### Injetar descrição sem corromper o Aurora

Duas rotas aditivas geradas pelo gerador, nenhuma escreve no banco
por conta própria:

1. **Lua (preferida)**: `descricoes-aurora.lua` para o Utility
   Script do Aurora — `Content.FindContent(titleId)` +
   `Content.SetTitle/SetDescription` (API oficial de script).
   Roda dentro do Aurora, depois da varredura dos stubs.
2. **SQL**: `descricoes-aurora.sql` — `UPDATE ContentItems SET
   Description=... WHERE TitleId=... AND (vazio)`, transacional,
   para aplicar com Aurora fechado, **backup do content.db antes**
   e `PRAGMA table_info(ContentItems)` conferido.

Com a descrição no Aurora e `usar_aurora` ligado, Series360 e
Aurora mostram a mesma. Sinopse de origem: `<rom>.txt` ao lado da
ROM se houver; senão texto gerado editável em
`series360/descricoes/<TitleID>.txt`.

### Gerador: modo Series360

`tools/gerar_rom_xex.py --series360 [--thumbs <libretro-thumbnails>]
[--colecao-por-sistema] [--console-retro Usb0:\Retro]` emite, além
da árvore `Retro/`:

- `series360/capas/<TitleID>.bin` e `fundos/<TitleID>.bin`
  convertidos (`tools/s3art.py`, DXT1 big-endian) da arte local ao
  lado da ROM ou do cache libretro-thumbnails
  (`Named_Boxarts` p/ capa; `Named_Snaps/Titles/Boxarts` p/ fundo);
  sem arte, capa/fundo procedural nosso (gradiente + inicial).
- `series360/colecoes-retro.txt` (trecho p/ colar), ou com
  `--series360-dir <cópia da pasta dele>`: mescla `colecoes.txt`
  de verdade com backup `colecoes.txt.bak`, grava arte em
  `capas/`/`fundos/` sem sobrescrever (salvo `--force-art`) e
  nunca duplica membro. Coleção única `Retrogames` ou uma por
  sistema; id livre ≥1001 fora de Favoritos/Ocultos.
- `nomes-retro.txt`/`faixas-retro.txt` como trechos experimentais
  na forma `T<TitleID>|...` (não mesclados automaticamente: a
  chave interna não está fechada).
- `descricoes/`, `descricoes-aurora.sql`, `descricoes-aurora.lua`.

Testes: ida-e-volta DXT1 e tamanhos exatos (127.208/460.808),
mescla de coleções preservando o existente sem duplicar, backup
gerado, SQL emitido — `tests/test_gerar_rom_xex.py` (8 testes).
Encoder DXT1 em Python puro: ~5 s por fundo; biblioteca grande
pede paciência ou otimização futura.

### Instalação no Series360 (roteiro do pacote de teste)

1. Ajustar `rom.txt` (core/ROM reais), copiar `Retro/` p/ console
   e adicionar às pastas de jogos do Series360.
2. Copiar `series360/capas/*.bin` → `capas/` e `fundos/*.bin` →
   `fundos/` da pasta do Series360.
3. Colar o trecho de coleções (backup antes) ou mesclar com
   `--series360-dir`.
4. Descrição pela rota Lua ou SQL acima, após varredura do Aurora.
5. Abrir pela coleção: cai direto na ROM; SELECT+Y opções,
   SELECT+START volta à seleção do Salvia, sair cai na dash padrão.

Só prova no console: capa/fundo .bin aceitos no cache dele,
coleção aparecendo, descrição via Aurora visível no Series360 e
a forma `T<TitleID>` de nomes/faixas.


## 12. Fusão autoboot + geração no console + contêiner Content

Atualização de 2026-12-19, com a solução do projeto antigo do dono
(Metro720) incorporada — detalhe completo em `docs/RETRO.md`:

- **Contrato único `autoboot.ini`**: o stub deste doc passou a
  gravar o mesmo `autoboot.ini` que o Metrone grava ao apertar A
  (ROM, shader, controle, `retorno=`, atalhos), a partir das
  melhorias pré-gravadas no `rom.txt`, e lança o runner
  (o `.xex` do core, ex. `Snes9x.xex`/`pcsxr-360.xex`/`xbox64.xex`).
  **Abrir solto em qualquer dash já funciona sem patch**, pela
  launch data nativa; o patch curto no core é o que honra
  shader/controle do arquivo e devolve para a dash de origem.
  O gerador emite `runner=`/`retorno=`/`modo=`/opções do Modal Y;
  `core=` antigo continua aceito pelo stub.
- **Geração dentro do próprio config**: o Salvia Config ganhou a
  ação X "Gerar executáveis" — fila aprovada vira
  `Retro/<Sistema>/<Nome>/default.xex` + `rom.txt` no console,
  TitleID remendado lá mesmo. PC e console geram o mesmo formato.
- **Contêiner Content/GOD**: pesquisado e comparado em
  `docs/RETRO.md`. GOD (SVOD, imagem de disco) é ferramenta
  errada para stub; o contêiner que compra a dash original é o
  atalho STFS arcade (`000D0000`) apontando para a pasta, como
  emissão opcional futura (`--content`), com `rom.txt`/opções
  fora do contêiner. Pasta continua sendo a forma principal.
