#pragma once
#include <windows.h>
#include <array>

class Cursors {
 public:
  Cursors();
  ~Cursors();
  bool capture();
  bool apply(double scale);
  bool restore();
  void settingsChanged();
 private:
  struct Entry {
    UINT id = 0;
    HCURSOR original = nullptr, large = nullptr;
    int width = 0, height = 0;
    DWORD hotspotX = 0, hotspotY = 0;
    std::array<HCURSOR, 241> frames{};
  };
  void clear();
  std::array<Entry, 13> entries_{};
  bool modified_ = false;
  int step_ = 0;
  ULONG_PTR imagingToken_ = 0;
};
