#include "settings.h"
#include <string>

namespace {
DWORD readValue(const wchar_t* name, DWORD fallback) {
  DWORD value = fallback, bytes = sizeof(value);
  if (RegGetValueW(HKEY_CURRENT_USER, SettingsKey, name, RRF_RT_REG_DWORD,
                   nullptr, &value, &bytes) != ERROR_SUCCESS) return fallback;
  return value;
}
bool writeValue(const wchar_t* name, DWORD value) {
  return RegSetKeyValueW(HKEY_CURRENT_USER, SettingsKey, name, REG_DWORD,
                         &value, sizeof(value)) == ERROR_SUCCESS;
}
}

void Settings::load() {
  const DWORD percent = readValue(L"WaitPercent", 100);
  waitPercent = percent <= 100 && percent % 25 == 0 ? percent : 100;
  startup = readValue(L"Startup", 1) != 0;
  const DWORD size = readValue(L"SizePercent", 100);
  sizePercent = size == 50 || size == 100 || size == 150 || size == 200 || size == 300 ? size : 100;
}

bool Settings::setWait(unsigned percent) {
  if (percent > 100 || percent % 25 != 0 || !writeValue(L"WaitPercent", percent)) return false;
  waitPercent = percent;
  return true;
}

bool Settings::setSize(unsigned percent) {
  if ((percent != 50 && percent != 100 && percent != 150 && percent != 200 && percent != 300) ||
      !writeValue(L"SizePercent", percent)) return false;
  sizePercent = percent;
  return true;
}

bool Settings::setStartup(bool enabled) {
  if (enabled) {
    wchar_t path[32768]{};
    DWORD length = GetModuleFileNameW(nullptr, path, 32768);
    if (!length || length >= 32768) return false;
    const std::wstring command = L"\"" + std::wstring(path, length) + L"\"";
    if (RegSetKeyValueW(HKEY_CURRENT_USER, StartupKey, L"ShakeCursor", REG_SZ,
        command.c_str(), static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t))) != ERROR_SUCCESS)
      return false;
  } else {
    HKEY key = nullptr;
    const LSTATUS opened = RegOpenKeyExW(HKEY_CURRENT_USER, StartupKey, 0, KEY_SET_VALUE, &key);
    if (opened != ERROR_FILE_NOT_FOUND && opened != ERROR_SUCCESS) return false;
    if (key) {
      const LSTATUS removed = RegDeleteValueW(key, L"ShakeCursor");
      RegCloseKey(key);
      if (removed != ERROR_SUCCESS && removed != ERROR_FILE_NOT_FOUND) return false;
    }
  }
  if (!writeValue(L"Startup", enabled ? 1 : 0)) return false;
  startup = enabled;
  return true;
}
