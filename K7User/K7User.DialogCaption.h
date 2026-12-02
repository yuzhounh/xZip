// **************** NanaZip Modification Start ****************
#pragma once
#include <Windows.h>
#include <WindowsX.h>
#include <CommCtrl.h>
#pragma comment(lib, "comctl32.lib")

// A caption local to this dialog: WM_SETFONT cannot change a DWM title font.
namespace NanaZipDialogCaption
{
struct State { int Height; HFONT Font; };
inline LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wp,
    LPARAM lp, UINT_PTR id, DWORD_PTR data)
{
  State *state = reinterpret_cast<State *>(data);
  if (message == WM_NCDESTROY)
  {
    ::RemoveWindowSubclass(window, Procedure, id);
    ::DeleteObject(state->Font);
    delete state;
    return ::DefSubclassProc(window, message, wp, lp);
  }
  if (message == WM_COMMAND && LOWORD(wp) == 0x7FFE)
  {
    ::PostMessageW(window, WM_CLOSE, 0, 0);
    return 0;
  }
  const LRESULT result = ::DefSubclassProc(window, message, wp, lp);
  if (message == WM_NCHITTEST && result == HTCLIENT)
  {
    POINT point = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
    ::ScreenToClient(window, &point);
    if (point.y >= 0 && point.y < state->Height)
      return HTCAPTION;
  }
  return result;
}
inline void Install(HWND window)
{
  RECT unit = { 0, 0, 8, 22 };
  ::MapDialogRect(window, &unit);
  LOGFONTW font = {};
  HFONT original = reinterpret_cast<HFONT>(::SendMessageW(window, WM_GETFONT, 0, 0));
  if (!original || !::GetObjectW(original, sizeof(font), &font))
    return;
  lstrcpyW(font.lfFaceName, L"Microsoft YaHei UI");
  font.lfWeight = FW_NORMAL;
  State *state = new State{ unit.bottom, ::CreateFontIndirectW(&font) };
  if (!state->Font || !::SetWindowSubclass(window, Procedure, 0x7FFE,
      reinterpret_cast<DWORD_PTR>(state)))
  {
    if (state->Font) ::DeleteObject(state->Font);
    delete state;
    return;
  }
  for (HWND child = ::GetWindow(window, GW_CHILD); child;
      child = ::GetWindow(child, GW_HWNDNEXT))
  {
    RECT rect;
    ::GetWindowRect(child, &rect);
    ::MapWindowPoints(nullptr, window, reinterpret_cast<POINT *>(&rect), 2);
    ::SetWindowPos(child, nullptr, rect.left, rect.top + unit.bottom, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
  }
  RECT outer, client;
  ::GetWindowRect(window, &outer);
  ::GetClientRect(window, &client);
  const LONG_PTR style = ::GetWindowLongPtrW(window, GWL_STYLE);
  ::SetWindowLongPtrW(window, GWL_STYLE, (style & ~WS_CAPTION) | WS_DLGFRAME);
  RECT desired = { 0, 0, client.right, client.bottom + unit.bottom };
  ::AdjustWindowRectEx(&desired, (DWORD)((style & ~WS_CAPTION) | WS_DLGFRAME),
      FALSE, (DWORD)::GetWindowLongPtrW(window, GWL_EXSTYLE));
  ::SetWindowPos(window, nullptr, 0, 0, desired.right - desired.left,
      desired.bottom - desired.top, SWP_NOMOVE | SWP_NOZORDER |
      SWP_NOACTIVATE | SWP_FRAMECHANGED);
  wchar_t title[256] = {};
  ::GetWindowTextW(window, title, 256);
  HWND label = ::CreateWindowExW(WS_EX_TRANSPARENT, L"Static", title,
      WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE | SS_NOPREFIX,
      unit.right, 0, client.right - unit.right - unit.bottom * 2, unit.bottom,
      window, nullptr, nullptr, nullptr);
  HWND close = ::CreateWindowExW(0, L"Button", L"\x00D7",
      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
      client.right - unit.bottom, 0, unit.bottom, unit.bottom,
      window, reinterpret_cast<HMENU>(0x7FFE), nullptr, nullptr);
  ::SendMessageW(label, WM_SETFONT, reinterpret_cast<WPARAM>(state->Font), TRUE);
  ::SendMessageW(close, WM_SETFONT, reinterpret_cast<WPARAM>(state->Font), TRUE);
}
}
// **************** NanaZip Modification End ****************
