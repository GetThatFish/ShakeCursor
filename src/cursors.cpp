#include "cursors.h"
#include <algorithm>
#include <cmath>
#include <objidl.h>
#include <gdiplus.h>
#include "cursor_image.h"

// Native cursor copy/scale/restore adapted from 0cch/ShakeToFindCursor (MIT).
Cursors::Cursors() {
  Gdiplus::GdiplusStartupInput input;
  Gdiplus::GdiplusStartup(&imagingToken_, &input, nullptr);
}
Cursors::~Cursors() {
  restore(); clear();
  if (imagingToken_) Gdiplus::GdiplusShutdown(imagingToken_);
}

BOOL Cursors::defaultReloadSystemCursors() {
  return SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, 0);
}

void Cursors::setApiHooks(SetSystemCursorFn setCursorFn, ReloadSystemCursorsFn reloadFn) {
  setSystemCursor_ = setCursorFn ? setCursorFn : &SetSystemCursor;
  reloadSystemCursors_ = reloadFn ? reloadFn : &defaultReloadSystemCursors;
}

void Cursors::clear() {
  for (auto& entry : entries_) {
    if (entry.original) DestroyCursor(entry.original);
    if (entry.large) DestroyCursor(entry.large);
    for (auto frame : entry.frames) if (frame) DestroyCursor(frame);
    entry = {};
  }
  step_ = 0;
}

bool Cursors::capture() {
  if (!restore()) return false;
  clear();
  constexpr UINT ids[] = {OCR_NORMAL, OCR_IBEAM, OCR_WAIT, OCR_CROSS, OCR_UP,
    OCR_SIZENWSE, OCR_SIZENESW, OCR_SIZEWE, OCR_SIZENS, OCR_SIZEALL,
    OCR_NO, OCR_HAND, OCR_APPSTARTING};
  constexpr const wchar_t* names[] = {L"Arrow", L"IBeam", L"Wait", L"Crosshair", L"UpArrow",
    L"SizeNWSE", L"SizeNESW", L"SizeWE", L"SizeNS", L"SizeAll", L"No", L"Hand", L"AppStarting"};
  for (size_t i = 0; i < entries_.size(); ++i) {
    auto& e = entries_[i];
    e.id = ids[i];
    e.original = CopyCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(e.id)));
    ICONINFO info{};
    if (!e.original || !GetIconInfo(e.original, &info)) { clear(); return false; }
    BITMAP bitmap{};
    const bool valid = GetObjectW(info.hbmColor ? info.hbmColor : info.hbmMask,
                                  sizeof(bitmap), &bitmap) != 0;
    e.width = bitmap.bmWidth;
    e.height = info.hbmColor ? bitmap.bmHeight : bitmap.bmHeight / 2;
    e.hotspotX = info.xHotspot; e.hotspotY = info.yHotspot;
    if (info.hbmColor) DeleteObject(info.hbmColor);
    if (info.hbmMask) DeleteObject(info.hbmMask);
    if (!valid || e.width <= 0 || e.height <= 0) { clear(); return false; }
    e.large = loadLargeCursor(names[i]);
  }
  return true;
}

bool Cursors::apply(double scale) {
  const int step = std::clamp(static_cast<int>(std::lround((scale - 1) * 30)), 0, 240);
  if (!step) return restore();
  if (step == step_) return true;
  for (auto& e : entries_) {
    if (!e.original) return false;
    const double factor = 1.0 + step / 30.0;
    const int width = static_cast<int>(std::lround(e.width * factor));
    const int height = static_cast<int>(std::lround(e.height * factor));
    if (!e.frames[step]) {
      if (imagingToken_ && e.large)
        e.frames[step] = resampleCursor(e.large, width, height,
          static_cast<DWORD>(std::lround(e.hotspotX * factor)),
          static_cast<DWORD>(std::lround(e.hotspotY * factor)));
      if (!e.frames[step]) e.frames[step] = static_cast<HCURSOR>(
        CopyImage(e.original, IMAGE_CURSOR, width, height, 0));
    }
    HCURSOR scaled = e.frames[step] ? CopyCursor(e.frames[step]) : nullptr;
    if (!scaled) { if (modified_) restore(); return false; }
    // SetSystemCursor takes ownership only on success; failure leaves cleanup to us.
    if (!setSystemCursor_(scaled, e.id)) {
      DestroyCursor(scaled);
      if (modified_) restore();
      return false;
    }
    modified_ = true;
  }
  step_ = step;
  return true;
}

bool Cursors::restore() {
  if (!modified_) { step_ = 0; return true; }
  bool ok = true;
  for (const auto& e : entries_) {
    if (!e.original) continue;
    HCURSOR copy = CopyCursor(e.original);
    if (!copy) { ok = false; continue; }
    if (!setSystemCursor_(copy, e.id)) {
      DestroyCursor(copy);
      ok = false;
    }
  }
  if (!ok) ok = reloadSystemCursors_() != FALSE;
  if (ok) { modified_ = false; step_ = 0; }
  return ok;
}

void Cursors::settingsChanged() {
  // Discard old snapshots when the user changes the scheme during an animation.
  if (modified_) modified_ = !reloadSystemCursors_();
  if (!modified_) clear();
}
