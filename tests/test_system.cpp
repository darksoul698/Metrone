// Testes do estagio 2 (telas originais via XAM): roteamento do menu
// de Configuracoes e stub que falha fechado. Sem xsdk/console.
#include <cstdio>
#include <string>
#include "system/settings_menu.h"
#include "system/system_ui.h"
#include "ui/screens.h"
using namespace metrone;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALHOU %s:%d %s\n", \
  __FILE__, __LINE__, #c); failures++; } } while (0)
int main() {
  // Menu tem Atualizar biblioteca e os dois itens originais
  const auto& items = settingsItems();
  CHECK(items.size() == 7);
  CHECK(items[3].action == SettingsAction::RefreshLibrary);
  CHECK(items[4].action == SettingsAction::Network);
  CHECK(items[5].label.find("original") != std::string::npos);
  CHECK(items[6].action == SettingsAction::OriginalDashboard);
  // Roteamento: item certo chama a funcao certa do fake
  FakeSystemUi fake; SystemUiResult r;
  CHECK(activateSettingsItem(5, fake, r) ==
        SettingsAction::ConsoleSettingsOriginal);
  CHECK(r == SystemUiResult::Ok);
  CHECK(activateSettingsItem(6, fake, r) ==
        SettingsAction::OriginalDashboard);
  CHECK(fake.calls.size() == 2);
  CHECK(fake.calls[0] == "original-settings");
  CHECK(fake.calls[1] == "original-dashboard");
  // Item proprio nao chama o sistema; indice fora nao faz nada
  CHECK(activateSettingsItem(0, fake, r) == SettingsAction::Appearance);
  CHECK(activateSettingsItem(99, fake, r) == SettingsAction::None);
  CHECK(activateSettingsItem(-1, fake, r) == SettingsAction::None);
  CHECK(fake.calls.size() == 2);
  // Stub sem xsdk: Unsupported em tudo, sem crash
  StubSystemUi stub; std::string out;
  CHECK(stub.showSignin(0) == SystemUiResult::Unsupported);
  CHECK(stub.showKeyboard("t", "x", out) ==
        SystemUiResult::Unsupported);
  CHECK(stub.showMessageBox("t", "b") == SystemUiResult::Unsupported);
  CHECK(stub.showDeviceSelector(0) == SystemUiResult::Unsupported);
  CHECK(stub.openOriginalSettings() == SystemUiResult::Unsupported);
  CHECK(stub.openOriginalDashboard() == SystemUiResult::Unsupported);
  // Navegacao: A no item original gera settingsActivate; rede abre
  // tela propria; foco nao passa do ultimo item
  NavState nav; nav.screen = Screen::Settings; nav.settingsIndex = 5;
  PadState pad; pad.a = true;
  NavResult res = navigate(nav, pad, {1}, 1);
  CHECK(res.settingsActivate == 5);
  CHECK(nav.screen == Screen::Settings);
  nav.settingsIndex = 4;
  navigate(nav, PadState{}, {1}, 1);  // solta o A (borda nova)
  res = navigate(nav, pad, {1}, 1);
  CHECK(nav.screen == Screen::Network);
  CHECK(res.settingsActivate == -1);
  nav.screen = Screen::Settings; nav.settingsIndex = 6;
  PadState down; down.down = true;
  navigate(nav, down, {1}, 1);
  CHECK(nav.settingsIndex == 6);
  // Ordinais confirmados x nao confirmados
  CHECK(xam_ordinals::kShowSigninUI == 0x2bc);
  CHECK(xam_ordinals::kShowKeyboardUI == 0x2c1);
  CHECK(xam_ordinals::kShowMessageBoxUIEx == 0x2dc);
  CHECK(xam_ordinals::kShowDeviceSelectorUI == -1);
  if (failures == 0) std::printf("testes system/XAM passaram\n");
  return failures ? 1 : 0;
}
