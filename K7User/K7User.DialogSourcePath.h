// **************** NanaZip Modification Start ****************
#pragma once
#include <Windows.h>
#include <CommCtrl.h>
#pragma comment(lib, "comctl32.lib")

namespace NanaZipDialogSourcePath
{
static const int SourceId = 0x7FFD;
inline LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wp,
    LPARAM lp, UINT_PTR id, DWORD_PTR)
{
  if (message == WM_NCDESTROY)
    ::RemoveWindowSubclass(window, Procedure, id);
  if (message == WM_SIZE)
  {
    RECT margin = { 0, 0, 8, 8 };
    ::MapDialogRect(window, &margin);
    HWND item = ::GetDlgItem(window, SourceId);
    if (item && LOWORD(lp) > margin.right * 2)
      ::SetWindowPos(item, nullptr, 0, 0, LOWORD(lp) - margin.right * 2,
          margin.bottom * 2, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  }
  return ::DefSubclassProc(window, message, wp, lp);
}
inline void Install(HWND window, const wchar_t* source)
{
  if (!source || !*source || ::GetDlgItem(window, SourceId)) return;
  RECT space = { 0, 0, 8, 20 }, client, outer;
  ::MapDialogRect(window, &space);
  ::GetClientRect(window, &client);
  for (HWND item = ::GetWindow(window, GW_CHILD); item;
      item = ::GetWindow(item, GW_HWNDNEXT))
  {
    RECT rect;
    ::GetWindowRect(item, &rect);
    ::MapWindowPoints(nullptr, window, reinterpret_cast<POINT *>(&rect), 2);
    ::SetWindowPos(item, nullptr, rect.left, rect.top + space.bottom, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
  }
  ::GetWindowRect(window, &outer);
  ::SetWindowPos(window, nullptr, 0, 0, outer.right - outer.left,
      outer.bottom - outer.top + space.bottom,
      SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  RECT line = { 0, 0, 0, 14 };
  ::MapDialogRect(window, &line);
  HWND item = ::CreateWindowExW(0, L"Edit", source,
      WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_READONLY | ES_AUTOHSCROLL,
      space.right, space.bottom / 5, client.right - space.right * 2, line.bottom,
      window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(SourceId)), nullptr, nullptr);
  ::SendMessageW(item, WM_SETFONT, ::SendMessageW(window, WM_GETFONT, 0, 0), TRUE);
  ::SetWindowSubclass(window, Procedure, SourceId, 0);
}
}
// **************** NanaZip Modification End ****************
