# Estágio 2 — telas originais do console via XAM

Decisão do dono (2026-12-16): num segundo estágio, adaptar a função
que usa o XAM para **chamar as configurações originais do console**,
em vez de reimplementar tudo de sistema. O Metrone mantém telas
próprias onde já planejado (aparência, grade/fileiras, fontes/faixas,
rede própria via Xnp) e delega ao sistema o que o sistema já faz.

Regra de ouro: **ordinal chutado é salto para ponteiro nulo.**
Só chamamos ordinal confirmado; o resto fica `TODO` até validar
no console/tabela de exports do kernel alvo (17559).

## Mapa de telas

Confiança: **alta** = importado pelo Series360 (extração em
`series360-clone-visual/extracao/IMPORTS.md`) ou comportamento
público consolidado de homebrew; **média** = função conhecida do
XAM/XDK, ordinal/assinatura a confirmar; **baixa** = sem rota
direta conhecida.

| Tela | Rota | Ordinal xam.xex | Confiança | Estágio |
|---|---|---|---|---|
| Entrar / trocar perfil (signin) | `XamShowSigninUI` modal | `0x2bc` | alta (importado) | 2a |
| Teclado virtual | `XamShowKeyboardUI` modal | `0x2c1` | alta (importado) | 2a |
| Caixa de mensagem | `XamShowMessageBoxUIEx` modal | `0x2dc` | alta (importado) | 2a |
| Seletor de dispositivo/armazenamento | `XamShowDeviceSelectorUI` modal | a confirmar | média (existe no XAM; Xenia o emula) | 2b |
| Amigos | tela do guia/XAM (`XShowFriendsUI` no XDK) | a confirmar | média-baixa: pode depender do guia/Nova e de Live | 2c, se validar |
| Conquistas | tela do guia/XAM (`XShowAchievementsUI`) | a confirmar | média-baixa | 2c, se validar |
| Gamercard/perfil | `XShowGamerCardUI` | a confirmar | média-baixa | 2c, se validar |
| Party / quick chat | guia/XAM, atrelado a Live | a confirmar | baixa sem Live | fora, salvo prova |
| **Configurações do sistema** (rede, vídeo, áudio, idioma, Kinect, família, armazenamento) | **sem chamada direta conhecida** | — | baixa p/ rota direta | ver abaixo |
| Dash original inteira | lançar título do sistema | — | média | 2b |

## Configurações do sistema: as rotas reais

Não há um `XamShowSystemSettingsUI` conhecido que abra direto
Configurações → Rede/Vídeo/etc. As rotas avaliadas:

1. **Lançar a dash original** (item "Configurações do console
   (original)" e "Abrir dash original" do menu): sair do Metrone
   para o título do sistema (`dash.xex` na NAND/flash, title ID
   do sistema) via mecanismo de launch do xsdk
   (`XLaunchNewImage`/`XamLaunch*` por baixo — assinatura a
   confirmar no xsdk). O usuário navega até Configurações na
   dash original. **Não retorna ao processo do Metrone**: é
   troca de título, estado em memória se perde.
2. **Volta pelo DashLaunch**: com o Metrone como `Default` no
   `launch.ini`, sair da dash original pelo guia (Y/miniblades,
   `nxemini`) ou reiniciar cai de volta no Metrone; segurar RB
   no boot continua sendo a fuga para a dash original. É o
   comportamento padrão de Aurora/FSD — confiança alta no
   mecanismo, média nos detalhes até testar neste console.
3. **Marcador de retorno** (opcional, nosso): antes de sair,
   gravar `game:\retorno.txt` com a tela atual; ao abrir, o
   Metrone lê, apaga e restaura o contexto (ex.: voltar para
   Configurações). Não depende de cooperação da dash original.
4. **Telas próprias onde vale**: rede continua própria via
   `XnpLoadConfigParams`/`XnpSaveConfigParams`/`XnpConfig`
   (M4) porque o Series360 não configura rede e a tela original
   exige sair da dash; vídeo/áudio/idioma/Kinect/família ficam
   com a dash original — reimplementar isso é risco sem ganho.

### Riscos da saída para a dash original

- Perder estado não salvo (layout/config: salvar antes de sair).
- Usuário "preso" na dash original se o `launch.ini` não tiver
  o Metrone como Default — mitigar: só oferecer o item com
  aviso, e documentar RB/Y/reinício como volta.
- Launch para caminho errado = tela preta/crash: validar o
  caminho do título do sistema no console antes de expor o item
  como funcional; até lá o stub retorna `Unsupported`.
- Serviços Live desligados: amigos/party/quick chat podem abrir
  vazios ou nem abrir em RGH offline — não prometer.

## O que fica próprio × chamado do sistema

| Próprio do Metrone | Chamado do sistema (estágio 2) |
|---|---|
| Estante, grade, wallpaper, temas | Signin/troca de perfil |
| Aparência, layout, fontes/faixas | Teclado virtual (busca, renomear) |
| Rede (Xnp, Wi-Fi, PPPoE, teste) | Message box de confirmação/erro |
| Catálogo, capas, OTA, FTP | Seletor de dispositivo |
| Config do Metrone (`config.ini`) | Configurações do console e dash original (saída) |

## Implementação atual (esqueleto)

- `src/system/system_ui.h` — `ISystemUi` (`showSignin`,
  `showKeyboard`, `showMessageBox`, `showDeviceSelector`,
  `openOriginalSettings`, `openOriginalDashboard`), ordinais
  confirmados e `-1` nos não confirmados, `StubSystemUi`
  (falha fechado: `Unsupported`, sem crash) e `FakeSystemUi`
  para testes.
- `src/system/settings_menu.*` — itens do menu Configurações,
  incluindo "Configurações do console (original)" e "Abrir
  dash original", com roteamento atrás da interface.
- Navegação: A num item original gera `settingsActivate` para o
  app executar; Rede (índice 3) continua abrindo a tela própria.
- Backend real: `TODO(xsdk)` — imports `xam.xex` por ordinal via
  xsdk, pausar desenho com SystemUI aberto, overlapped das
  chamadas modais. Nada compilado com xsdk ainda.

## Ordem do estágio 2 (após M1/M1.5)

1. **2a** — modais confirmados: message box, teclado, signin.
2. **2b** — seletor de dispositivo (confirmar ordinal) e saída
   para dash original + marcador de retorno + aviso no menu.
3. **2c** — amigos/conquistas/gamercard só se a rota validar no
   console; senão, ficam fora sem promessa.

## Só valida no console

Ordinais não confirmados, assinaturas/overlapped das modais,
comportamento com guia do Aurora/Nova presente, caminho exato do
título do sistema, volta via DashLaunch neste console e efeito
de Live desligada nas telas sociais.
