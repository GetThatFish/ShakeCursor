#include <windows.h>
#include <cstdio>
#include <vector>
#include "../src/cursors.h"
#include "../src/cursor_image.h"

bool save(HCURSOR cursor, const wchar_t* path, int expected, DWORD hx, DWORD hy) {
  ICONINFO info{};
  if (!cursor || !GetIconInfo(cursor, &info)) return false;
  BITMAP b{}; GetObjectW(info.hbmColor, sizeof(b), &b);
  bool ok=b.bmWidth==expected && b.bmHeight==expected && info.xHotspot==hx && info.yHotspot==hy;
  std::printf("size=%ldx%ld hotspot=%lu,%lu %s\n",b.bmWidth,b.bmHeight,info.xHotspot,info.yHotspot,ok?"PASS":"FAIL");
  BITMAPINFO bi{}; bi.bmiHeader.biSize=40; bi.bmiHeader.biWidth=b.bmWidth;
  bi.bmiHeader.biHeight=-b.bmHeight; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32;
  std::vector<BYTE> pixels(b.bmWidth*b.bmHeight*4);
  HDC dc=GetDC(nullptr); GetDIBits(dc,info.hbmColor,0,b.bmHeight,pixels.data(),&bi,DIB_RGB_COLORS); ReleaseDC(nullptr,dc);
  FILE* f=_wfopen(path,L"wb");
  if(f) { fwrite(pixels.data(),1,pixels.size(),f); fclose(f); } else ok=false;
  DeleteObject(info.hbmColor); DeleteObject(info.hbmMask);
  return ok;
}
int main() {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  Cursors imaging;
  HCURSOR source=loadLargeCursor(L"Arrow");
  bool ok=save(source,L"work/quality-source.bgra",128,48,35);
  HCURSOR old=static_cast<HCURSOR>(CopyImage(LoadCursorW(nullptr,IDC_ARROW),IMAGE_CURSOR,144,144,0));
  ok &= save(old,L"work/quality-old.bgra",144,54,39);
  HCURSOR improved=resampleCursor(source,144,144,54,39);
  ok &= save(improved,L"work/quality-new.bgra",144,54,39);
  if(source)DestroyCursor(source); if(old)DestroyCursor(old); if(improved)DestroyCursor(improved);
  for (auto name : {L"Arrow",L"IBeam",L"Crosshair",L"UpArrow",L"SizeNWSE",L"SizeNESW",L"SizeWE",L"SizeNS",L"SizeAll",L"No",L"Hand"}) {
    auto large=loadLargeCursor(name); auto frame=large?resampleCursor(large,144,144,54,39):nullptr;
    std::wprintf(L"%ls high-resolution frame: %ls\n",name,frame?L"PASS":L"FAIL");
    ok &= frame!=nullptr;
    if(frame)DestroyCursor(frame); if(large)DestroyCursor(large);
  }
  std::printf("RESULT=%s\n",ok?"PASS":"FAIL");
  return ok?0:1;
}
