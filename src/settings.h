#pragma once
#include <windows.h>

constexpr wchar_t SettingsKey[] = L"Software\\ShakeCursor";
constexpr wchar_t StartupKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

struct Settings {
  unsigned waitPercent = 100;
  unsigned sizePercent = 100;
  bool startup = true;
  void load();
  bool setWait(unsigned percent);
  bool setSize(unsigned percent);
  bool setStartup(bool enabled);
  unsigned holdMs() const { return (267 * waitPercent + 50) / 100; }
  double maxScale() const { return 3.0 * sizePercent / 100; }
};
