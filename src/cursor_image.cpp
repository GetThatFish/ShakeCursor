#include "cursor_image.h"
#include <objidl.h>
#include <gdiplus.h>
#include <vector>
#include <algorithm>

namespace {
void premultiplyBgra(BYTE* data, size_t byteCount) {
  for (size_t i = 0; i + 3 < byteCount; i += 4) {
    const unsigned a = data[i + 3];
    if (a == 0) {
      data[i] = 0;
      data[i + 1] = 0;
      data[i + 2] = 0;
    } else if (a < 255) {
      for (size_t c = 0; c < 3; ++c) {
        data[i + c] = static_cast<BYTE>((static_cast<unsigned>(data[i + c]) * a + 127u) / 255u);
      }
    }
  }
}

void unpremultiplyBgra(BYTE* data, size_t byteCount) {
  for (size_t i = 0; i + 3 < byteCount; i += 4) {
    const unsigned a = data[i + 3];
    if (a == 0) {
      data[i] = 0;
      data[i + 1] = 0;
      data[i + 2] = 0;
    } else if (a < 255) {
      const unsigned half = a / 2u;
      for (size_t c = 0; c < 3; ++c) {
        const unsigned clamped = std::min<unsigned>(data[i + c], a);
        data[i + c] = static_cast<BYTE>(std::min(255u, (clamped * 255u + half) / a));
      }
    }
  }
}
}

HCURSOR loadLargeCursor(const wchar_t* registryName) {
  wchar_t path[32768]{};
  DWORD bytes = sizeof(path);
  if (RegGetValueW(HKEY_CURRENT_USER, L"Control Panel\\Cursors", registryName,
                  RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ, nullptr, path, &bytes) != ERROR_SUCCESS)
    return nullptr;
  HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  if (file == INVALID_HANDLE_VALUE) return nullptr;
  // CUR has a six-byte header followed by sixteen-byte directory entries.
  WORD header[3]{}; DWORD read = 0;
  bool valid = ReadFile(file, header, sizeof(header), &read, nullptr) &&
               read == sizeof(header) && header[0] == 0 && header[1] == 2 &&
               header[2] > 0 && header[2] <= 256;
  int width = 0, height = 0;
  for (unsigned i = 0; valid && i < header[2]; ++i) {
    BYTE entry[16]{};
    valid = ReadFile(file, entry, sizeof(entry), &read, nullptr) && read == sizeof(entry);
    if (!valid) break;
    int w = entry[0] ? entry[0] : 256, h = entry[1] ? entry[1] : 256;
    if (w * h > width * height) { width = w; height = h; }
  }
  CloseHandle(file);
  if (!valid) return nullptr;
  return static_cast<HCURSOR>(LoadImageW(nullptr, path, IMAGE_CURSOR, width, height, LR_LOADFROMFILE));
}

HCURSOR resampleCursor(HCURSOR source, int width, int height, DWORD hotspotX, DWORD hotspotY) {
  if (!source || width <= 0 || height <= 0) return nullptr;
  ICONINFO info{};
  if (!GetIconInfo(source, &info)) return nullptr;
  BITMAP sourceInfo{};
  if (info.hbmColor) GetObjectW(info.hbmColor, sizeof(sourceInfo), &sourceInfo);
  if (!info.hbmColor || sourceInfo.bmBitsPixel != 32) {
    if (info.hbmColor) DeleteObject(info.hbmColor);
    if (info.hbmMask) DeleteObject(info.hbmMask);
    return nullptr;
  }
  const int sw = sourceInfo.bmWidth, sh = sourceInfo.bmHeight;
  std::vector<BYTE> pixels(static_cast<size_t>(sw) * sh * 4);
  BITMAPINFO bi{};
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth = sw; bi.bmiHeader.biHeight = -sh;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
  HDC dc = GetDC(nullptr);
  const bool read = GetDIBits(dc, info.hbmColor, 0, sh, pixels.data(), &bi, DIB_RGB_COLORS) == sh;
  DeleteObject(info.hbmColor); DeleteObject(info.hbmMask);
  bool alpha = false;
  for (size_t i = 3; i < pixels.size(); i += 4) alpha |= pixels[i] != 0;
  if (!read || !alpha) { ReleaseDC(nullptr, dc); return nullptr; }
  bi.bmiHeader.biWidth = width; bi.bmiHeader.biHeight = -height;
  void* output = nullptr;
  HBITMAP color = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &output, nullptr, 0);
  ReleaseDC(nullptr, dc);
  if (!color || !output) {
    if (color) DeleteObject(color);
    return nullptr;
  }
  premultiplyBgra(pixels.data(), pixels.size());
  bool rendered = false;
  {
    Gdiplus::Bitmap src(sw, sh, sw * 4, PixelFormat32bppPARGB, pixels.data());
    Gdiplus::Bitmap dst(width, height, width * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(output));
    Gdiplus::Graphics graphics(&dst);
    graphics.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
    graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    Gdiplus::ImageAttributes attributes;
    attributes.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
    rendered = graphics.DrawImage(&src, Gdiplus::Rect(0, 0, width, height),
      0, 0, sw, sh, Gdiplus::UnitPixel, &attributes) == Gdiplus::Ok;
    graphics.Flush(Gdiplus::FlushIntentionSync);
  }
  if (rendered) {
    unpremultiplyBgra(static_cast<BYTE*>(output), static_cast<size_t>(width) * height * 4);
  }
  const size_t stride = ((width + 15) / 16) * 2;
  std::vector<BYTE> maskBits(stride * height, 0);
  HBITMAP mask = CreateBitmap(width, height, 1, 1, maskBits.data());
  ICONINFO result{};
  result.xHotspot = hotspotX; result.yHotspot = hotspotY;
  result.hbmColor = color; result.hbmMask = mask;
  HCURSOR cursor = rendered && mask ? CreateIconIndirect(&result) : nullptr;
  DeleteObject(color);
  if (mask) DeleteObject(mask);
  return cursor;
}
