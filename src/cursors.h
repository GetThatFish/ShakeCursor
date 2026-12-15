#pragma once
#include <windows.h>
#include <array>

class Cursors {
 public:
  using SetSystemCursorFn = BOOL (WINAPI*)(HCURSOR, DWORD);
  using ReloadSystemCursorsFn = BOOL (*)();
  Cursors();
  ~Cursors();
  bool capture();
  bool apply(double scale);
  bool restore();
  void settingsChanged();
  bool hasPendingRestore() const { return modified_; }
  void setApiHooks(SetSystemCursorFn setCursorFn, ReloadSystemCursorsFn reloadFn);
 private:
  struct Entry {
    UINT id = 0;
    HCURSOR original = nullptr, large = nullptr;
    int width = 0, height = 0;
    DWORD hotspotX = 0, hotspotY = 0;
    std::array<HCURSOR, 241> frames{};
  };
  void clear();
  static BOOL defaultReloadSystemCursors();
  std::array<Entry, 13> entries_{};
  bool modified_ = false;
  int step_ = 0;
  ULONG_PTR imagingToken_ = 0;
  SetSystemCursorFn setSystemCursor_ = &SetSystemCursor;
  ReloadSystemCursorsFn reloadSystemCursors_ = &defaultReloadSystemCursors;
};
