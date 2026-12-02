// **************** NanaZip Modification Start ****************
#pragma once
#include "K7User.DialogTextLayout.h"

namespace NanaZipListViewCellTip
{
struct State
{
  HWND Tooltip = nullptr;
  int Item = -1, Column = -1;
  RECT Cell = {};
  std::wstring Text;
};

inline void Clear(HWND List, State &Data)
{
  if (Data.Tooltip)
  {
    ::SendMessageW(Data.Tooltip, TTM_POP, 0, 0);
    TOOLINFOW tool = {};
    tool.cbSize = sizeof(tool);
    tool.hwnd = List;
    tool.uId = 1;
    ::SendMessageW(Data.Tooltip, TTM_DELTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
  }
  Data.Item = Data.Column = -1;
  Data.Text.clear();
}

inline void Update(HWND List, State &Data, POINT Point)
{
  const bool report = (::GetWindowLongPtrW(List, GWL_STYLE) & LVS_TYPEMASK) == LVS_REPORT;
  HWND nativeTip = ListView_GetToolTips(List);
  if (nativeTip) ::SendMessageW(nativeTip, TTM_ACTIVATE, !report, 0);
  if (!report || ListView_GetEditControl(List)) { Clear(List, Data); return; }
  LVHITTESTINFO hit = {};
  hit.pt = Point;
  if (ListView_SubItemHitTest(List, &hit) < 0 || hit.iSubItem < 0)
  { Clear(List, Data); return; }
  RECT cell, label, client;
  HWND header = ListView_GetHeader(List);
  if (!header || !Header_GetItemRect(header, hit.iSubItem, &cell) ||
      !ListView_GetSubItemRect(List, hit.iItem, hit.iSubItem, LVIR_LABEL, &label))
  { Clear(List, Data); return; }
  ::MapWindowPoints(header, List, reinterpret_cast<POINT *>(&cell), 2);
  cell.top = label.top;
  cell.bottom = label.bottom;
  ::GetClientRect(List, &client);
  RECT visible;
  if (!::IntersectRect(&visible, &cell, &client) || !::PtInRect(&visible, Point))
  { Clear(List, Data); return; }
  if (Data.Item == hit.iItem && Data.Column == hit.iSubItem &&
      ::EqualRect(&Data.Cell, &visible)) return;
  Clear(List, Data);
  Data.Item = hit.iItem;
  Data.Column = hit.iSubItem;
  Data.Cell = visible;
  // Grow the buffer until it holds the complete callback text, rather than
  // reusing the clipped on-screen label or a fixed MAX_PATH buffer.
  int length = 0;
  for (int capacity = 256;; capacity *= 2)
  {
    Data.Text.resize(capacity);
    LVITEMW item = {};
    item.iSubItem = hit.iSubItem;
    item.pszText = &Data.Text[0];
    item.cchTextMax = capacity;
    length = (int)::SendMessageW(List, LVM_GETITEMTEXTW, hit.iItem,
        reinterpret_cast<LPARAM>(&item));
    if (length < capacity - 1 || capacity >= 65536) break;
  }
  Data.Text.resize(length);
  if (Data.Text.empty()) return;
  HDC dc = ::GetDC(List);
  if (!dc) return;
  HFONT font = (HFONT)::SendMessageW(List, WM_GETFONT, 0, 0);
  HGDIOBJ previous = font ? ::SelectObject(dc, font) : nullptr;
  SIZE extent = {};
  ::GetTextExtentPoint32W(dc, Data.Text.c_str(), length, &extent);
  if (previous) ::SelectObject(dc, previous);
  ::ReleaseDC(List, dc);
  const int inset = ::MulDiv(2, NanaZipDialogLayout::DpiForWindow(List), 96);
  const int labelLeft = label.left > cell.left ? label.left : cell.left;
  int left = labelLeft + inset;
  LVCOLUMNW column = {};
  column.mask = LVCF_FMT;
  if (::SendMessageW(List, LVM_GETCOLUMNW, hit.iSubItem, reinterpret_cast<LPARAM>(&column)))
  {
    if ((column.fmt & LVCFMT_JUSTIFYMASK) == LVCFMT_RIGHT)
      left = cell.right - inset - extent.cx;
    else if ((column.fmt & LVCFMT_JUSTIFYMASK) == LVCFMT_CENTER)
      left = (labelLeft + cell.right - extent.cx) / 2;
  }
  const int right = left + extent.cx;
  // A label may fit its column but still be clipped by the list viewport.
  if (extent.cx <= cell.right - labelLeft - inset * 2 &&
      left >= visible.left && right <= visible.right - inset) return;
  if (!Data.Tooltip)
  {
    Data.Tooltip = ::CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
        WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
        List, nullptr, nullptr, nullptr);
    if (!Data.Tooltip) return;
  }
  ::SendMessageW(Data.Tooltip, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
  ::SendMessageW(Data.Tooltip, TTM_SETMAXTIPWIDTH, 0,
      ::MulDiv(640, NanaZipDialogLayout::DpiForWindow(List), 96));
  TOOLINFOW tool = {};
  tool.cbSize = sizeof(tool);
  tool.hwnd = List;
  tool.uId = 1;
  tool.uFlags = TTF_TRANSPARENT;
  tool.rect = visible;
  tool.lpszText = &Data.Text[0];
  ::SendMessageW(Data.Tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
}

inline LRESULT CALLBACK Procedure(HWND List, UINT Message, WPARAM WParam,
    LPARAM LParam, UINT_PTR Id, DWORD_PTR DataPointer)
{
  State *data = reinterpret_cast<State *>(DataPointer);
  if (Message == WM_NCDESTROY)
  {
    if (data->Tooltip) ::DestroyWindow(data->Tooltip);
    ::RemoveWindowSubclass(List, Procedure, Id);
    delete data;
    return ::DefSubclassProc(List, Message, WParam, LParam);
  }
  if (Message == WM_MOUSEMOVE)
  {
    try
    {
      if (!(WParam & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)))
        Update(List, *data, { GET_X_LPARAM(LParam), GET_Y_LPARAM(LParam) });
      else
        Clear(List, *data);
    }
    catch (...) { Clear(List, *data); }
    TRACKMOUSEEVENT tracking = { sizeof(tracking), TME_LEAVE, List, 0 };
    ::TrackMouseEvent(&tracking);
    if (data->Tooltip)
    {
      MSG event = {};
      event.hwnd = List;
      event.message = Message;
      event.wParam = WParam;
      event.lParam = LParam;
      event.time = ::GetMessageTime();
      ::GetCursorPos(&event.pt);
      ::SendMessageW(data->Tooltip, TTM_RELAYEVENT, 0, reinterpret_cast<LPARAM>(&event));
    }
  }
  else if (Message == WM_MOUSELEAVE || Message == WM_MOUSEWHEEL || Message == WM_MOUSEHWHEEL ||
      Message == WM_VSCROLL || Message == WM_HSCROLL || Message == WM_SIZE ||
      Message == WM_KEYDOWN || Message == WM_LBUTTONDOWN || Message == WM_RBUTTONDOWN ||
      Message == WM_SETFONT || Message == WM_THEMECHANGED || Message == WM_STYLECHANGED ||
      Message == LVM_SETITEMCOUNT || Message == LVM_DELETEALLITEMS || Message == LVM_DELETEITEM ||
      Message == LVM_SETITEMW || Message == LVM_SETITEMTEXTW || Message == LVM_SORTITEMS ||
      Message == LVM_SORTITEMSEX || Message == LVM_REDRAWITEMS ||
      Message == LVM_SETCOLUMNWIDTH || Message == LVM_SETCOLUMNW || Message == LVM_SETCOLUMNORDERARRAY ||
      (Message == WM_NOTIFY && LParam &&
          reinterpret_cast<NMHDR *>(LParam)->hwndFrom == ListView_GetHeader(List)))
    Clear(List, *data);
  return ::DefSubclassProc(List, Message, WParam, LParam);
}

inline void Install(HWND List)
{
  const UINT_PTR id = 0x4E5A4354;
  DWORD_PTR existing = 0;
  if (!List || ::GetWindowSubclass(List, Procedure, id, &existing)) return;
  State *data = new (std::nothrow) State;
  if (data && !::SetWindowSubclass(List, Procedure, id, reinterpret_cast<DWORD_PTR>(data)))
    delete data;
}
}
// **************** NanaZip Modification End ****************
