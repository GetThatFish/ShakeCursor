#include "../src/settings.h"
#include <cstdio>
int main() {
  DWORD saved = 0, bytes = sizeof(saved);
  bool existed = RegGetValueW(HKEY_CURRENT_USER, SettingsKey, L"WaitPercent",
    RRF_RT_REG_DWORD, nullptr, &saved, &bytes) == ERROR_SUCCESS;
  unsigned expected[] = {0, 67, 134, 200, 267};
  bool ok = true;
  Settings settings;
  for (unsigned i = 0; i < 5; ++i) {
    bool written = settings.setWait(i * 25);
    Settings reloaded; reloaded.load();
    bool pass = written && reloaded.waitPercent == i * 25 && reloaded.holdMs() == expected[i];
    std::printf("%s wait %u%% = %u ms, persists after reload\n",pass?"PASS":"FAIL",i*25,reloaded.holdMs());
    ok &= pass;
  }
  ok &= !settings.setWait(30) && !settings.setWait(125);
  if(existed) RegSetKeyValueW(HKEY_CURRENT_USER,SettingsKey,L"WaitPercent",REG_DWORD,&saved,sizeof(saved));
  else { HKEY key; if(RegOpenKeyExW(HKEY_CURRENT_USER,SettingsKey,0,KEY_SET_VALUE,&key)==ERROR_SUCCESS) { RegDeleteValueW(key,L"WaitPercent"); RegCloseKey(key); } }
  std::printf("RESULT=%s\n",ok?"PASS":"FAIL");
  return ok?0:1;
}
