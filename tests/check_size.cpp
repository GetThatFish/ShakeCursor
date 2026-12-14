#include "../src/settings.h"
#include "../src/cursors.h"
#include <cstdio>
#include <cmath>
int main() {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  DWORD saved=100, bytes=sizeof(saved);
  bool existed=RegGetValueW(HKEY_CURRENT_USER,SettingsKey,L"SizePercent",RRF_RT_REG_DWORD,nullptr,&saved,&bytes)==ERROR_SUCCESS;
  ICONINFO original{}; GetIconInfo(LoadCursorW(nullptr,IDC_ARROW),&original);
  BITMAP b{}; GetObjectW(original.hbmColor,sizeof(b),&b);
  int base=b.bmWidth;
  DeleteObject(original.hbmColor); DeleteObject(original.hbmMask);
  bool ok=true;
  Settings settings;
  Cursors cursors;
  ok &= cursors.capture();
  for(unsigned percent : {50u,100u,150u,200u,300u}) {
    bool pass=settings.setSize(percent);
    Settings reloaded; reloaded.load();
    double scale=reloaded.maxScale();
    pass &= reloaded.sizePercent==percent && scale==3.0*percent/100;
    pass &= cursors.apply(scale);
    ICONINFO info{}; pass &= GetIconInfo(LoadCursorW(nullptr,IDC_ARROW),&info)!=0;
    BITMAP bitmap{}; GetObjectW(info.hbmColor,sizeof(bitmap),&bitmap);
    pass &= bitmap.bmWidth==std::lround(base*scale) && info.xHotspot==std::lround(original.xHotspot*scale);
    std::printf("%s %u%% scale=%.1f actualWidth=%ld saved-and-reloaded\n",pass?"PASS":"FAIL",percent,scale,bitmap.bmWidth);
    ok &= pass;
    DeleteObject(info.hbmColor); DeleteObject(info.hbmMask);
  }
  ok &= cursors.restore();
  if(existed) RegSetKeyValueW(HKEY_CURRENT_USER,SettingsKey,L"SizePercent",REG_DWORD,&saved,sizeof(saved));
  else { HKEY key; if(RegOpenKeyExW(HKEY_CURRENT_USER,SettingsKey,0,KEY_SET_VALUE,&key)==ERROR_SUCCESS) { RegDeleteValueW(key,L"SizePercent"); RegCloseKey(key); } }
  std::printf("RESULT=%s\n",ok?"PASS":"FAIL");
  return ok?0:1;
}
