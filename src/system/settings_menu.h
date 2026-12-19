#pragma once
// Itens do menu Configuracoes e roteamento. Itens proprios do
// Metrone ficam no Metrone; itens "original" chamam ISystemUi
// (estagio 2, docs/XAM-CONFIG.md).
#include <string>
#include <vector>
#include "system/system_ui.h"
namespace metrone {
enum class SettingsAction {
  None, Appearance, Layout, Assets, RefreshLibrary, Network,
  ConsoleSettingsOriginal, OriginalDashboard
};
struct SettingsItem { std::string label; SettingsAction action; };
const std::vector<SettingsItem>& settingsItems();
// Executa item: acoes originais chamam o ISystemUi; acoes proprias
// retornam a acao p/ a navegacao tratar. Indice fora = None.
SettingsAction activateSettingsItem(int index, ISystemUi& systemUi,
                                    SystemUiResult& uiResult);
} // namespace metrone
