#pragma once
// Estagio 2: chamar telas ORIGINAIS do console via XAM, em vez de
// reimplementar tudo. Mapa completo e confianca por tela em
// docs/XAM-CONFIG.md. A logica portavel so conhece esta interface;
// a implementacao real (imports xam.xex por ordinal) vive atras do
// xsdk. Sem xsdk, StubSystemUi falha fechado: retorna Unsupported,
// nunca crash, nunca finge que abriu.
#include <string>
#include <vector>
namespace metrone {
enum class SystemUiResult { Ok, Unsupported, Cancelled, Failed };
// Ordinais xam.xex confirmados na extracao do Series360
// (series360-clone-visual/extracao/IMPORTS.md). -1 = nao confirmado:
// NAO chamar ordinal chutado (vira salto p/ ponteiro nulo).
namespace xam_ordinals {
constexpr int kShowSigninUI = 0x2bc;      // confirmado (importado)
constexpr int kShowKeyboardUI = 0x2c1;    // confirmado (importado)
constexpr int kShowMessageBoxUIEx = 0x2dc;// confirmado (importado)
constexpr int kShowDeviceSelectorUI = -1; // existe; ordinal a confirmar
constexpr int kShowFriendsUI = -1;        // idem (guia/XAM)
constexpr int kShowAchievementsUI = -1;   // idem
constexpr int kShowGamerCardUI = -1;      // idem
} // namespace xam_ordinals
struct ISystemUi {
  virtual ~ISystemUi() = default;
  // Telas modais do sistema: bloqueiam e retornam ao Metrone.
  virtual SystemUiResult showSignin(int userIndex) = 0;
  virtual SystemUiResult showKeyboard(const std::string& title,
                                      const std::string& initial,
                                      std::string& outText) = 0;
  virtual SystemUiResult showMessageBox(const std::string& title,
                                        const std::string& body) = 0;
  virtual SystemUiResult showDeviceSelector(int userIndex) = 0;
  // Saida para a dash original: NAO retorna ao processo atual.
  // openOriginalSettings = dash original (o usuario navega ate
  // Configuracoes; nao ha rota direta confirmada p/ a tela).
  virtual SystemUiResult openOriginalSettings() = 0;
  virtual SystemUiResult openOriginalDashboard() = 0;
};
// Implementacao padrao enquanto o backend xsdk nao existe.
class StubSystemUi : public ISystemUi {
 public:
  SystemUiResult showSignin(int) override;
  SystemUiResult showKeyboard(const std::string&, const std::string&,
                              std::string&) override;
  SystemUiResult showMessageBox(const std::string&,
                                const std::string&) override;
  SystemUiResult showDeviceSelector(int) override;
  SystemUiResult openOriginalSettings() override;
  SystemUiResult openOriginalDashboard() override;
};
// Fake p/ testes: registra chamadas em ordem, resultado configuravel.
class FakeSystemUi : public ISystemUi {
 public:
  std::vector<std::string> calls;
  SystemUiResult result = SystemUiResult::Ok;
  SystemUiResult showSignin(int) override;
  SystemUiResult showKeyboard(const std::string&, const std::string&,
                              std::string& out) override;
  SystemUiResult showMessageBox(const std::string&,
                                const std::string&) override;
  SystemUiResult showDeviceSelector(int) override;
  SystemUiResult openOriginalSettings() override;
  SystemUiResult openOriginalDashboard() override;
};
} // namespace metrone
