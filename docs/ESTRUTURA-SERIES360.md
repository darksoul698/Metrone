# Estrutura de pastas do Series360 (instalado) × layout do Metrone

Análise de três zips enviados pelo dono em 2026-12-16, a partir da pasta
instalada/em uso do Series360 no console dele:

- `series360.zip` — 39 arquivos, **tudo na raiz, sem subpastas**;
- `versao_anterior.zip` — 62 entradas, as **subpastas** da mesma instalação;
- `Plugins.zip` — 143 entradas, a árvore `Plugins/` do guia (Nova).

Cruzado com a extração anterior do pacote de distribuição
(`series360-clone-visual/extracao/`, 79 arquivos, versão 0.12.93).

> Privacidade: os arquivos de estado contêm a biblioteca pessoal do dono.
> Este documento descreve **formatos** com exemplos genéricos; nenhuma lista
> real de jogos/coleções foi copiada. Nenhum asset ou código do Series360
> foi reutilizado — só a estrutura observável.

## 1. Visão geral: raiz plana + subpastas de cache/assets + Plugins

A instalação completa tem três camadas:

```
Series360/
├── default.xex  guia360.xex          ← executáveis
├── fontes*.bin  titulos.bin  jogadores.bin   ← bancos/assets na raiz
├── config.ini  LEIA-ME.txt           ← config única + manual
├── *.txt  (estado legível, ~25)      ← coleções, recentes, jogos, log…
├── faixas/  sons/  idiomas/  guia/   ← assets que vêm no pacote
├── capas/  fundos/  cache/           ← cache gerado em uso
├── conquistas_orig/  conquistas_pt/  dlc/  perfis/
├── Trainers/<TitleID>/  tus/<TitleID>/
└── Plugins/                          ← guia Nova (herdado FSD/Aurora)
    ├── Nova.xex  HudScene/*.xur + Images/
    ├── WebRoot/ (api/templates, css, js, img, errors)
    └── UserData/<TitleID>/ (live.json, Screenshots/)
```

A regra é simples e boa: **tudo ao lado do `default.xex`**, estado em
`.txt` legível/editável, config num `config.ini` único, e subpasta só onde
há muitos arquivos do mesmo tipo (cache por TitleID, assets, plugins).
Atualizar = copiar o zip novo por cima; os arquivos de estado/config não
vêm no zip, então nada do usuário se perde (documentado no LEIA-ME).

## 2. Inventário da raiz (series360.zip, 39 arquivos)

### Executáveis e bancos

| Arquivo | Bytes | Papel |
|---|---:|---|
| `default.xex` | 4.038.656 | dash principal |
| `guia360.xex` | 368.640 | plugin do guia (XUI) |
| `fontes.bin`, `fontes_c.bin`, `fontes_x360.bin`, `fontes_x360_c.bin` | 1.093.374 cada | atlas de fontes FNT1 (2 famílias × normal/compacta) |
| `fontes_hd.bin`, `fontes_c_hd.bin`, `fontes_x360_hd.bin`, `fontes_x360_c_hd.bin` | 2.141.952 cada | idem FNT2/HD (atlas 1024×2048, escala ~150%) |
| `titulos.bin` | 129.057 | banco TitleID→nome (S3TN, ~5.161 títulos) |
| `jogadores.bin` | 26.520 | cache binário de nº de jogadores (S3MP) |

### Config e manual

| Arquivo | Bytes | Papel |
|---|---:|---|
| `config.ini` | 529 | config única, 35 chaves (ver §4) |
| `LEIA-ME.txt` | 7.079 | manual de instalação/atualização (ver §5) |
| `systemlink.txt` | 140 | espelho de rede/System Link para o plugin do guia ler sem parsear o config (contém chave de API em texto puro — não copiar esse padrão) |

### Estado legível (.txt)

| Arquivo | Bytes | Papel |
|---|---:|---|
| `jogos.txt` | 21.587 | cache da biblioteca (194 registros, §4) |
| `jogadores.txt` | 3.651 | jogadores por jogo, versão texto do cache (149 linhas) |
| `kinect.txt` | 4.180 | nomes de jogos com Kinect (vem no pacote; cabeçalho diz gerado por ferramenta) |
| `colecoes.txt` | 655 | coleções do usuário (§4) |
| `recentes.txt` | 341 | recentes com timestamp (§4) |
| `trainers.txt` | 213 | trainer escolhido/opções por TitleID |
| `notificacoes.txt` | 178 | notificações (`data hora<TAB>ícone<TAB>título<TAB>detalhe`) |
| `pastas.txt` | 104 | pastas de jogos varridas (§4) |
| `tempo.txt` | 99 | tempo jogado acumulado por TitleID (segundos) |
| `conquistas_pt.txt` | 90 | só o cabeçalho-comentário do formato de tradução |
| `nomes.txt` | 54 | nomes editados: `<id>\|<nome>` |
| `faixas.txt` | 48 | faixa lateral forçada por jogo: `<id>\|<variante>` |
| `config_inicial.txt` | 18 | marcador `feita na <versão>` (boas-vindas já feita) |
| `importado_aurora.txt` | 13 | marcador de importação do Aurora (`favoritos N`) |
| `ocultos_desfeito.txt` | 12 | resultado de desfazer ocultos (`N voltaram`) |
| `destino.txt` | 5 | unidade de destino (`Hdd1:`) |
| `guia360_log.txt` | 1.408 | log do plugin do guia |
| `log.txt` | 193.012 | log principal com timestamps relativos (`[  0.00] …`), versões 0.12.30→0.12.93 |
| marcadores 0–1 byte | 0–1 | `blocos_capturas.txt`, `tu_avisar_v1.txt`, `zoom_v2.txt` (0 B = flag por existência); `repetidos.txt`, `sem_fundo.txt`, `usar_aurora.txt` (1 B = `0`/`1`) |

## 3. Subpastas (versao_anterior.zip + Plugins.zip)

### Assets que vêm no pacote

| Pasta | Conteúdo | Papel |
|---|---|---|
| `faixas/` | 5× `faixa_<plataforma>.bin` + extras (1,35 MB no zip) | faixa lateral da capa por plataforma (S3CV 94×512) |
| `sons/Classico/`, `sons/Series/` | `mover/confirmar/voltar.wav` PCM 48 kHz + `sons/pacote.txt` (0 B) | pacotes de sons da interface |
| `idiomas/` | `en.txt` (63 KB), `es.txt` (66 KB) | traduções; português é o texto-fonte no binário |
| `guia/` | `s3home.xur` + 2 ícones PNG | cena/ícones próprios do guia |
| `perfis/` | `LEIA-ME.txt` | fotos de perfil personalizadas (documentado no arquivo) |

### Cache e dados gerados em uso

| Pasta | Conteúdo | Papel |
|---|---|---|
| `capas/` | `<TitleID>.bin` (+ algum `.png`) | capa em cache por jogo (DXT1/ARGB) |
| `fundos/` | `<TitleID>.bin` | fundo/wallpaper em cache por jogo |
| `cache/` | `cabecalhos.bin` (157 KB), `discos.txt`, `pastas_assinatura.txt`, `content_v1.txt`, `ultima_busca_tu2.txt` | cache de cabeçalhos de executáveis, assinatura das pastas (detectar mudança sem revarrer), marcadores |
| `conquistas_orig/`, `conquistas_pt/` | `<TitleID>.txt` | conquistas originais e traduzidas por jogo |
| `dlc/` | `<TitleID>.txt` | DLCs ligadas/desligadas por jogo |
| `Trainers/<TitleID>/` | `Trainer(...).xex` | trainers por jogo, lançados junto |
| `tus/<TitleID>/cache/` | arquivo de TU guardado | Title Updates baixadas/guardadas por jogo |

### Plugins do guia (Nova, herdado de FSD/Aurora)

| Pasta | Conteúdo | Papel |
|---|---|---|
| `Plugins/Nova.xex` | plugin | guia/System Link/capturas por cima do jogo |
| `Plugins/HudScene/` | 13 `.xur` + `Images/` (37 PNG) | cenas do guia: home logado/deslogado, SystemLink, salas, jogador, navegador de arquivos, senha, skin |
| `Plugins/WebRoot/` | `index.html`, `api/templates/*.json` (21), `css/`, `js/` (app/vendor/polyfills + source maps, ~12 MB), `img/`, `errors/` | **interface web da dash** servida pelo plugin: API JSON (jogos, conquistas, perfil, temperaturas, DashLaunch, System Link…) + frontend SPA |
| `Plugins/UserData/<TitleID>/` | `live.json`, `Screenshots/*.bmp` + `.meta` | dados por título: estado ao vivo e capturas de tela |
| `Plugins/UserData/syslink.dat`, `Plugins/Log/`, `origem_aurora.txt` | binário/log/marcador | estado do System Link e origem da importação |

### O que NÃO estava nos zips

- `capas/` e `fundos/` completos: o zip de subpastas traz só uma amostra
  (9 e 4 arquivos); no console o cache é bem maior.
- Pastas que a extração anterior conhecia por strings e não apareceram:
  `dlc_off/`, `abas_*`, `blocos.txt`, `categorias.txt`, `downloads.txt`,
  `multidisco.txt`, `fora_continuar.txt`, `sessao.txt`, `sons/pacote.txt`
  existe mas vazio. Ou seja: arquivo de estado só nasce quando a função é
  usada — ausência não é erro.
- Nada de `assets/` genérico: fonte e banco ficam na raiz, asset repetido
  ganha subpasta com nome do tipo (`faixas/`, `sons/`).

## 4. Formatos reais (incógnitas resolvidas)

### config.ini — 35 chaves, valores reais

Sem seções, `chave=valor`, uma por linha. Valores do dono que importam:

- **`resolucao720=0`** — confirma na prática: ele roda em **1080p**
  (canvas lógico 720, backbuffer 1080). `=1` forçaria 720p.
- **`faixa=1`**, **`fundoanimado=1`** — faixa lateral e zoom lento ligados.
- **`fileiras2=100,8,1,1100,2,14,3,4,-6,-5,-7,1099,-9,-10,-11,-12,13`** —
  layout da home serializado numa linha: IDs positivos = fileiras
  visíveis na ordem (inclui IDs altos tipo 100/1099/1100 = coleções/
  especiais), **negativos = fileiras ocultas**. É a grade configurável
  dele em um CSV de inteiros.
- Demais: `cor/fundo/fonte/idioma` (enums), `apps/ftp/sons/guia/perfil/
  relogio/arteauto/procurar` (0/1), `protecao=10` (minutos),
  `fundosemarte=2`, `atualizardash=1` mas `atualizarsozinho=0`,
  `perfilxuid`, `pastaaurora=`, `ftpsenha=` (vazia), portas do System
  Link 3074/3073, `verificardisco=1`, `textocompacto=0`, `capaquadrada=0`,
  `borda=0` (overscan), `fahrenheit=0`, `padraofeito=1`,
  `perguntarpadrao=0`, `linkligado=0`, `linkemail/linkchave` vazios.

### Arquivos de estado

- **colecoes.txt** — cabeçalho `#<id> <nome>` (IDs observados: 0, 999,
  1000) seguido dos caminhos completos dos membros, um por linha:
  ```
  #1000 Minha colecao
  Hdd1:\Games\<pasta>\<jogo>.xex
  ```
- **pastas.txt** — `caminho|tipo|profundidade`, ex. genérico
  `Hdd1:\Games|7|0`, `Usb:\Content\0000000000000000|7|0`.
- **jogos.txt** — 9 campos por `|`, 194 registros:
  `unidade|caminho|pasta|idHex8|titleIdHex8|tipo(1-3)|contentTypeHex|nome|0`.
  É o cache da varredura: reler ele é o boot rápido; revarrer é a exceção.
- **recentes.txt** — `K <idHex8> <timestamp FILETIME>` por linha, ordem
  cronológica, repetições mantidas (histórico, não conjunto).
- **tempo.txt** — `<idHex8> <segundos>`; repete o ID (acumula por sessão
  ou por registro, o leitor soma).
- **jogadores.txt** — `nome|tipo|a|b|c|flag|flag` (149 linhas; `-1` =
  desconhecido). Espelho texto do `jogadores.bin`.
- **faixas.txt / nomes.txt** — `<idHex8>|<valor>` (variante da faixa /
  nome editado). Override por jogo em texto puro.
- **trainers.txt** — `titleId|arquivo.xex|opcoesHex`, várias linhas por
  jogo (combinações de opções do trainer).
- **notificacoes.txt** — TSV com data/hora, código de ícone, título e
  detalhe.
- **kinect.txt** — comentário `#` + um nome de jogo por linha.
- **conquistas_pt.txt** — comentário documentando o formato
  `(TID, ID, nome, descrição ganha, descrição bloqueada)`; as traduções
  por jogo ficam em `conquistas_pt/<TitleID>.txt`.
- **marcadores** — 0 byte = flag por existência (`zoom_v2.txt` = migração
  já aplicada); 1 byte `0`/`1` = booleano persistido fora do config.

## 5. O que o LEIA-ME documenta

Manual de usuário completo (7 KB): instalar em `Hdd1:\apps\Series360\`,
testar antes de virar dash padrão, DashLaunch `Default` + `BUT_A` como
saída de emergência para o Aurora, pastas de jogos procuradas por padrão,
importar do Aurora ("Ficar independente"), **atualização automática**
desde a 0.11.18 (confere ~25 s após abrir, baixa em segundo plano,
confere arquivos, oferece voltar à versão anterior), FTP próprio na
porta 28, e tabela de problemas comuns apontando o `log.txt` para relato
de erro. Confirma o modelo: **pasta autossuficiente, estado fora do zip
de atualização, rollback de versão** — o mesmo desenho do nosso OTA.

## 6. Comparação com o Metrone atual

| Aspecto | Series360 | Metrone hoje |
|---|---|---|
| Executável | `default.xex` + `guia360.xex` na raiz | `dist/default.xex` (+ cópia `metrone.xex`) |
| Fontes | 8 `.bin` na raiz | `assets/fontes/*.bin` (3) |
| Faixas | `faixas/` | `assets/faixas/` |
| Ícones | dentro das fontes + `HudScene/Images` | `assets/icones/icones.bin` + fontes SVG no repo |
| Sons | `sons/<pacote>/` | `assets/sons/padrao/` |
| Capas/fundos | `capas/`, `fundos/` por TitleID | `capas/`, `fundos/` (vazias no dist) |
| Config | `config.ini` único, 35 chaves | `config.ini` (exemplo no dist) |
| Estado | ~25 `.txt` na raiz | ainda não há (M1 dados falsos) |
| Guia | plugin XUI + Nova + WebRoot | estágio 2 desenhado, sem plugin |
| Atualização | automática com rollback | OTA desenhado, backend por ligar |

## 7. Recomendação de layout final do Metrone

**Adotar do Series360:**

1. **Pasta única autossuficiente ao lado do `default.xex`** em
   `Hdd1:\apps\Metrone\`, instalável por cópia e removível apagando a
   pasta. Nada fora dela, exceto o `launch.ini` do DashLaunch.
2. **Estado em `.txt` legível na raiz** (`colecoes.txt`, `recentes.txt`,
   `jogos.txt`, `nomes.txt`, `faixas.txt`, `tempo.txt`, `log.txt`):
   editável por FTP, inspecionável sem ferramenta, sobrevive a atualização
   porque o OTA só troca executável/assets. Marcador 0-byte para migração
   aplicada é truque barato e bom.
3. **`config.ini` único sem seções**, tolerante a chave desconhecida —
   já é o nosso desenho; manter.
4. **Cache por TitleID em subpasta** (`capas/<TitleID>.bin`,
   `fundos/<TitleID>.bin`): nome previsível, limpeza seletiva, OTA nunca
   apaga.
5. **Assinatura de pastas** (`cache/pastas_assinatura.txt`): boot rápido
   lendo `jogos.txt`, revarredura só quando a assinatura muda.
6. **Atualização que preserva estado + rollback** — já é o nosso OTA;
   o LEIA-ME dele valida o desenho (conferir em segundo plano, avisar,
   voltar versão).

**Manter nosso (não achatar tudo):**

- **Subpastas de assets** (`assets/fontes|faixas|icones|sons`): a raiz
  dele com 8 fontes + 25 txt é legível para humano, mas mistura asset de
  fábrica com estado do usuário — na hora de atualizar/limpar, separar
  `assets/` (substituível) de estado na raiz (intocável) é mais seguro.
  Prós de achatar: caminho curto, igual ao que o usuário já conhece.
  Contras: OTA precisa de lista de exceções arquivo a arquivo.
  **Decisão: manter `assets/`, estado e config na raiz.**
- **Ícones em atlas próprio** em vez de embutidos na fonte: troca sem
  regerar fonte.
- **Sem segredo em texto puro**: nada de chave de API/senha FTP em
  `systemlink.txt`/`config.ini` como ele faz; credencial fora da pasta
  ou não persistida.

**Adaptar com calma (não agora):**

- **WebRoot/interface web**: poderoso (API JSON completa), mas é
  superfície de ataque e 12 MB de SPA. Se um dia: API mínima somente
  leitura, desligada por padrão, sem source maps no pacote.
- **UserData por título** (screenshots/live.json): adotar o conceito
  quando houver captura; `dados/<TitleID>/` nosso.
- **Trainers/TUs/DLC por TitleID**: gestão é função de biblioteca
  madura (pós-M3); o formato de pasta dele é o modelo óbvio.
- **Guia como plugin separado**: só no estágio 2/XAM; até lá, guia
  interno ao Metrone.

**Migração de quem vem do Series360 (opcional, leitura apenas):**

Importador que lê a pasta dele sem alterar nada: `colecoes.txt` →
coleções do Metrone (caminhos são os mesmos), `recentes.txt`/`tempo.txt`
→ recentes/tempo por ID, `nomes.txt`/`faixas.txt` → overrides,
`pastas.txt` → pastas varridas, e do `config.ini` só o subconjunto
equivalente (`faixa`, `fundoanimado`, `resolucao720`, `textocompacto`,
`cor`). Capas/fundos em cache **não** importar: formato dele, regenerar
é barato e evita carregar asset de terceiro.

## 8. Layout proposto (console)

```
Hdd1:\apps\Metrone\
├── default.xex
├── config.ini
├── LEIA-ME.txt
├── colecoes.txt  recentes.txt  jogos.txt  nomes.txt
├── faixas.txt    tempo.txt     pastas.txt  log.txt
├── assets\
│   ├── fontes\   faixas\   icones\   sons\
├── capas\        fundos\       ← cache, OTA não apaga
├── cache\                      ← assinatura, cabeçalhos
└── dados\<TitleID>\            ← futuro: screenshots/estado por jogo
```

Sem implementação nesta tarefa — recomendação para decisão do dono.
