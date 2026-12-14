#define wWinMain ProductEntry
#include "../src/main.cpp"
#undef wWinMain
#include <cstdio>
#include <vector>

int failures = 0;
void check(bool pass, const char* name) {
  std::printf("%s %s\n", pass ? "PASS" : "FAIL", name);
  if (!pass) ++failures;
}
struct Metrics { int w, h; DWORD x, y; };
Metrics metrics(UINT id) {
  ICONINFO info{};
  GetIconInfo(LoadCursorW(nullptr, MAKEINTRESOURCEW(id)), &info);
  BITMAP bitmap{};
  GetObjectW(info.hbmColor ? info.hbmColor : info.hbmMask, sizeof(bitmap), &bitmap);
  Metrics m{bitmap.bmWidth, info.hbmColor ? bitmap.bmHeight : bitmap.bmHeight / 2,
            info.xHotspot, info.yHotspot};
  if (info.hbmColor) DeleteObject(info.hbmColor);
  if (info.hbmMask) DeleteObject(info.hbmMask);
  return m;
}
bool equal(Metrics a, Metrics b) { return a.w == b.w && a.h == b.h && a.x == b.x && a.y == b.y; }

int wmain(int argc, wchar_t** argv) {
  if (HWND existing = FindWindowW(ClassName, nullptr)) {
    SendMessageW(existing, WM_CLOSE, 0, 0); Sleep(200);
  }
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  std::printf("native smoke; monitors=%d dpi=%u\n", GetSystemMetrics(SM_CMONITORS), GetDpiForSystem());
  for (int kind = 0; kind < 8; ++kind) {
    Gesture detector; bool triggered = false;
    for (int i = 0; i < 125; ++i) {
      double t = i * .016, a = t * 12 * 6.283185307;
      int x = 0, y = 0;
      if (kind == 0) x = int(80 * std::sin(a));
      if (kind == 1) y = int(80 * std::sin(a));
      if (kind == 2) { x = int(80 * std::cos(a)); y = int(80 * std::sin(a)); }
      if (kind == 3) { x = int(80 * std::cos(a)); y = -int(80 * std::sin(a)); }
      if (kind == 4) x = i * 30;
      if (kind == 5) x = i % 2;
      if (kind == 6) { x = i; y = i / 2; }
      triggered |= detector.sample(x, y, 1000 + i * 16);
    }
    const char* names[] = {"horizontal", "vertical", "circle CW", "circle CCW",
                          "straight fast negative", "tiny jitter negative", "slow negative", "stationary negative"};
    check(triggered == (kind < 4), names[kind]);
  }
  constexpr UINT ids[] = {OCR_NORMAL, OCR_IBEAM, OCR_WAIT, OCR_CROSS, OCR_UP,
    OCR_SIZENWSE, OCR_SIZENESW, OCR_SIZEWE, OCR_SIZENS, OCR_SIZEALL, OCR_NO, OCR_HAND, OCR_APPSTARTING};
  std::vector<Metrics> original;
  for (auto id : ids) original.push_back(metrics(id));
  {
    Cursors cursors;
    check(cursors.capture(), "capture native standard cursors");
    check(cursors.apply(3), "apply native scale 3 in current test session");
    for (size_t i = 0; i < original.size(); ++i) {
      auto m = metrics(ids[i]); auto b = original[i];
      std::printf("cursor %u: %dx%d hotspot %lu,%lu -> %dx%d hotspot %lu,%lu\n",
                  ids[i], b.w,b.h,b.x,b.y,m.w,m.h,m.x,m.y);
      check(m.w == b.w * 3 && m.h == b.h * 3 && m.x == b.x * 3 && m.y == b.y * 3,
            "native size and hotspot scale together");
    }
    check(cursors.restore(), "restore API succeeds");
    for (size_t i = 0; i < original.size(); ++i)
      check(equal(metrics(ids[i]), original[i]), "original native dimensions and hotspot restored");
  }
  {
    App animation;
    CURSORINFO ci{}; ci.cbSize = sizeof(ci);
    BOOL cursorOk = GetCursorInfo(&ci);
    std::printf("cursor visible precondition: api=%d flags=%lu\n", cursorOk, ci.flags);
    for (int key : {VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_XBUTTON1,VK_XBUTTON2})
      std::printf("key %d state=%d\n", key, GetAsyncKeyState(key));
    check(animation.cursors.capture(), "animation snapshot");
    animation.active = true;
    animation.started = GetTickCount64() - 200;
    animation.lastTrigger = GetTickCount64();
    check(animation.tick() && animation.scale == 3, "growth reaches peak");
    animation.lastTrigger = GetTickCount64() - 467;
    check(animation.tick() && animation.scale > 1 && animation.scale < 3, "shrink phase");
    animation.lastTrigger = GetTickCount64() - 700;
    check(animation.tick() && !animation.active && animation.scale == 1, "animation stops and restores");
  }
  if (argc > 1) {
    STARTUPINFOW si{}; si.cb = sizeof(si); PROCESS_INFORMATION first{}, second{};
    check(CreateProcessW(argv[1], nullptr, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &first), "launch product");
    Sleep(600);
    DWORD firstCode = 999; GetExitCodeProcess(first.hProcess, &firstCode);
    std::printf("first process after startup=%lu\n", firstCode);
    HWND hwnd = FindWindowW(ClassName, nullptr);
    check(hwnd && !IsWindowVisible(hwnd), "hidden product window, no main UI");
    check(CreateProcessW(argv[1], nullptr, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &second), "launch second instance");
    check(WaitForSingleObject(second.hProcess, 2000) == WAIT_OBJECT_0, "second instance exits");
    DWORD code = 999; GetExitCodeProcess(second.hProcess, &code);
    check(code == 0, "second instance clean exit");
    CloseHandle(second.hThread); CloseHandle(second.hProcess);
    if (hwnd) SendMessageW(hwnd, RegisterWindowMessageW(L"TaskbarCreated"), 0, 0);
    check(WaitForSingleObject(first.hProcess, 200) == WAIT_TIMEOUT, "tray recreation path keeps app alive");
    if (hwnd) PostMessageW(hwnd, WM_CLOSE, 0, 0);
    check(WaitForSingleObject(first.hProcess, 3000) == WAIT_OBJECT_0, "normal close exits");
    CloseHandle(first.hThread); CloseHandle(first.hProcess);
  }
  std::printf("FAILURES=%d\n", failures);
  return failures ? 1 : 0;
}

