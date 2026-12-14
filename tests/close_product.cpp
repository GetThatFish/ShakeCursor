#include <windows.h>
int main() {
  HWND w = FindWindowW(L"ShakeCursor.Desktop",nullptr);
  if (!w) return 0;
  DWORD pid=0; GetWindowThreadProcessId(w,&pid);
  HANDLE p=OpenProcess(SYNCHRONIZE,FALSE,pid);
  if (!p) return 1;
  PostMessageW(w,WM_CLOSE,0,0);
  bool closed=WaitForSingleObject(p,3000)==WAIT_OBJECT_0;
  CloseHandle(p);
  return closed ? 0 : 1;
}
