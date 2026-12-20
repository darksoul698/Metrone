#pragma once
// Contrato autoboot.ini + Modal Y de melhorias (docs/RETRO.md).
// Desenho do projeto antigo do dono (Metro720): A na capa grava
// game:/Cores/autoboot.ini e lanca o runner do Salvia; um patch
// curto no core le o arquivo, pula o menu e abre o jogo direto.
// Sem patch, o fallback e a launch data nativa do Salvia (so o
// caminho da ROM) -- shader/controle/retorno nao cabem nela.
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "config/config.h"
#include "data/game.h"
#include "paths/state.h"
#include "retro/retro.h"
namespace metrone {
enum class ShaderMode { PixelPuro=0, Integer, Upscale5xBR, XBR, HQ,
                        CrtLottes, CrtEasyMode, Scanlines, Lcd3x };
enum class AspectMode { Original43=0, Wide169, Esticar };
enum class ControlProfile { Padrao=0, GunCon, Zapper, SuperScope,
                            LightPhaser, MouseUsb };
enum class PatchMode { Auto=0, SoftpatchRam, AplicadorDash, Desligado };
// Opcoes por jogo do Modal Y. Gravadas no retro.cache da dash e
// espelhadas em .cfg/.opt do Salvia antes do boot.
struct RetroGameOptions {
  ShaderMode shader=ShaderMode::Integer;
  AspectMode aspect=AspectMode::Original43;
  int wideColumns=0;        // Genesis Plus GX Wide: colunas extras
  int overclockPercent=100; // PS1/N64 (100 = original)
  bool fastBoot=false;      // PS1/N64
  std::string patchPath;    // .ips/.bps/.ups/.ppf (vazio = nenhum)
  std::uint32_t patchBaseCrc32=0;  // CRC da ROM base do patch
  std::string patchLanguage="pt-BR";
  PatchMode patchMode=PatchMode::Auto;
  ControlProfile control=ControlProfile::Padrao;
  bool msu1=false;          // SNES: .msu+.pcm detectados
  bool raEnabled=true;      // RetroAchievements neste jogo
};
const char* shaderName(ShaderMode m);
const char* aspectName(AspectMode m);
const char* controlName(ControlProfile c);
const char* patchModeName(PatchMode m);
// Padrao sensato por sistema (portatil nasce LCD3x, arcade CRT...).
RetroGameOptions defaultRetroOptions(const std::string& systemId);
// Clampa o que nao se aplica: colunas wide so Mega Drive,
// overclock/fastboot so PS1/N64, MSU-1 so SNES, pistola so nos
// sistemas que tiveram uma. Nunca lanca.
RetroGameOptions sanitizeRetroOptions(const std::string& systemId,
                                      RetroGameOptions o);
bool systemHasLightgun(const std::string& systemId);
// Selos da capa. PT-BR so com CRC da base conferindo (anti tela
// preta): CRC zero ou diferente = sem selo, sem aplicar no escuro.
bool patchBadgePtBr(std::uint32_t romCrc32,
                    const RetroGameOptions& o);
std::vector<std::string> retroBadges(const Game& game,
                                     std::uint32_t romCrc32,
                                     const RetroGameOptions& o);
// MSU-1: <rom>.msu + faixa .pcm ao lado (stem.pcm ou stem-1.pcm).
bool detectMsu1(const std::string& romPath,const FileExists& exists);
// Auxiliares que nao sao jogo: somem do scanner/biblioteca.
bool isRetroAuxFile(const std::string& fileName);

// Runner por sistema: .xex do core na pasta do Salvia, nomes
// exatos do dono (Snes9x.xex, pcsxr-360.xex, xbox64.xex...);
// retro_runner_<sistema> sobrescreve. Nome sem pasta mora em
// retro_cores_pasta (padrao Hdd1:/Apps/Salvia360).
std::string resolveRunnerPath(const Config& cfg,
                              const std::string& systemId);
std::string autobootPath(const Config& cfg);  // <cores>/autoboot.ini
// Fallback de dispositivo (bug real 2026-12-19: Salvia no disco
// externo, rom.txt/config dizendo Hdd1:). Candidatos: dispositivo
// original primeiro, depois Hdd1/Usb0/Usb1/Mass0/Mass1 com o mesmo
// resto do caminho. resolveDevicePath devolve o primeiro que
// exists() confirma; nenhum = caminho original (falha fechado
// depois, com a lista de tentados no log de quem chama).
// Traducao alias Aurora <-> device path do kernel. Hdd1:/Usb0: NAO
// resolvem no xsdk (drives dele: hdd:, usb0:); fopen/launch usam
// device path; launch data/autoboot vao no formato que o Salvia
// monta (Hdd:/Usb0:/Usb1:/Usb2: -- Hdd1: ele NAO monta).
std::string auroraAliasToDevicePath(const std::string& path);
std::string devicePathToAuroraAlias(const std::string& path);
std::vector<std::string> devicePathCandidates(const std::string& path);
std::string resolveDevicePath(const std::string& path,
                              const FileExists& exists);

struct Autoboot {
  int version=1;
  std::string rom, systemId, runner, returnPath;
  std::string shortcutOptions="select+y";  // menu rapido no jogo
  std::string shortcutExit="back+start";   // sair p/ a dash
  RetroGameOptions options;
};
std::string serializeAutoboot(const Autoboot& a);
bool parseAutoboot(const std::string& text,Autoboot& out);

// retro.cache da dash: opcoes por ROM (chave = caminho da ROM).
using RetroOptionsCache=std::map<std::string,RetroGameOptions>;
std::string serializeRetroCache(const RetroOptionsCache& cache);
RetroOptionsCache parseRetroCache(const std::string& text);

// Espelho nos arquivos do Salvia (chave=valor, um por linha).
// shaderMode e a chave citada pelo dono; as demais seguem o mesmo
// estilo e devem ser conferidas no salvia.cfg real dele.
std::string salviaCfgLines(const RetroGameOptions& o,
                           const std::string& systemId);
std::string coreOptLines(const RetroGameOptions& o,
                         const std::string& systemId);
// Mescla linhas chave=valor num .cfg existente (substitui a chave,
// preserva o resto). Escrita em si fica atras de IStateFiles.
std::string mergeCfgLines(const std::string& existing,
                          const std::string& lines);
// RetroAchievements: login unico configurado na dash, injetado no
// .cfg antes do boot. Token NUNCA vai para log/repo; na tela e no
// log so aparece mascarado. Prefira token revogavel a senha.
std::string maskSecret(const std::string& secret);
std::string raCfgLines(const std::string& user,
                       const std::string& token,bool enabled);

// Plano de lancamento do A: autoboot (contrato nosso) ou launch
// data (fallback sem patch, so o caminho da ROM).
struct RetroLaunchPlan {
  bool useAutoboot=true;
  std::string runnerPath, autobootFile, autobootText;
  std::string launchData;        // fallback: caminho da ROM
  std::string returnMarkerText;  // retorno.txt da dash
  std::string salviaCfgFile, salviaCfgText;  // vazio = nao mexer
};
// runnerOverride: executable= do config/<emu>.cfg do Salvia
// (o core que abre direto la; ex. Snes9x2010.xex). Sem ele vale
// a tabela; candidato que nao existe cai p/ o proximo.
RetroLaunchPlan buildRetroLaunchPlan(const Config& cfg,
    const Game& game,const RetroGameOptions& options,
    const ReturnMarker& marker,
    const FileExists& exists=FileExists{},
    const std::string& runnerOverride="");
// Grava autoboot.ini + retorno.txt (+ .cfg mesclado) atras da
// interface de arquivos. false = nao lancar (falha fechado).
bool writeRetroLaunchPlan(IStateFiles& files,
                          const RetroLaunchPlan& plan,
                          const std::string& returnMarkerFile);

// Modal Y: campos editaveis por sistema, na ordem da tela.
struct RetroModalField { std::string id, label, value; };
std::vector<RetroModalField> retroModalFields(
    const std::string& systemId,const RetroGameOptions& o,
    const std::vector<std::string>& badges);
// Esquerda/direita no campo: cicla enum, alterna bool, soma numero.
void retroModalAdjust(const std::string& systemId,
                      RetroGameOptions& o,const std::string& fieldId,
                      int dir);
} // namespace metrone
