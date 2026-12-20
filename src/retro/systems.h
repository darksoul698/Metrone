#pragma once
// Sistemas retro suportados (docs/RETRO.md). Tabela de dados, nao
// codigo: adicionar sistema e adicionar uma linha em systems.cpp.
// Nenhuma ROM/core acompanha o Metrone; o dono coloca os arquivos dele.
//
// Nome de exibicao = formato original do console, como nas abas
// do Salvia (README dele: "Megadrive/Genesis", "Super Nintendo/
// Super Famicom"...). Na instalacao do dono o nome exato da aba
// mora em config/<emu>.cfg (name=) e e lido em tempo de execucao
// (retro_tab.h: applySalviaConfigs) -- a tabela e a reserva.
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
struct RetroSystem {
  std::string id;            // pasta roms/<id>/ (minuscula)
  std::string name;          // aba: nome original do console
  std::string thumbSystem;   // pasta libretro-thumbnails
  std::string defaultCore;   // .xex do core na pasta do Salvia
  std::vector<std::string> extensions;  // minusculas, sem ponto
  std::string banner;        // faixa reaproveitada (assets/faixas)
  std::uint32_t color=0;     // cor do fallback procedural (ARGB)
  std::string romFolder;     // pasta real (caixa do dono: Genesis)
  std::string aspect;        // proporcao original (4:3, 10:9...)
  std::string resolution;    // resolucao tipica do console
  std::string media;         // cartucho, CD, disquete...
  std::string buttons;       // botoes do controle original
  std::string coreName;      // nome libretro (cheats data/cheats/)
};
// "4:3 - 320x224 - cartucho - A B C Start": linha de detalhes/Modal.
std::string retroFormatLine(const RetroSystem& sys);
// Selo de tamanho como nas caixas da epoca: cartucho em megabits
// ("8 MEGA", "16 MEGA", "32 MEGA"; <1 Mbit vira KB), CD/arcade/
// disquete em MB/KB. sizeBytes = tamanho real do arquivo da ROM
// (cabecalho copiador de 512 B descontado). Vazio se 0.
std::string retroCartSizeLabel(const std::string& systemId,
                               std::uint64_t sizeBytes);
const std::vector<RetroSystem>& retroSystems();
// Aceita id, pasta (Genesis) e apelidos (ps1, vb, lynx, doom...).
const RetroSystem* findRetroSystem(const std::string& id);
// Sistema dono de uma extensao (primeiro que aceita; zip e ambiguo,
// por isso o scanner decide pela pasta, nao pela extensao).
const RetroSystem* retroSystemForExtension(const std::string& ext);
bool retroAccepts(const RetroSystem& sys,const std::string& ext);
std::string fileExtension(const std::string& path);  // minuscula, sem .
std::string fileStem(const std::string& path);       // nome sem extensao
std::string joinPath(const std::string& a,const std::string& b);
} // namespace metrone
