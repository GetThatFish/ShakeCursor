#pragma once
#include <windows.h>

HCURSOR loadLargeCursor(const wchar_t* registryName);
HCURSOR resampleCursor(HCURSOR source, int width, int height, DWORD hotspotX, DWORD hotspotY);
