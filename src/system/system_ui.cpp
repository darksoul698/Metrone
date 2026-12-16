#include "system/system_ui.h"
namespace metrone {
// TODO(xsdk): backend real importa xam.xex por ordinal (ver
// xam_ordinals) via mecanismo de imports do xsdk; telas modais
// exigem overlapped/estado e pausar o desenho enquanto o SystemUI
// esta aberto (notificacao kXNotificationSystemUI). Ate la, stub.
SystemUiResult StubSystemUi::showSignin(int) {
  return SystemUiResult::Unsupported; }
SystemUiResult StubSystemUi::showKeyboard(const std::string&,
    const std::string&, std::string&) {
  return SystemUiResult::Unsupported; }
SystemUiResult StubSystemUi::showMessageBox(const std::string&,
    const std::string&) { return SystemUiResult::Unsupported; }
SystemUiResult StubSystemUi::showDeviceSelector(int) {
  return SystemUiResult::Unsupported; }
SystemUiResult StubSystemUi::openOriginalSettings() {
  return SystemUiResult::Unsupported; }
SystemUiResult StubSystemUi::openOriginalDashboard() {
  return SystemUiResult::Unsupported; }
SystemUiResult FakeSystemUi::showSignin(int) {
  calls.push_back("signin"); return result; }
SystemUiResult FakeSystemUi::showKeyboard(const std::string&,
    const std::string& initial, std::string& out) {
  calls.push_back("keyboard"); out = initial; return result; }
SystemUiResult FakeSystemUi::showMessageBox(const std::string&,
    const std::string&) { calls.push_back("messagebox"); return result; }
SystemUiResult FakeSystemUi::showDeviceSelector(int) {
  calls.push_back("device"); return result; }
SystemUiResult FakeSystemUi::openOriginalSettings() {
  calls.push_back("original-settings"); return result; }
SystemUiResult FakeSystemUi::openOriginalDashboard() {
  calls.push_back("original-dashboard"); return result; }
} // namespace metrone
