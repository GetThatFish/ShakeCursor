#define wWinMain ProductEntry
#include "../src/main.cpp"
#undef wWinMain

#include "../src/cursor_image.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
int gFailures = 0;

void check(bool pass, const char* name) {
  std::printf("%s %s\n", pass ? "PASS" : "FAIL", name);
  if (!pass) ++gFailures;
}

bool readCursorPixels(HCURSOR cursor, int& width, int& height, DWORD& hx, DWORD& hy, std::vector<BYTE>& pixels) {
  ICONINFO info{};
  if (!cursor || !GetIconInfo(cursor, &info)) return false;
  BITMAP bm{};
  const bool ok = info.hbmColor && GetObjectW(info.hbmColor, sizeof(bm), &bm) != 0;
  if (ok) {
    width = bm.bmWidth;
    height = bm.bmHeight;
    hx = info.xHotspot;
    hy = info.yHotspot;
    pixels.assign(static_cast<size_t>(width) * height * 4, 0);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC dc = GetDC(nullptr);
    const int lines = GetDIBits(dc, info.hbmColor, 0, height, pixels.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    if (lines != height) {
      DeleteObject(info.hbmColor);
      if (info.hbmMask) DeleteObject(info.hbmMask);
      return false;
    }
  }
  if (info.hbmColor) DeleteObject(info.hbmColor);
  if (info.hbmMask) DeleteObject(info.hbmMask);
  return ok;
}

HCURSOR createSyntheticCursor() {
  constexpr int w = 16, h = 16;
  BITMAPINFO bi{};
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth = w;
  bi.bmiHeader.biHeight = -h;
  bi.bmiHeader.biPlanes = 1;
  bi.bmiHeader.biBitCount = 32;
  bi.bmiHeader.biCompression = BI_RGB;
  void* bits = nullptr;
  HDC dc = GetDC(nullptr);
  HBITMAP color = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
  ReleaseDC(nullptr, dc);
  if (!color || !bits) {
    if (color) DeleteObject(color);
    return nullptr;
  }
  auto* px = static_cast<BYTE*>(bits);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      BYTE* p = px + (y * w + x) * 4;
      if (x < 4 || y < 4) {
        p[0] = 0; p[1] = 0; p[2] = 255; p[3] = 0;
      } else if (x >= 8 && y >= 8) {
        p[0] = 240; p[1] = 240; p[2] = 240; p[3] = 255;
      } else {
        p[0] = 254; p[1] = 254; p[2] = 254; p[3] = 20;
      }
    }
  }
  std::vector<BYTE> maskBits(static_cast<size_t>((w + 15) / 16) * 2 * h, 0);
  HBITMAP mask = CreateBitmap(w, h, 1, 1, maskBits.data());
  ICONINFO ii{};
  ii.fIcon = FALSE;
  ii.xHotspot = 8;
  ii.yHotspot = 8;
  ii.hbmColor = color;
  ii.hbmMask = mask;
  HCURSOR cursor = mask ? CreateIconIndirect(&ii) : nullptr;
  DeleteObject(color);
  if (mask) DeleteObject(mask);
  return cursor;
}

int gCallIndex = 0;
int gFailAtCall = -1;
bool gForceFailAll = false;
BOOL gReloadResult = TRUE;

BOOL WINAPI mockSetSystemCursor(HCURSOR hcur, DWORD) {
  const int index = gCallIndex++;
  if (!gForceFailAll && (gFailAtCall < 0 || index < gFailAtCall)) {
    DestroyCursor(hcur);
    return TRUE;
  }
  return FALSE;
}

BOOL mockReloadSystemCursors() {
  return gReloadResult;
}

void testKeyStateMask() {
  check(!isKeyDownState(0), "T-P0-1 idle state 0x0000 does not trigger reset");
  check(!isKeyDownState(0x0001), "T-P0-1 sticky bit 0x0001 does not trigger reset");
  check(isKeyDownState(static_cast<SHORT>(0x8000)), "T-P0-1 pressed bit 0x8000 triggers reset");
  check(isKeyDownState(static_cast<SHORT>(0x8001)), "T-P0-1 pressed+sticky 0x8001 triggers reset");
}

void testAlphaPipeline() {
  Cursors imagingLifetime;
  HCURSOR synthetic = createSyntheticCursor();
  check(synthetic != nullptr, "T-P0-2 create synthetic Straight BGRA cursor");
  if (!synthetic) return;

  HCURSOR resampled = resampleCursor(synthetic, 24, 24, 12, 12);
  DestroyCursor(synthetic);
  check(resampled != nullptr, "T-P0-2 resample synthetic cursor 16->24");
  if (!resampled) return;

  int w = 0, h = 0;
  DWORD hx = 0, hy = 0;
  std::vector<BYTE> out;
  const bool readOk = readCursorPixels(resampled, w, h, hx, hy, out);
  DestroyCursor(resampled);
  check(readOk && w == 24 && h == 24 && hx == 12 && hy == 12, "T-P0-2 output dimensions and hotspot");
  if (!readOk) return;

  bool zeroRgbWhenAlphaZero = true;
  bool brightSemiEdgeOk = true;
  int brightSemiEdgeCount = 0;
  bool opaqueInteriorOk = true;
  int opaqueInteriorCount = 0;

  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const size_t idx = (static_cast<size_t>(y) * w + x) * 4;
      const int b = out[idx], g = out[idx + 1], r = out[idx + 2], a = out[idx + 3];
      if (a == 0 && (b != 0 || g != 0 || r != 0)) zeroRgbWhenAlphaZero = false;
      if (y >= 10 && y <= 20 && x >= 7 && x <= 10 && a > 0 && a < 255) {
        ++brightSemiEdgeCount;
        if (r < 235 || g < 235 || b < 235 || std::abs(r - b) > 3) brightSemiEdgeOk = false;
      }
      if (x >= 16 && x <= 21 && y >= 16 && y <= 21) {
        ++opaqueInteriorCount;
        if (a != 255 || std::abs(r - 240) > 1 || std::abs(g - 240) > 1 || std::abs(b - 240) > 1) {
          opaqueInteriorOk = false;
        }
      }
    }
  }
  check(zeroRgbWhenAlphaZero, "T-P0-2 transparent pixels zeroed (no dirty RGB leak)");
  check(brightSemiEdgeCount > 0 && brightSemiEdgeOk, "T-P0-2 bright semi-transparent edge preserved without dark halo");
  check(opaqueInteriorCount > 0 && opaqueInteriorOk, "T-P0-2 opaque interior RGB accurate within 1");

  int realTested = 0;
  bool realOk = true;
  for (const wchar_t* name : {L"Arrow", L"Hand", L"IBeam"}) {
    HCURSOR large = loadLargeCursor(name);
    if (!large) continue;
    for (int target : {144, 432}) {
      HCURSOR frame = resampleCursor(large, target, target, 0, 0);
      if (!frame) { realOk = false; continue; }
      int rw = 0, rh = 0;
      DWORD rhx = 0, rhy = 0;
      std::vector<BYTE> rpx;
      if (!readCursorPixels(frame, rw, rh, rhx, rhy, rpx) || rw != target || rh != target) {
        realOk = false;
      } else {
        for (size_t i = 0; i + 3 < rpx.size(); i += 4) {
          if (rpx[i + 3] == 0 && (rpx[i] != 0 || rpx[i + 1] != 0 || rpx[i + 2] != 0)) {
            realOk = false;
            break;
          }
        }
      }
      DestroyCursor(frame);
    }
    DestroyCursor(large);
    ++realTested;
  }
  check(realTested > 0 && realOk, "T-P0-2 real installed 32bpp cursors resample cleanly at 144 and 432");
}

void testFailureLeakAndKeepAlive() {
  {
    Cursors cursors;
    cursors.setApiHooks(&mockSetSystemCursor, &mockReloadSystemCursors);
    check(cursors.capture(), "T-P0-3 capture cursors for leak test");

    gForceFailAll = false;
    gFailAtCall = 1;
    gReloadResult = FALSE;

    gCallIndex = 0;
    check(!cursors.apply(2.0), "T-P0-3 warm-up apply failure returns false");
    check(cursors.hasPendingRestore(), "T-P0-3 pending restore preserved when restore fails");

    const HANDLE proc = GetCurrentProcess();
    const DWORD gdiBefore = GetGuiResources(proc, GR_GDIOBJECTS);
    const DWORD userBefore = GetGuiResources(proc, GR_USEROBJECTS);

    bool allFailedCleanly = true;
    for (int i = 0; i < 200; ++i) {
      gCallIndex = 0;
      if (cursors.apply(2.0)) allFailedCleanly = false;
    }

    const DWORD gdiAfter = GetGuiResources(proc, GR_GDIOBJECTS);
    const DWORD userAfter = GetGuiResources(proc, GR_USEROBJECTS);
    std::printf("INFO handles before(GDI=%lu,USER=%lu) after(GDI=%lu,USER=%lu)\n",
                gdiBefore, userBefore, gdiAfter, userAfter);
    check(allFailedCleanly && cursors.hasPendingRestore(), "T-P0-3 200 failure cycles behave consistently");
    check(gdiAfter == gdiBefore, "T-P0-3 zero GDI object leak across 200 failure cycles");
    check(userAfter == userBefore, "T-P0-3 zero USER object leak across 200 failure cycles");

    gFailAtCall = -1;
    gReloadResult = TRUE;
    gCallIndex = 0;
    check(cursors.restore() && !cursors.hasPendingRestore(), "T-P0-3 restore succeeds once failure clears");
  }

  constexpr wchar_t TestClass[] = L"ShakeCursor.P0Test";
  const HINSTANCE inst = GetModuleHandleW(nullptr);
  WNDCLASSW wc{};
  wc.hInstance = inst;
  wc.lpszClassName = TestClass;
  wc.lpfnWndProc = windowProc;
  const ATOM reg = RegisterClassW(&wc);
  check(reg != 0, "T-P0-3 register test window class");
  if (!reg) return;

  App app;
  app.cursors.setApiHooks(&mockSetSystemCursor, &mockReloadSystemCursors);
  HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, TestClass, L"ShakeCursorP0Test", WS_POPUP,
                              0, 0, 0, 0, nullptr, nullptr, inst, &app);
  check(hwnd != nullptr, "T-P0-3 create hidden window");
  if (hwnd) {
    gForceFailAll = false;
    gFailAtCall = 1;
    gReloadResult = FALSE;

    check(app.cursors.capture(), "T-P0-3 app capture cursors");
    app.active = true;
    app.started = GetTickCount64() - 100;
    app.lastTrigger = GetTickCount64();

    for (int i = 0; i < 5; ++i) {
      gCallIndex = 0;
      SendMessageW(hwnd, WM_TIMER, Timer, 0);
    }

    MSG msg{};
    const BOOL hasQuit = PeekMessageW(&msg, nullptr, WM_QUIT, WM_QUIT, PM_NOREMOVE);
    check(IsWindow(hwnd) != FALSE && !hasQuit, "T-P0-3 window stays alive without WM_QUIT on WM_TIMER failure");
    check(!app.active && app.cursors.hasPendingRestore(), "T-P0-3 animation resets and keeps pending restore");

    gFailAtCall = -1;
    gReloadResult = TRUE;
    gCallIndex = 0;
    SendMessageW(hwnd, WM_TIMER, Timer, 0);
    check(!app.cursors.hasPendingRestore(), "T-P0-3 deferred auto-restore clears pending state when unblocked");

    DestroyWindow(hwnd);
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {}
  }
  UnregisterClassW(TestClass, inst);
}
}

int main() {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  testKeyStateMask();
  testAlphaPipeline();
  testFailureLeakAndKeepAlive();
  std::printf("FAILURES=%d\n", gFailures);
  return gFailures ? 1 : 0;
}
