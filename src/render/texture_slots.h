#pragma once
// Estabilidade GPU (ideia do Metro720, docs/IDEIAS-METRO720.md):
// texturas de endereco fisico fixo, alocadas uma vez e reutilizadas
// via upload+invalidate. NENHUM free de textura durante a navegacao
// (so no shutdown) -- criar/liberar textura de tamanho variado com
// a GPU ativa era o que derrubava o Metro720 em placa Winchester.
// Este modulo e o modelo portavel; a platform xsdk executa.
#include <cstdint>
#include <string>
#include <vector>
namespace metrone {
enum class TextureSlotKind { Background, BigCover, Cover, Fixed };
struct TextureSlot {
  TextureSlotKind kind=TextureSlotKind::Cover;
  int width=0, height=0;
  int textureId=-1;        // id na platform, -1 = ainda nao alocou
  std::string key;         // dono atual (TitleID/caminho), "" = livre
  std::uint64_t generation=0;
};
// Pool fixo: 1 fundo 1280x720, 1 capa grande 448x608 (destaque,
// dupla resolucao) e N capas 224x320. acquire() reusa slot do mesmo
// dono ou o menos recente do tipo; nunca libera, so troca o conteudo
// (quem chama faz updateTexture no id devolvido).
class TextureSlots {
 public:
  explicit TextureSlots(int coverSlots=24);
  // Devolve indice do slot; needsUpload=true se o dono mudou.
  int acquire(TextureSlotKind kind,const std::string& key,
              bool& needsUpload);
  void bindTextureId(int slot,int textureId);
  const TextureSlot& slot(int index) const { return slots_[index]; }
  int size() const { return (int)slots_.size(); }
  std::uint64_t uploads() const { return uploads_; }
 private:
  std::vector<TextureSlot> slots_;
  std::uint64_t tick_=0, uploads_=0;
  std::vector<std::uint64_t> lastUsed_;
};
// Worker unico de wallpaper: pedidos intermediarios sao descartados,
// so o ultimo vale (rolar por 10 jogos nao cria 10 threads nem
// corrompe ponteiro). Modelo do mutex/cond do Metro720, sem thread
// aqui: quem executa e a platform/app com uma thread persistente.
class LatestRequest {
 public:
  void request(const std::string& key);   // substitui o pendente
  bool take(std::string& key);            // worker retira o ultimo
  bool pending() const { return pending_; }
  std::uint64_t dropped() const { return dropped_; }
 private:
  std::string key_; bool pending_=false;
  std::uint64_t dropped_=0;
};
} // namespace metrone
