// **************** NanaZip Modification Start ****************
#pragma once

#include <Windows.h>
#include <WindowsX.h>
#include <CommCtrl.h>
#include <gdiplus.h>
#include <new>
#include <string>
#include <vector>
#include <algorithm>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdiplus.lib")

namespace NanaZipDialogLayout
{
// Some upstream GUI targets retain older SDK feature macros. Resolve the
// per-window DPI query without changing those targets' Windows requirements.
inline UINT DpiForWindow(HWND Window)
{
  using QueryDpi = UINT (WINAPI *)(HWND);
  static const QueryDpi Query = reinterpret_cast<QueryDpi>(
      ::GetProcAddress(::GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
  if (Query)
    return Query(Window);
  HDC Dc = ::GetDC(Window);
  const int Dpi = Dc ? ::GetDeviceCaps(Dc, LOGPIXELSY) : 96;
  if (Dc)
    ::ReleaseDC(Window, Dc);
  return Dpi > 0 ? static_cast<UINT>(Dpi) : 96;
}

static const UINT kDpiChangedAfterParent = 0x02E3;

inline int TextHeight(HWND Window)
{
  HDC Dc = ::GetDC(Window);
  if (!Dc)
    return 0;
  HFONT Font = reinterpret_cast<HFONT>(::SendMessageW(Window, WM_GETFONT, 0, 0));
  HGDIOBJ Previous = Font ? ::SelectObject(Dc, Font) : nullptr;
  TEXTMETRICW Metrics = {};
  ::GetTextMetricsW(Dc, &Metrics);
  if (Previous)
    ::SelectObject(Dc, Previous);
  ::ReleaseDC(Window, Dc);
  return Metrics.tmHeight;
}

inline int ControlHeightForDpi(UINT dpi)
{
  return ::MulDiv(32, dpi, 96);
}

inline int ControlHeight(HWND Window)
{
  return ControlHeightForDpi(DpiForWindow(Window));
}

inline void AlignBrowseButton(HWND Dialog, HWND Button, const RECT &Field)
{
  if (!Button) return;
  // Native push buttons paint inside their window bounds. Compensate by half
  // the DPI-specific edge metric so the visible frame aligns with the field.
  using QueryMetric = int (WINAPI *)(int, UINT);
  static const QueryMetric Query = reinterpret_cast<QueryMetric>(
      ::GetProcAddress(::GetModuleHandleW(L"user32.dll"), "GetSystemMetricsForDpi"));
  const int edge = Query ? Query(SM_CYEDGE, DpiForWindow(Button)) : ::GetSystemMetrics(SM_CYEDGE);
  const int inset = edge >= 2 ? edge / 2 : 1;
  RECT bounds;
  if (!::GetWindowRect(Button, &bounds)) return;
  ::MapWindowPoints(nullptr, Dialog, reinterpret_cast<POINT *>(&bounds), 2);
  ::SetWindowPos(Button, nullptr, bounds.left, Field.top - inset,
      bounds.right - bounds.left, Field.bottom - Field.top + inset * 2,
      SWP_NOZORDER | SWP_NOACTIVATE);
}

inline int TextRowHeight(HWND window, UINT dpi)
{
  const int measured = TextHeight(window) + ::MulDiv(8, dpi, 96);
  const int minimum = ::MulDiv(24, dpi, 96);
  return measured > minimum ? measured : minimum;
}

inline int TextRowHeight(HWND window)
{
  return TextRowHeight(window, DpiForWindow(window));
}

inline RECT ChildBounds(HWND dialog, HWND child)
{
  RECT bounds = {};
  ::GetWindowRect(child, &bounds);
  ::MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT *>(&bounds), 2);
  return bounds;
}

inline void MoveToRow(HWND dialog, HWND child, int top)
{
  const RECT bounds = ChildBounds(dialog, child);
  if (bounds.top != top)
    ::SetWindowPos(child, nullptr, bounds.left, top, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

inline int TextSectionGap(HWND Window)
{
  return ::MulDiv(8, DpiForWindow(Window), 96);
}

inline bool HasChineseText(const wchar_t *Text)
{
  for (const wchar_t *p = Text; p && *p; ++p)
    if ((*p >= 0x3400 && *p <= 0x9FFF) || (*p >= 0xF900 && *p <= 0xFAFF))
      return true;
  return false;
}

inline const wchar_t *LabelColon(const wchar_t *Label)
{
  return HasChineseText(Label) ? L"\xFF1A" : L":";
}

inline void RecalculateFrame(HWND Window)
{
  ::SetWindowPos(Window, nullptr, 0, 0, 0, 0,
      SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
  ::RedrawWindow(Window, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
}

struct EditLayout
{
  RECT Inner = {};
  RECT Text = {};
};

inline void PaintEditPadding(HWND Window, const EditLayout &Layout)
{
  if (Layout.Inner.bottom <= Layout.Inner.top)
    return;
  HDC Dc = ::GetWindowDC(Window);
  if (!Dc)
    return;
  const bool Editable = ::IsWindowEnabled(Window) &&
      !(::GetWindowLongPtrW(Window, GWL_STYLE) & ES_READONLY);
  HBRUSH Brush = reinterpret_cast<HBRUSH>(::SendMessageW(::GetParent(Window),
      Editable ? WM_CTLCOLOREDIT : WM_CTLCOLORSTATIC,
      reinterpret_cast<WPARAM>(Dc), reinterpret_cast<LPARAM>(Window)));
  if (!Brush)
    Brush = ::GetSysColorBrush(Editable ? COLOR_WINDOW : COLOR_3DFACE);
  RECT Top = Layout.Inner;
  Top.bottom = Layout.Text.top;
  RECT Bottom = Layout.Inner;
  Bottom.top = Layout.Text.bottom;
  ::FillRect(Dc, &Top, Brush);
  ::FillRect(Dc, &Bottom, Brush);
  ::ReleaseDC(Window, Dc);
}

inline LRESULT CALLBACK EditProcedure(HWND Window, UINT Message, WPARAM WParam,
    LPARAM LParam, UINT_PTR Id, DWORD_PTR Data)
{
  EditLayout *Layout = reinterpret_cast<EditLayout *>(Data);
  if (Message == WM_NCDESTROY)
  {
    ::RemoveWindowSubclass(Window, EditProcedure, Id);
    delete Layout;
    return ::DefSubclassProc(Window, Message, WParam, LParam);
  }
  if (Message == WM_NCCALCSIZE && LParam)
  {
    RECT *Client = WParam ? &reinterpret_cast<NCCALCSIZE_PARAMS *>(LParam)->rgrc[0]
        : reinterpret_cast<RECT *>(LParam);
    const RECT Bounds = *Client;
    const LRESULT Result = ::DefSubclassProc(Window, Message, WParam, LParam);
    Layout->Inner = *Client;
    ::OffsetRect(&Layout->Inner, -Bounds.left, -Bounds.top);
    const int Height = TextHeight(Window);
    const int Extra = Client->bottom - Client->top - Height;
    if (Height > 0 && Extra > 0)
    {
      Client->top += Extra / 2;
      Client->bottom = Client->top + Height;
    }
    Layout->Text = *Client;
    ::OffsetRect(&Layout->Text, -Bounds.left, -Bounds.top);
    return Result;
  }
  if (Message == WM_NCHITTEST && LParam)
  {
    RECT Bounds = {};
    ::GetWindowRect(Window, &Bounds);
    POINT Point = { GET_X_LPARAM(LParam) - Bounds.left, GET_Y_LPARAM(LParam) - Bounds.top };
    // Padding is still part of the clickable field, not a resize border.
    if (::PtInRect(&Layout->Inner, Point))
      return HTCLIENT;
  }
  const LRESULT Result = ::DefSubclassProc(Window, Message, WParam, LParam);
  if (Message == WM_NCPAINT)
    PaintEditPadding(Window, *Layout);
  else if (Message == WM_SETFONT || Message == WM_THEMECHANGED ||
      Message == kDpiChangedAfterParent)
    RecalculateFrame(Window);
  else if (Message == WM_ENABLE || Message == EM_SETREADONLY)
    ::RedrawWindow(Window, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
  return Result;
}

inline void CenterEdit(HWND Window)
{
  if (::GetWindowLongPtrW(Window, GWL_STYLE) & ES_MULTILINE)
    return;
  DWORD_PTR Existing = 0;
  const UINT_PTR Id = 0x4E5A4544;
  if (::GetWindowSubclass(Window, EditProcedure, Id, &Existing))
    return;
  EditLayout *Layout = new (std::nothrow) EditLayout;
  if (!Layout)
    return;
  if (!::SetWindowSubclass(Window, EditProcedure, Id, reinterpret_cast<DWORD_PTR>(Layout)))
  {
    delete Layout;
    return;
  }
  RecalculateFrame(Window);
}

inline RECT ComboDropdownRect(HWND Window)
{
  RECT rect;
  ::GetClientRect(Window, &rect);
  const int width = rect.right - rect.left;
  const int height = rect.bottom - rect.top;
  rect.left = rect.right - (height < width ? height : width);
  return rect;
}

inline void PaintComboDropdown(HWND Window, HDC Dc)
{
  if (!Dc) return;
  COMBOBOXINFO info = {};
  info.cbSize = sizeof(info);
  if (!::GetComboBoxInfo(Window, &info)) return;
  const RECT button = ComboDropdownRect(Window);
  RECT face = button;
  // Respect the native outer frame; draw the state and arrow in the same
  // remaining rectangle so clipping cannot shift their visible centres.
  face.top = info.rcButton.top;
  face.bottom = info.rcButton.bottom;
  face.right = info.rcButton.right;
  if (face.right <= face.left || face.bottom <= face.top) return;
  const int saved = ::SaveDC(Dc);
  const bool enabled = ::IsWindowEnabled(Window) != FALSE;
  const bool editable = (::GetWindowLongPtrW(Window, GWL_STYLE) & 3) == CBS_DROPDOWN;
  ::SetBkColor(Dc, ::GetSysColor(enabled ? COLOR_WINDOW : COLOR_BTNFACE));
  ::SetTextColor(Dc, ::GetSysColor(COLOR_WINDOWTEXT));
  HBRUSH brush = reinterpret_cast<HBRUSH>(::SendMessageW(::GetParent(Window),
      !enabled ? WM_CTLCOLORSTATIC : editable ? WM_CTLCOLOREDIT : WM_CTLCOLORLISTBOX,
      reinterpret_cast<WPARAM>(Dc), reinterpret_cast<LPARAM>(Window)));
  if (!brush) brush = ::GetSysColorBrush(enabled ? COLOR_WINDOW : COLOR_BTNFACE);
  const COLORREF background = ::GetBkColor(Dc);
  const COLORREF ink = enabled ? ::GetTextColor(Dc) : ::GetSysColor(COLOR_GRAYTEXT);
  const bool dark = GetRValue(background) + GetGValue(background) + GetBValue(background) < 384;
  POINT cursor;
  ::GetCursorPos(&cursor);
  ::ScreenToClient(Window, &cursor);
  const bool dropped = ::SendMessageW(Window, CB_GETDROPPEDSTATE, 0, 0) != 0;
  if (enabled && (dropped || ::PtInRect(&button, cursor)))
  {
    HBRUSH state = ::CreateSolidBrush(dark ?
        (dropped ? RGB(68, 68, 68) : RGB(58, 58, 58)) :
        (dropped ? RGB(218, 218, 218) : RGB(232, 232, 232)));
    ::FillRect(Dc, &face, state);
    ::DeleteObject(state);
  }
  else
    ::FillRect(Dc, &face, brush);
  struct Runtime
  {
    ULONG_PTR Token = 0;
    Runtime() { Gdiplus::GdiplusStartupInput input; Gdiplus::GdiplusStartup(&Token, &input, nullptr); }
    ~Runtime() { if (Token) Gdiplus::GdiplusShutdown(Token); }
  };
  static Runtime runtime;
  if (runtime.Token)
  {
    const UINT dpi = DpiForWindow(Window);
    const Gdiplus::REAL x = (face.left + face.right - 1) / 2.0f;
    const Gdiplus::REAL y = (face.top + face.bottom - 1) / 2.0f;
    const Gdiplus::REAL arm = (Gdiplus::REAL)::MulDiv(4, dpi, 96);
    Gdiplus::Graphics graphics(Dc);
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(ink), GetGValue(ink), GetBValue(ink)),
        (Gdiplus::REAL)::MulDiv(1, dpi, 96));
    const Gdiplus::PointF points[] = {
      Gdiplus::PointF(x - arm, y - arm / 2), Gdiplus::PointF(x, y + arm / 2),
      Gdiplus::PointF(x + arm, y - arm / 2)
    };
    graphics.DrawLines(&pen, points, 3);
  }
  if (saved) ::RestoreDC(Dc, saved);
}

inline void CenterComboEdit(HWND Window)
{
  if ((::GetWindowLongPtrW(Window, GWL_STYLE) & 3) != CBS_DROPDOWN)
    return;
  COMBOBOXINFO Info = {};
  Info.cbSize = sizeof(Info);
  if (!::GetComboBoxInfo(Window, &Info) || !Info.hwndItem)
    return;
  const RECT button = ComboDropdownRect(Window);
  const int right = button.left < Info.rcItem.right ? button.left : Info.rcItem.right;
  const int width = right > Info.rcItem.left ? right - Info.rcItem.left : 1;
  ::SetWindowPos(Info.hwndItem, nullptr, Info.rcItem.left, Info.rcItem.top,
      width, Info.rcItem.bottom - Info.rcItem.top,
      SWP_NOZORDER | SWP_NOACTIVATE);
  CenterEdit(Info.hwndItem);
}

inline void UpdateComboListHeight(HWND Window)
{
  if (!(::GetWindowLongPtrW(Window, GWL_STYLE) & CBS_OWNERDRAWFIXED))
    return;
  const int Text = TextHeight(Window);
  if (Text <= 0)
    return;
  const int Height = Text + ::MulDiv(4, DpiForWindow(Window), 96);
  if (::SendMessageW(Window, CB_GETITEMHEIGHT, 0, 0) != Height)
    ::SendMessageW(Window, CB_SETITEMHEIGHT, 0, Height);
  // Windows measures the selection field separately from the popup rows.
  // Preserve the dialog's taller field, but never clip a larger font.
  if (::SendMessageW(Window, CB_GETITEMHEIGHT, static_cast<WPARAM>(-1), 0) < Height)
    ::SendMessageW(Window, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), Height);
}

inline LRESULT CALLBACK ComboProcedure(HWND Window, UINT Message, WPARAM WParam,
    LPARAM LParam, UINT_PTR Id, DWORD_PTR)
{
  if (Message == WM_NCDESTROY)
  {
    ::RemoveWindowSubclass(Window, ComboProcedure, Id);
    return ::DefSubclassProc(Window, Message, WParam, LParam);
  }
  const bool mouse = Message == WM_LBUTTONDOWN || Message == WM_LBUTTONUP ||
      Message == WM_LBUTTONDBLCLK || Message == WM_MOUSEMOVE;
  if (mouse)
  {
    const RECT button = ComboDropdownRect(Window);
    const POINT point = { GET_X_LPARAM(LParam), GET_Y_LPARAM(LParam) };
    COMBOBOXINFO info = {};
    info.cbSize = sizeof(info);
    if (::PtInRect(&button, point) && ::GetComboBoxInfo(Window, &info))
      LParam = MAKELPARAM((info.rcButton.left + info.rcButton.right) / 2,
          (info.rcButton.top + info.rcButton.bottom) / 2);
    if (Message == WM_MOUSEMOVE)
    {
      TRACKMOUSEEVENT tracking = { sizeof(tracking), TME_LEAVE, Window, 0 };
      ::TrackMouseEvent(&tracking);
    }
  }
  const LRESULT Result = ::DefSubclassProc(Window, Message, WParam, LParam);
  // CB_SETITEMHEIGHT re-enters this procedure; only font/theme/DPI messages
  // update the row height so that resizing cannot recursively resize itself.
  if (Message == WM_SETFONT || Message == WM_THEMECHANGED ||
      Message == kDpiChangedAfterParent)
    UpdateComboListHeight(Window);
  if (Message == WM_SIZE || Message == WM_SETFONT || Message == CB_SETITEMHEIGHT ||
      Message == WM_THEMECHANGED || Message == kDpiChangedAfterParent)
    CenterComboEdit(Window);
  if (mouse || Message == WM_MOUSELEAVE || Message == CB_SHOWDROPDOWN ||
      Message == WM_ENABLE || Message == WM_SETFOCUS || Message == WM_KILLFOCUS ||
      Message == WM_CAPTURECHANGED || Message == WM_COMMAND)
  {
    const RECT button = ComboDropdownRect(Window);
    ::InvalidateRect(Window, &button, FALSE);
  }
  if (Message == WM_PAINT || Message == WM_PRINTCLIENT)
  {
    HDC dc = Message == WM_PRINTCLIENT ? reinterpret_cast<HDC>(WParam) : ::GetDC(Window);
    PaintComboDropdown(Window, dc);
    if (dc && Message != WM_PRINTCLIENT) ::ReleaseDC(Window, dc);
  }
  return Result;
}

inline void CenterCombo(HWND Window)
{
  ::SetWindowSubclass(Window, ComboProcedure, 0x4E5A4342, 0);
  UpdateComboListHeight(Window);
  CenterComboEdit(Window);
}

inline void NormalizeActionButtons(HWND Dialog)
{
  // A property page can own a content grid while its sheet owns the footer.
  if (::GetPropW(Dialog, L"xZip.BodyActionsOnly")) return;
  RECT client, units = { 0, 0, 64, 8 };
  if (!::GetClientRect(Dialog, &client)) return;
  ::MapDialogRect(Dialog, &units);
  const int height = ControlHeight(Dialog);
  const int gap = ::MulDiv(8, DpiForWindow(Dialog), 96);
  const int padding = ::MulDiv(24, DpiForWindow(Dialog), 96);
  struct Action { HWND Window; RECT Bounds; int Width; };
  std::vector<Action> actions;
  HDC dc = ::GetDC(Dialog);
  if (!dc) return;
  for (HWND item = ::GetWindow(Dialog, GW_CHILD); item; item = ::GetWindow(item, GW_HWNDNEXT))
  {
    if (::GetPropW(item, L"xZip.InlineButton")) continue;
    wchar_t name[32] = {}, text[256] = {};
    ::GetClassNameW(item, name, 32);
    const DWORD style = (DWORD)::GetWindowLongPtrW(item, GWL_STYLE);
    const DWORD kind = style & 0xF;
    if (::lstrcmpiW(name, L"Button") || !(style & WS_VISIBLE) ||
        (kind != BS_PUSHBUTTON && kind != BS_DEFPUSHBUTTON)) continue;
    ::GetWindowTextW(item, text, 256);
    if (!*text || ::lstrcmpW(text, L"...") == 0 || ::lstrcmpW(text, L"\x2026") == 0) continue;
    RECT bounds;
    ::GetWindowRect(item, &bounds);
    ::MapWindowPoints(nullptr, Dialog, reinterpret_cast<POINT *>(&bounds), 2);
    // Footer rows only; leave wide action links and body/browse controls alone.
    if (bounds.top < client.bottom - 2 * (height + units.bottom) - units.bottom ||
        bounds.right - bounds.left > client.right / 2) continue;
    HFONT font = (HFONT)::SendMessageW(item, WM_GETFONT, 0, 0);
    HGDIOBJ previous = font ? ::SelectObject(dc, font) : nullptr;
    RECT measured = {};
    ::DrawTextW(dc, text, -1, &measured, DT_CALCRECT | DT_SINGLELINE);
    if (previous) ::SelectObject(dc, previous);
    const int required = measured.right + padding;
    actions.push_back({ item, bounds, required > units.right ? required : units.right });
  }
  ::ReleaseDC(Dialog, dc);
  std::sort(actions.begin(), actions.end(), [](const Action &a, const Action &b) {
    if (a.Bounds.top != b.Bounds.top) return a.Bounds.top < b.Bounds.top;
    return a.Bounds.left < b.Bounds.left;
  });
  for (size_t first = 0; first < actions.size();)
  {
    size_t last = first + 1;
    int width = actions[first].Width;
    while (last < actions.size() && actions[last].Bounds.top - actions[first].Bounds.top < height / 2)
    {
      if (actions[last].Width > width) width = actions[last].Width;
      ++last;
    }
    const int count = (int)(last - first);
    const int available = (client.right - 2 * units.bottom - gap * (count - 1)) / count;
    if (width > available) width = available;
    if (width > 0)
    {
      int x = client.right - units.bottom - count * width - (count - 1) * gap;
      for (size_t i = first; i < last; ++i, x += width + gap)
        ::SetWindowPos(actions[i].Window, nullptr, x, actions[i].Bounds.top, width, height,
            SWP_NOZORDER | SWP_NOACTIVATE);
    }
    first = last;
  }
}

// One policy for Classic and Universal dialogs. Keep multiline editors and
// spin-control buddies intact; common single-line controls share 32 DIP.
inline void NormalizeDialogControlHeights(HWND Dialog)
{
  bool preserveHeights = false;
  wchar_t title[512] = {};
  ::GetWindowTextW(Dialog, title, 512);
  bool chinese = HasChineseText(title);
  for (HWND item = ::GetWindow(Dialog, GW_CHILD); item; item = ::GetWindow(item, GW_HWNDNEXT))
  {
    wchar_t type[32] = {}, text[512] = {};
    ::GetClassNameW(item, type, 32);
    if (::lstrcmpiW(type, L"msctls_updown32") == 0) preserveHeights = true;
    if (::lstrcmpiW(type, L"Static") == 0 || ::lstrcmpiW(type, L"Button") == 0)
    {
      const int length = ::GetWindowTextW(item, text, 512);
      const bool label = ::lstrcmpiW(type, L"Button") == 0 ||
          (length > 0 && (text[length - 1] == L':' || text[length - 1] == 0xFF1A));
      if (label && HasChineseText(text)) chinese = true;
    }
  }
  const int target = ControlHeight(Dialog);
  std::vector<RECT> fields;
  for (HWND item = ::GetWindow(Dialog, GW_CHILD); item; item = ::GetWindow(item, GW_HWNDNEXT))
  {
    if (::GetPropW(item, L"xZip.InlineButton")) continue;
    wchar_t name[32] = {};
    ::GetClassNameW(item, name, 32);
    RECT bounds;
    if (!::GetWindowRect(item, &bounds)) continue;
    const int height = bounds.bottom - bounds.top;
    if (height <= 0) continue;
    const DWORD style = (DWORD)::GetWindowLongPtrW(item, GWL_STYLE);
    const DWORD kind = style & 0xF;
    bool field = false;
    if (::lstrcmpiW(name, L"Edit") == 0)
    {
      if (style & (ES_MULTILINE | WS_VSCROLL)) continue;
      if (!preserveHeights && height != target)
        ::SetWindowPos(item, nullptr, 0, 0, bounds.right - bounds.left, target,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
      CenterEdit(item);
      field = true;
    }
    else if (::lstrcmpiW(name, L"ComboBox") == 0)
    {
      if (kind != CBS_DROPDOWN && kind != CBS_DROPDOWNLIST) continue;
      const int old = (int)::SendMessageW(item, CB_GETITEMHEIGHT, (WPARAM)-1, 0);
      if (!preserveHeights && old > 0 && height != target)
        ::SendMessageW(item, CB_SETITEMHEIGHT, (WPARAM)-1, old + target - height);
      CenterCombo(item);
      field = true;
    }
    else if (::lstrcmpiW(name, L"Button") == 0 &&
        (kind == BS_PUSHBUTTON || kind == BS_DEFPUSHBUTTON))
    {
      if (!preserveHeights && height != target)
        ::SetWindowPos(item, nullptr, 0, 0, bounds.right - bounds.left, target,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    if (field && ::GetWindowRect(item, &bounds))
    {
      ::MapWindowPoints(nullptr, Dialog, reinterpret_cast<POINT *>(&bounds), 2);
      fields.push_back(bounds);
    }
    if (chinese && (::lstrcmpiW(name, L"Static") == 0 || ::lstrcmpiW(name, L"Button") == 0))
    {
      wchar_t text[512] = {};
      const int length = ::GetWindowTextW(item, text, 512);
      const bool drive = length == 2 && text[1] == L':' &&
          ((text[0] >= L'A' && text[0] <= L'Z') || (text[0] >= L'a' && text[0] <= L'z'));
      if (!drive && length > 0 && text[length - 1] == L':')
      {
        text[length - 1] = 0xFF1A;
        ::SetWindowTextW(item, text);
      }
    }
  }
  // Align short form labels vertically with the adjacent field, leaving pure
  // text blocks and headings to their own shared row-spacing layout.
  const int maxGap = ::MulDiv(16, DpiForWindow(Dialog), 96);
  if (!preserveHeights)
  {
    for (HWND item = ::GetWindow(Dialog, GW_CHILD); item; item = ::GetWindow(item, GW_HWNDNEXT))
    {
      wchar_t name[32] = {}, text[16] = {};
      ::GetClassNameW(item, name, 32);
      if (::lstrcmpiW(name, L"Button") != 0) continue;
      ::GetWindowTextW(item, text, 16);
      if (::lstrcmpW(text, L"...") != 0 && ::lstrcmpW(text, L"\x2026") != 0) continue;
      RECT bounds;
      ::GetWindowRect(item, &bounds);
      ::MapWindowPoints(nullptr, Dialog, reinterpret_cast<POINT *>(&bounds), 2);
      for (const RECT &field : fields)
      {
        const int gap = bounds.left - field.right;
        const int delta = (bounds.top + bounds.bottom - field.top - field.bottom) / 2;
        if (gap < 0 || gap > maxGap || delta < -maxGap || delta > maxGap) continue;
        AlignBrowseButton(Dialog, item, field);
        break;
      }
    }
  }
  for (HWND item = ::GetWindow(Dialog, GW_CHILD); item; item = ::GetWindow(item, GW_HWNDNEXT))
  {
    wchar_t name[32] = {};
    ::GetClassNameW(item, name, 32);
    if (::lstrcmpiW(name, L"Static") != 0) continue;
    const LONG_PTR style = ::GetWindowLongPtrW(item, GWL_STYLE);
    const LONG_PTR kind = style & SS_TYPEMASK;
    if (kind != SS_LEFT && kind != SS_RIGHT && kind != SS_CENTER && kind != SS_LEFTNOWORDWRAP) continue;
    RECT bounds;
    ::GetWindowRect(item, &bounds);
    ::MapWindowPoints(nullptr, Dialog, reinterpret_cast<POINT *>(&bounds), 2);
    if (bounds.bottom - bounds.top > target) continue;
    for (const RECT &field : fields)
    {
      const int gap = field.left - bounds.right;
      const int delta = (bounds.top + bounds.bottom - field.top - field.bottom) / 2;
      if (gap < 0 || gap > maxGap || delta < -maxGap || delta > maxGap) continue;
      ::SetWindowLongPtrW(item, GWL_STYLE, style | SS_CENTERIMAGE);
      ::SetWindowPos(item, nullptr, bounds.left, field.top,
          bounds.right - bounds.left, field.bottom - field.top,
          SWP_NOZORDER | SWP_NOACTIVATE);
      break;
    }
  }
  NormalizeActionButtons(Dialog);
}

inline bool DrawComboItem(const DRAWITEMSTRUCT *Item)
{
  if (!Item || Item->CtlType != ODT_COMBOBOX ||
      !(::GetWindowLongPtrW(Item->hwndItem, GWL_STYLE) & CBS_OWNERDRAWFIXED))
    return false;
  HDC Dc = Item->hDC;
  const int Saved = ::SaveDC(Dc);
  HFONT Font = reinterpret_cast<HFONT>(::SendMessageW(Item->hwndItem, WM_GETFONT, 0, 0));
  if (Font)
    ::SelectObject(Dc, Font);
  HBRUSH Brush = reinterpret_cast<HBRUSH>(::SendMessageW(::GetParent(Item->hwndItem),
      ::IsWindowEnabled(Item->hwndItem) ? WM_CTLCOLORLISTBOX : WM_CTLCOLORSTATIC,
      reinterpret_cast<WPARAM>(Dc), reinterpret_cast<LPARAM>(Item->hwndItem)));
  if (!Brush)
    Brush = ::GetSysColorBrush(COLOR_WINDOW);
  if ((Item->itemState & ODS_SELECTED) && !(Item->itemState & ODS_COMBOBOXEDIT))
  {
    Brush = ::GetSysColorBrush(COLOR_HIGHLIGHT);
    ::SetTextColor(Dc, ::GetSysColor(COLOR_HIGHLIGHTTEXT));
  }
  else if (Item->itemState & ODS_DISABLED)
    ::SetTextColor(Dc, ::GetSysColor(COLOR_GRAYTEXT));
  ::FillRect(Dc, &Item->rcItem, Brush);
  ::SetBkMode(Dc, TRANSPARENT);
  if (Item->itemID != static_cast<UINT>(-1))
  {
    const LRESULT Length = ::SendMessageW(Item->hwndItem, CB_GETLBTEXTLEN, Item->itemID, 0);
    if (Length >= 0)
    {
      std::wstring Text(static_cast<size_t>(Length) + 1, L'\0');
      ::SendMessageW(Item->hwndItem, CB_GETLBTEXT, Item->itemID,
          reinterpret_cast<LPARAM>(&Text[0]));
      RECT Rect = Item->rcItem;
      const int Inset = ::MulDiv(4, DpiForWindow(Item->hwndItem), 96);
      Rect.left += Inset;
      Rect.right -= Inset;
      if (Item->itemState & ODS_COMBOBOXEDIT)
      {
        const RECT button = ComboDropdownRect(Item->hwndItem);
        if (Rect.right > button.left - Inset) Rect.right = button.left - Inset;
      }
      ::DrawTextW(Dc, Text.c_str(), static_cast<int>(Length), &Rect,
          DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX | DT_END_ELLIPSIS);
      if ((Item->itemState & ODS_FOCUS) && !(Item->itemState & ODS_NOFOCUSRECT))
        ::DrawFocusRect(Dc, &Rect);
    }
  }
  if (Saved)
    ::RestoreDC(Dc, Saved);
  return true;
}
}
// **************** NanaZip Modification End ****************
