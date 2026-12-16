#pragma once
// Sistemas retro suportados (docs/RETRO.md). Tabela de dados, nao
// codigo: adicionar sistema e adicionar uma linha em systems.cpp.
// Nenhuma ROM/core acompanha o Metrone; o dono coloca os arquivos dele.
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
struct RetroSystem {
  std::string id;            // nes, snes, ... (pasta roms/<id>/)
  std::string name;          // nome na interface
  std::string thumbSystem;   // pasta libretro-thumbnails
  std::string defaultCore;   // arquivo do core libretro (configuravel)
  std::vector<std::string> extensions;  // minusculas, sem ponto
  std::string banner;        // faixa reaproveitada (assets/faixas)
  std::uint32_t color=0;     // cor do fallback procedural (ARGB)
};
const std::vector<RetroSystem>& retroSystems();
const RetroSystem* findRetroSystem(const std::string& id);
// Sistema dono de uma extensao (primeiro que aceita; zip e ambiguo,
// por isso o scanner decide pela pasta, nao pela extensao).
const RetroSystem* retroSystemForExtension(const std::string& ext);
bool retroAccepts(const RetroSystem& sys,const std::string& ext);
std::string fileExtension(const std::string& path);  // minuscula, sem .
std::string fileStem(const std::string& path);       // nome sem extensao
std::string joinPath(const std::string& a,const std::string& b);
} // namespace metrone
