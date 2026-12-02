// **************** NanaZip Modification Start ****************
#pragma once
#include <Windows.h>
#include "K7User.DialogTextLayout.h"

namespace NanaZipReadOnlyText
{
static const UINT kCopySelectionMessage = WM_APP + 0x4E6;
static const int kProgressResultId = 0x4E64;

inline LRESULT CALLBACK DialogProcedure(HWND Dialog, UINT Message, WPARAM WParam,
    LPARAM LParam, UINT_PTR Id, DWORD_PTR ViewHandle)
{
  if (Message == WM_CTLCOLORLISTBOX && LParam == static_cast<LPARAM>(ViewHandle))
  {
    // Use the dialog's existing static-text palette, including its dark theme.
    const LRESULT brush = ::SendMessageW(Dialog, WM_CTLCOLORSTATIC, WParam, LParam);
    if (brush) return brush;
    HDC dc = reinterpret_cast<HDC>(WParam);
    ::SetBkColor(dc, ::GetSysColor(COLOR_BTNFACE));
    ::SetTextColor(dc, ::GetSysColor(COLOR_WINDOWTEXT));
    return reinterpret_cast<LRESULT>(::GetSysColorBrush(COLOR_BTNFACE));
  }
  if (Message == WM_NCDESTROY) ::RemoveWindowSubclass(Dialog, DialogProcedure, Id);
  return ::DefSubclassProc(Dialog, Message, WParam, LParam);
}

inline void FitContent(HWND Dialog, HWND View, int CloseId, bool FitWidth = false)
{
  int count = (int)::SendMessageW(View, LB_GETCOUNT, 0, 0);
  const bool verticalScroll = count > 12;
  if (count < 1) count = 1;
  if (count > 12) count = 12;
  RECT margins = { 0, 0, 8, 8 };
  ::MapDialogRect(Dialog, &margins);
  RECT viewBounds, viewClient, button, client, outer;
  ::GetWindowRect(View, &viewBounds);
  ::GetClientRect(View, &viewClient);
  ::GetWindowRect(::GetDlgItem(Dialog, CloseId), &button);
  ::GetClientRect(Dialog, &client);
  ::GetWindowRect(Dialog, &outer);
  const int scrollHeight = (viewBounds.bottom - viewBounds.top) - viewClient.bottom;
  const int height = count * NanaZipDialogLayout::TextRowHeight(View) + scrollHeight +
      3 * margins.bottom + (button.bottom - button.top);
  int width = outer.right - outer.left;
  if (FitWidth)
  {
    int content = (int)::SendMessageW(View, LB_GETHORIZONTALEXTENT, 0, 0);
    if (verticalScroll)
    {
      using QueryMetric = int (WINAPI *)(int, UINT);
      static const QueryMetric Query = reinterpret_cast<QueryMetric>(
          ::GetProcAddress(::GetModuleHandleW(L"user32.dll"), "GetSystemMetricsForDpi"));
      content += Query ? Query(SM_CXVSCROLL, NanaZipDialogLayout::DpiForWindow(View)) :
          ::GetSystemMetrics(SM_CXVSCROLL);
    }
    const int minimum = button.right - button.left;
    width = (content > minimum ? content : minimum) + 2 * margins.right +
        (outer.right - outer.left) - client.right;
  }
  ::SetWindowPos(Dialog, nullptr, 0, 0, width,
      height + (outer.bottom - outer.top) - client.bottom,
      SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

inline std::wstring ItemText(HWND View, int Index)
{
  const LRESULT length = ::SendMessageW(View, LB_GETTEXTLEN, Index, 0);
  if (length < 0) return std::wstring();
  std::wstring text(static_cast<size_t>(length) + 1, L'\0');
  ::SendMessageW(View, LB_GETTEXT, Index, reinterpret_cast<LPARAM>(&text[0]));
  text.resize(static_cast<size_t>(length));
  return text;
}

inline void UpdateMetrics(HWND View)
{
  const int row = NanaZipDialogLayout::TextRowHeight(View);
  ::SendMessageW(View, LB_SETITEMHEIGHT, 0, row < 255 ? row : 255);
  HDC dc = ::GetDC(View);
  if (!dc) return;
  HFONT font = (HFONT)::SendMessageW(View, WM_GETFONT, 0, 0);
  HGDIOBJ oldFont = font ? ::SelectObject(dc, font) : nullptr;
  const int count = (int)::SendMessageW(View, LB_GETCOUNT, 0, 0);
  std::vector<std::wstring> items;
  int keyWidth = 0;
  for (int i = 0; i < count; i++)
  {
    items.push_back(ItemText(View, i));
    const size_t tab = items.back().find(L'\t');
    if (tab != std::wstring::npos)
    {
      SIZE size = {};
      ::GetTextExtentPoint32W(dc, items.back().c_str(), (int)tab, &size);
      if (size.cx > keyWidth) keyWidth = size.cx;
    }
  }
  const int stop = keyWidth + NanaZipDialogLayout::TextSectionGap(View);
  RECT units = { 0, 0, 4, 0 };
  ::MapDialogRect(::GetParent(View), &units);
  if (keyWidth && units.right > 0)
  {
    const int tabUnits = (stop * 4 + units.right - 1) / units.right;
    ::SendMessageW(View, LB_SETTABSTOPS, 1, reinterpret_cast<LPARAM>(&tabUnits));
  }
  int extent = 0;
  for (const std::wstring &text : items)
  {
    const size_t tab = text.find(L'\t');
    const wchar_t *value = tab == std::wstring::npos ? text.c_str() : text.c_str() + tab + 1;
    SIZE size = {};
    ::GetTextExtentPoint32W(dc, value, ::lstrlenW(value), &size);
    const int width = size.cx + (tab == std::wstring::npos ? 0 : stop);
    if (width > extent) extent = width;
  }
  ::SendMessageW(View, LB_SETHORIZONTALEXTENT,
      extent + NanaZipDialogLayout::TextSectionGap(View), 0);
  if (oldFont) ::SelectObject(dc, oldFont);
  ::ReleaseDC(View, dc);
}

inline LRESULT CALLBACK Procedure(HWND View, UINT Message, WPARAM WParam,
    LPARAM LParam, UINT_PTR Id, DWORD_PTR Owner)
{
  if (Message == WM_KEYDOWN && (::GetKeyState(VK_CONTROL) & 0x8000))
  {
    if (WParam == L'A')
    {
      ::SendMessageW(View, LB_SETSEL, TRUE, -1);
      return 0;
    }
    if (WParam == L'C' || WParam == VK_INSERT)
    {
      try
      {
        std::wstring text;
        const int count = (int)::SendMessageW(View, LB_GETCOUNT, 0, 0);
        for (int i = 0; i < count; i++)
          if (::SendMessageW(View, LB_GETSEL, i, 0) > 0)
          {
            if (!text.empty()) text += L"\r\n";
            text += ItemText(View, i);
          }
        if (!text.empty())
          ::SendMessageW(reinterpret_cast<HWND>(Owner), kCopySelectionMessage, 0,
              reinterpret_cast<LPARAM>(text.c_str()));
      }
      catch (...) { }
      return 0;
    }
  }
  if (Message == WM_CHAR && (WParam == 1 || WParam == 3)) return 0;
  if (Message == WM_NCDESTROY) ::RemoveWindowSubclass(View, Procedure, Id);
  const LRESULT result = ::DefSubclassProc(View, Message, WParam, LParam);
  if (Message == WM_SETFONT || Message == NanaZipDialogLayout::kDpiChangedAfterParent)
    UpdateMetrics(View);
  return result;
}

inline void SetItems(HWND Dialog, HWND View, const wchar_t *Text)
{
  ::SetWindowSubclass(Dialog, DialogProcedure, 0x4E5A4C52, reinterpret_cast<DWORD_PTR>(View));
  ::SendMessageW(View, WM_SETREDRAW, FALSE, 0);
  ::SendMessageW(View, LB_RESETCONTENT, 0, 0);
  const wchar_t *start = Text ? Text : L"";
  for (const wchar_t *p = start;; ++p)
    if (*p == L'\n' || !*p)
    {
      size_t length = static_cast<size_t>(p - start);
      if (length && start[length - 1] == L'\r') --length;
      if (length || *p)
      {
        const std::wstring line(start, length);
        ::SendMessageW(View, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
      }
      if (!*p) break;
      start = p + 1;
    }
  UpdateMetrics(View);
  ::SetWindowSubclass(View, Procedure, 0x4E5A4C52, reinterpret_cast<DWORD_PTR>(Dialog));
  ::SendMessageW(View, WM_SETREDRAW, TRUE, 0);
  ::InvalidateRect(View, nullptr, TRUE);
}

inline void LayoutProgressResult(HWND Dialog, int Width, int Height)
{
  RECT margin = { 0, 0, 8, 8 }, button;
  ::MapDialogRect(Dialog, &margin);
  HWND close = ::GetDlgItem(Dialog, IDCANCEL);
  ::GetWindowRect(close, &button);
  const int buttonWidth = button.right - button.left;
  const int buttonHeight = button.bottom - button.top;
  const int y = Height - margin.bottom - buttonHeight;
  ::SetWindowPos(close, nullptr, Width - margin.right - buttonWidth, y, 0, 0,
      SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
  HWND view = ::GetDlgItem(Dialog, kProgressResultId);
  const int viewWidth = Width - margin.right * 2;
  const int viewHeight = y - margin.bottom * 2;
  ::SetWindowPos(view, nullptr, margin.right, margin.bottom,
      viewWidth > 0 ? viewWidth : 1, viewHeight > 0 ? viewHeight : 1,
      SWP_NOZORDER | SWP_NOACTIVATE);
}

inline HWND CreateProgressResult(HWND Dialog, const wchar_t *Text, HFONT Font)
{
  RECT client;
  ::GetClientRect(Dialog, &client);
  HWND view = ::CreateWindowExW(0, L"ListBox", L"",
      WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL |
      LBS_EXTENDEDSEL | LBS_NOINTEGRALHEIGHT | LBS_USETABSTOPS,
      0, 0, client.right, client.bottom, Dialog,
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(kProgressResultId)), nullptr, nullptr);
  if (!view) return nullptr;
  ::SendMessageW(view, WM_SETFONT, reinterpret_cast<WPARAM>(Font), FALSE);
  SetItems(Dialog, view, Text);
  for (HWND item = ::GetWindow(Dialog, GW_CHILD); item; item = ::GetWindow(item, GW_HWNDNEXT))
    if (item != view && ::GetDlgCtrlID(item) != IDCANCEL) ::ShowWindow(item, SW_HIDE);
  return view;
}
}
// **************** NanaZip Modification End ****************
