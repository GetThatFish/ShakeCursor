#include <windows.h>
#include <shellapi.h>
#include <algorithm>
#include "cursors.h"
#include "gesture.h"
#include "animation.h"
#include "settings.h"

namespace {
constexpr wchar_t ClassName[] = L"ShakeCursor.Desktop";
constexpr UINT TrayMessage = WM_APP + 1;
constexpr UINT ExitCommand = 100;
constexpr UINT StartupCommand = 101;
constexpr UINT WaitCommand = 200;
constexpr UINT SizeCommand = 300;
constexpr unsigned SizeOptions[] = {50, 100, 150, 200, 300};
constexpr UINT_PTR Timer = 1;

constexpr bool isKeyDownState(SHORT state) {
  return (static_cast<unsigned short>(state) & 0x8000u) != 0;
}

struct App {
  HWND window = nullptr;
  HICON icon = nullptr;
  UINT taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
  Gesture gesture;
  Cursors cursors;
  Settings settings;
  bool active = false, menuOpen = false;
  ULONGLONG started = 0, lastTrigger = 0;
  double scale = 1, startScale = 1;
  bool shrinking = false;
  double shrinkFrom = 3;

  bool reset() {
    gesture.reset(); active = false; shrinking = false; scale = 1;
    return cursors.restore();
  }

  bool addTray() {
    NOTIFYICONDATAW nid{}; nid.cbSize = sizeof(nid);
    nid.hWnd = window; nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = TrayMessage; nid.hIcon = icon;
    lstrcpyW(nid.szTip, L"ShakeCursor — 甩动放大光标");
    if (!Shell_NotifyIconW(NIM_ADD, &nid) && !Shell_NotifyIconW(NIM_MODIFY, &nid)) return false;
    nid.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &nid);
    return true;
  }

  void menu() {
    reset(); menuOpen = true;
    HMENU popup = CreatePopupMenu();
    if (popup) {
      AppendMenuW(popup, MF_STRING | MF_GRAYED, 0, L"快速甩动或打圈，临时放大光标");
      HMENU waitMenu = CreatePopupMenu();
      if (waitMenu) {
        constexpr const wchar_t* labels[] = {L"0%", L"25%", L"50%", L"75%", L"100%"};
        for (UINT i = 0; i < 5; ++i) AppendMenuW(waitMenu, MF_STRING, WaitCommand + i, labels[i]);
        CheckMenuRadioItem(waitMenu, WaitCommand, WaitCommand + 4,
                          WaitCommand + settings.waitPercent / 25, MF_BYCOMMAND);
        AppendMenuW(popup, MF_POPUP, reinterpret_cast<UINT_PTR>(waitMenu), L"缩小前等待");
      }
      HMENU sizeMenu = CreatePopupMenu();
      if (sizeMenu) {
        constexpr const wchar_t* labels[] = {L"50%", L"100%", L"150%", L"200%", L"300%"};
        for (UINT i = 0; i < 5; ++i) {
          AppendMenuW(sizeMenu, MF_STRING, SizeCommand + i, labels[i]);
          if (settings.sizePercent == SizeOptions[i])
            CheckMenuRadioItem(sizeMenu, SizeCommand, SizeCommand + 4, SizeCommand + i, MF_BYCOMMAND);
        }
        AppendMenuW(popup, MF_POPUP, reinterpret_cast<UINT_PTR>(sizeMenu), L"最大放大尺寸");
      }
      AppendMenuW(popup, MF_STRING | (settings.startup ? MF_CHECKED : MF_UNCHECKED),
                  StartupCommand, L"开机自启动");
      AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
      AppendMenuW(popup, MF_STRING, ExitCommand, L"退出");
      POINT point{}; GetCursorPos(&point);
      SetForegroundWindow(window);
      const UINT command = TrackPopupMenu(popup, TPM_RETURNCMD | TPM_RIGHTBUTTON,
                                          point.x, point.y, 0, window, nullptr);
      DestroyMenu(popup);
      PostMessageW(window, WM_NULL, 0, 0);
      if (command == ExitCommand) PostMessageW(window, WM_CLOSE, 0, 0);
      if (command >= WaitCommand && command <= WaitCommand + 4 &&
          !settings.setWait((command - WaitCommand) * 25))
        MessageBoxW(window, L"无法保存等待时间。", L"ShakeCursor", MB_OK | MB_ICONERROR);
      if (command == StartupCommand && !settings.setStartup(!settings.startup))
        MessageBoxW(window, L"无法更新自启动设置。", L"ShakeCursor", MB_OK | MB_ICONERROR);
      if (command >= SizeCommand && command <= SizeCommand + 4 &&
          !settings.setSize(SizeOptions[command - SizeCommand]))
        MessageBoxW(window, L"无法保存最大放大尺寸。", L"ShakeCursor", MB_OK | MB_ICONERROR);
    }
    gesture.reset(); menuOpen = false;
  }

  bool tick() {
    bool button = false;
    for (int key : {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2})
      button |= isKeyDownState(GetAsyncKeyState(key));
    CURSORINFO info{}; info.cbSize = sizeof(info);
    POINT point{};
    if (button || menuOpen || !GetCursorInfo(&info) ||
        !(info.flags & CURSOR_SHOWING) || !GetCursorPos(&point)) return reset();
    if (!active && cursors.hasPendingRestore() && !cursors.restore()) return false;
    const auto now = GetTickCount64();
    const unsigned hold = settings.holdMs();
    if (gesture.sample(point.x, point.y, now)) {
      if (!active) {
        if (!cursors.capture()) { reset(); return false; }
        active = true; started = now; startScale = 1;
      } else if (shrinking) {
        started = now; startScale = scale;
      }
      shrinking = false;
      lastTrigger = now;
    }
    if (!active) return true;
    if (now - lastTrigger >= hold + ShrinkMs) return reset();
    if (now - lastTrigger > hold) {
      if (!shrinking) { shrinking = true; shrinkFrom = scale; }
      const double t = double(now - lastTrigger - hold) / ShrinkMs;
      scale = shrinkFrom - (shrinkFrom - 1) * shrinkProgress(t);
    } else {
      const double t = std::min(1.0, (now - started) / 150.0);
      const double inverse = 1 - t;
      scale = startScale + (settings.maxScale() - startScale) * (1 - inverse * inverse * inverse);
    }
    if (!cursors.apply(scale)) { reset(); return false; }
    return true;
  }
};

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
  auto* app = reinterpret_cast<App*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  if (message == WM_NCCREATE) {
    app = static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
    app->window = hwnd;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
  }
  if (!app) return DefWindowProcW(hwnd, message, wp, lp);
  if (message == app->taskbarCreated && app->taskbarCreated) {
    if (!app->addTray()) PostMessageW(hwnd, WM_CLOSE, 0, 0);
    return 0;
  }
  switch (message) {
    case WM_TIMER:
      if (wp == Timer) app->tick();
      return 0;
    case WM_INPUT: {
      RAWINPUT input{}; UINT bytes = sizeof(input);
      if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lp), RID_INPUT, &input,
                          &bytes, sizeof(RAWINPUTHEADER)) != UINT(-1) &&
          input.header.dwType == RIM_TYPEMOUSE &&
          (input.data.mouse.usButtonFlags & (RI_MOUSE_LEFT_BUTTON_DOWN |
           RI_MOUSE_RIGHT_BUTTON_DOWN | RI_MOUSE_MIDDLE_BUTTON_DOWN |
           RI_MOUSE_BUTTON_4_DOWN | RI_MOUSE_BUTTON_5_DOWN))) app->reset();
      return DefWindowProcW(hwnd, message, wp, lp);
    }
    case TrayMessage:
      if (LOWORD(lp) == WM_CONTEXTMENU) app->menu();
      return 0;
    case WM_SETTINGCHANGE:
      app->gesture.reset(); app->active = false; app->shrinking = false; app->scale = 1;
      app->cursors.settingsChanged();
      return 0;
    case WM_DISPLAYCHANGE: app->reset(); return 0;
    case WM_POWERBROADCAST: app->reset(); return TRUE;
    case WM_QUERYENDSESSION: app->reset(); return TRUE;
    case WM_ENDSESSION: if (wp) DestroyWindow(hwnd); return 0;
    case WM_CLOSE: app->reset(); DestroyWindow(hwnd); return 0;
    case WM_DESTROY: {
      KillTimer(hwnd, Timer); app->reset();
      NOTIFYICONDATAW nid{}; nid.cbSize = sizeof(nid); nid.hWnd = hwnd; nid.uID = 1;
      Shell_NotifyIconW(NIM_DELETE, &nid);
      PostQuitMessage(0); return 0;
    }
  }
  return DefWindowProcW(hwnd, message, wp, lp);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
  HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\ShakeCursor.SingleInstance");
  if (!mutex) return 1;
  if (GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(mutex); return 0; }
  App app;
  app.settings.load();
  app.icon = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON,
    GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
  WNDCLASSW wc{}; wc.hInstance = instance; wc.lpszClassName = ClassName;
  wc.lpfnWndProc = windowProc;
  int result = 1;
  if (RegisterClassW(&wc)) {
    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, ClassName, L"ShakeCursor", WS_POPUP,
      0, 0, 0, 0, nullptr, nullptr, instance, &app);
    if (hwnd) {
      RAWINPUTDEVICE device{0x01, 0x02, RIDEV_INPUTSINK, hwnd};
      // Observe buttons without suppressing normal input; the timer samples movement.
      if (app.icon && RegisterRawInputDevices(&device, 1, sizeof(device)) &&
          app.addTray() && SetTimer(hwnd, Timer, 16, nullptr)) {
        if (!app.settings.setStartup(app.settings.startup))
          MessageBoxW(hwnd, L"无法保存开机自启动设置，可在托盘菜单重试。", L"ShakeCursor", MB_OK | MB_ICONERROR);
        MSG msg{}; BOOL received;
        while ((received = GetMessageW(&msg, nullptr, 0, 0)) > 0) {
          TranslateMessage(&msg); DispatchMessageW(&msg);
        }
        result = received == 0 ? 0 : 1;
      } else {
        MessageBoxW(nullptr, L"无法初始化托盘或鼠标监测。", L"ShakeCursor", MB_OK | MB_ICONERROR);
      }
      if (IsWindow(hwnd)) DestroyWindow(hwnd);
    }
  }
  app.reset();
  if (app.icon) DestroyIcon(app.icon);
  CloseHandle(mutex);
  return result;
}
