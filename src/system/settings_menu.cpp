#include "system/settings_menu.h"
namespace metrone {
const std::vector<SettingsItem>& settingsItems() {
  static const std::vector<SettingsItem> items = {
    {"Aparencia", SettingsAction::Appearance},
    {"Grade e fileiras", SettingsAction::Layout},
    {"Fontes e faixas", SettingsAction::Assets},
    {"Atualizar biblioteca", SettingsAction::RefreshLibrary},
    {"Rede", SettingsAction::Network},
    {"Configuracoes do console (original)",
     SettingsAction::ConsoleSettingsOriginal},
    {"Abrir dash original", SettingsAction::OriginalDashboard},
  };
  return items;
}
SettingsAction activateSettingsItem(int index, ISystemUi& ui,
                                    SystemUiResult& uiResult) {
  uiResult = SystemUiResult::Ok;
  const auto& items = settingsItems();
  if (index < 0 || index >= (int)items.size())
    return SettingsAction::None;
  SettingsAction a = items[index].action;
  if (a == SettingsAction::ConsoleSettingsOriginal)
    uiResult = ui.openOriginalSettings();
  else if (a == SettingsAction::OriginalDashboard)
    uiResult = ui.openOriginalDashboard();
  return a;
}
} // namespace metrone
