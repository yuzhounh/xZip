// **************** NanaZip Modification Start ****************
#pragma once

#include "K7User.DialogTextLayout.h"

// Included after the operation host's ProgressDialog2Res.h. Both native hosts
// use the same control IDs, fonts and layout for their archive operations.
namespace NanaZipProgressLayout
{
static const UINT kDpiChanged = 0x02E0;  // WM_DPICHANGED in newer SDK feature levels.
static const UINT kRelayout = WM_APP + 0x4E7;

struct Field { int label; int value; };
static const Field kArchiveFields[][2] = {
  {{IDT_PROGRESS_ELAPSED, IDT_PROGRESS_ELAPSED_VAL}, {IDT_PROGRESS_TOTAL, IDT_PROGRESS_TOTAL_VAL}},
  {{IDT_PROGRESS_REMAINING, IDT_PROGRESS_REMAINING_VAL}, {IDT_PROGRESS_PROCESSED, IDT_PROGRESS_PROCESSED_VAL}},
  {{IDT_PROGRESS_SPEED, IDT_PROGRESS_SPEED_VAL}, {IDT_PROGRESS_PACKED, IDT_PROGRESS_PACKED_VAL}},
  {{IDT_PROGRESS_FILES, IDT_PROGRESS_FILES_VAL}, {IDT_PROGRESS_RATIO, IDT_PROGRESS_RATIO_VAL}}
};
static const Field kTransferFields[][2] = {
  {{IDT_PROGRESS_ELAPSED, IDT_PROGRESS_ELAPSED_VAL}, {IDT_PROGRESS_TOTAL, IDT_PROGRESS_TOTAL_VAL}},
  {{IDT_PROGRESS_REMAINING, IDT_PROGRESS_REMAINING_VAL}, {IDT_PROGRESS_PROCESSED, IDT_PROGRESS_PROCESSED_VAL}},
  {{IDT_PROGRESS_FILES, IDT_PROGRESS_FILES_VAL}, {IDT_PROGRESS_SPEED, IDT_PROGRESS_SPEED_VAL}}
};

inline int TextWidth(HDC dc, const wchar_t *text, int length)
{
  SIZE size = {};
  if (dc && length) ::GetTextExtentPoint32W(dc, text, length, &size);
  return size.cx;
}

struct Metrics
{
  HWND dialog;
  UINT dpi;
  const Field (*fields)[2];
  int rows, labelWidth[2] = {}, errorLabelWidth, buttonWidth, buttonHeight, margin, columnGap, pitch;
  int statsTop, pathTop, barTop, barHeight, errorTop, listTop, listHeight, minWidth, minHeight;

  int Dip(int value) const { return ::MulDiv(value, dpi, 96); }

  Metrics(HWND window, bool archive, bool path, bool errors):
      Metrics(window, archive, path, errors, NanaZipDialogLayout::DpiForWindow(window)) {}

  Metrics(HWND window, bool archive, bool path, bool errors, UINT windowDpi):
      dialog(window), dpi(windowDpi),
      fields(archive ? kArchiveFields : kTransferFields), rows(archive ? 4 : 3)
  {
    margin = Dip(16);
    columnGap = Dip(20);
    HWND label = ::GetDlgItem(dialog, IDT_PROGRESS_ELAPSED);
    pitch = NanaZipDialogLayout::TextRowHeight(label, dpi);
    buttonHeight = NanaZipDialogLayout::ControlHeightForDpi(dpi);
    RECT dlu = {0, 0, 64, 0};
    ::MapDialogRect(dialog, &dlu);
    buttonWidth = dlu.right;

    HDC dc = ::GetDC(dialog);
    HFONT font = reinterpret_cast<HFONT>(::SendMessageW(label, WM_GETFONT, 0, 0));
    HGDIOBJ old = dc && font ? ::SelectObject(dc, font) : nullptr;
    wchar_t caption[256];
    for (int row = 0; row < rows; ++row)
      for (int col = 0; col < 2; ++col)
      {
        int len = ::GetDlgItemTextW(dialog, fields[row][col].label, caption, 256);
        labelWidth[col] = (std::max)(labelWidth[col], TextWidth(dc, caption, len));
      }
    const int errorLength = ::GetDlgItemTextW(dialog, IDT_PROGRESS_ERRORS, caption, 256);
    errorLabelWidth = TextWidth(dc, caption, errorLength) + Dip(4);
    const int buttons[] = { IDB_PROGRESS_BACKGROUND, IDB_PAUSE, IDCANCEL };
    for (int id : buttons)
    {
      int len = ::GetDlgItemTextW(dialog, id, caption, 256);
      buttonWidth = (std::max)(buttonWidth, TextWidth(dc, caption, len) + Dip(24));
    }
    const wchar_t sample[] = L"99999999 / 99999999";
    int valueWidth = TextWidth(dc, sample, ARRAYSIZE(sample) - 1);
    if (old) ::SelectObject(dc, old);
    if (dc) ::ReleaseDC(dialog, dc);
    minWidth = 2 * ((std::max)(labelWidth[0], labelWidth[1]) + Dip(8) + valueWidth) + columnGap;
    minWidth = 2 * margin + (std::max)(minWidth, 3 * buttonWidth + 2 * Dip(8));

    barHeight = Dip(12);
    statsTop = path ? margin : margin + barHeight + Dip(10);
    pathTop = statsTop + rows * pitch + Dip(6);
    barTop = path ? pathTop + pitch + Dip(4) : margin;
    const int bodyBottom = path ? barTop + barHeight : statsTop + rows * pitch;
    errorTop = bodyBottom + Dip(8);
    listTop = errorTop + pitch;
    // Three fully visible messages, including the native borders and scrollbar.
    listHeight = 3 * (NanaZipDialogLayout::TextHeight(label) + Dip(4)) + Dip(20);
    minHeight = (errors ? listTop + listHeight : bodyBottom) + Dip(14) + buttonHeight + margin;
  }

  void Place(int id, int x, int y, int width, int height) const
  {
    ::SetWindowPos(::GetDlgItem(dialog, id), nullptr, x, y, (std::max)(1, width),
        (std::max)(1, height), SWP_NOZORDER | SWP_NOACTIVATE);
  }

  void Layout(int width, int height, bool path, bool errors) const
  {
    const int inner = width - 2 * margin;
    const int half = (inner - columnGap) / 2;
    for (int row = 0; row < rows; ++row)
      for (int col = 0; col < 2; ++col)
      {
        const int x = margin + col * (half + columnGap);
        const int y = statsTop + row * pitch;
        Place(fields[row][col].label, x, y, labelWidth[col] + Dip(2), pitch);
        const int offset = labelWidth[col] + Dip(8);
        Place(fields[row][col].value, x + offset, y, half - offset, pitch);
      }
    if (path) Place(IDT_PROGRESS_FILE_NAME, margin, pathTop, inner, pitch);
    Place(IDC_PROGRESS1, margin, barTop, inner, barHeight);
    const int buttonY = height - margin - buttonHeight;
    if (errors)
    {
      Place(IDT_PROGRESS_ERRORS, margin, errorTop, errorLabelWidth, pitch);
      Place(IDT_PROGRESS_ERRORS_VAL, margin + errorLabelWidth + Dip(4), errorTop,
          inner - errorLabelWidth - Dip(4), pitch);
      Place(IDL_PROGRESS_MESSAGES, margin, listTop, inner, buttonY - Dip(14) - listTop);
    }
    const int ids[] = { IDCANCEL, IDB_PAUSE, IDB_PROGRESS_BACKGROUND };
    int x = width - margin - buttonWidth;
    for (int id : ids)
    {
      Place(id, x, buttonY, buttonWidth, buttonHeight);
      x -= buttonWidth + Dip(8);
    }
  }

  SIZE MinimumOuter(RECT &outer, RECT &work) const
  {
    RECT client;
    ::GetWindowRect(dialog, &outer);
    ::GetClientRect(dialog, &client);
    MONITORINFO monitor = { sizeof(monitor) };
    if (::GetMonitorInfoW(::MonitorFromWindow(dialog, MONITOR_DEFAULTTONEAREST), &monitor))
      work = monitor.rcWork;
    else
      ::SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    SIZE result = { minWidth + outer.right - outer.left - client.right,
        minHeight + outer.bottom - outer.top - client.bottom };
    result.cx = (std::min)(result.cx, work.right - work.left);
    result.cy = (std::min)(result.cy, work.bottom - work.top);
    return result;
  }

  void Fit(bool initial) const
  {
    if (::IsZoomed(dialog) || ::IsIconic(dialog)) return;
    RECT outer = {}, work = {};
    const SIZE minimum = MinimumOuter(outer, work);
    const int oldWidth = outer.right - outer.left, oldHeight = outer.bottom - outer.top;
    int width = (std::max)(static_cast<int>(minimum.cx), initial ? Dip(520) : oldWidth);
    width = (std::min)(width, static_cast<int>(work.right - work.left));
    int height = initial ? minimum.cy : (std::max)(static_cast<int>(minimum.cy), oldHeight);
    height = (std::min)(height, static_cast<int>(work.bottom - work.top));
    int x = initial ? outer.left + (oldWidth - width) / 2 : outer.left;
    int y = initial ? outer.top + (oldHeight - height) / 2 : outer.top;
    x = (std::clamp)(x, int(work.left), (std::max)(int(work.left), int(work.right) - width));
    y = (std::clamp)(y, int(work.top), (std::max)(int(work.top), int(work.bottom) - height));
    if (x != outer.left || y != outer.top || width != oldWidth || height != oldHeight)
      ::SetWindowPos(dialog, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
  }
};

inline HWND CreatePathTip(HWND dialog)
{
  HWND tip = ::CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE, TOOLTIPS_CLASSW, nullptr,
      WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, CW_USEDEFAULT, CW_USEDEFAULT,
      CW_USEDEFAULT, CW_USEDEFAULT, dialog, nullptr, nullptr, nullptr);
  if (tip)
  {
    TOOLINFOW tool = { sizeof(tool) };
    tool.hwnd = dialog;
    tool.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    tool.uId = reinterpret_cast<UINT_PTR>(::GetDlgItem(dialog, IDT_PROGRESS_FILE_NAME));
    tool.lpszText = const_cast<wchar_t *>(L"");
    ::SendMessageW(tip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
  }
  return tip;
}

inline std::wstring ShortenPath(HDC dc, const std::wstring &text, int width)
{
  const int length = static_cast<int>(text.size());
  if (!dc || TextWidth(dc, text.c_str(), length) <= width) return text;
  const std::wstring ellipsis = L"\u2026";
  const int room = width - TextWidth(dc, ellipsis.c_str(), 1);
  if (room <= 0) return ellipsis;
  const auto slash = text.find_last_of(L"\\/");
  int tail = slash == std::wstring::npos ? length : static_cast<int>(slash);
  int tailWidth = TextWidth(dc, text.c_str() + tail, length - tail);
  if (tail == length || tailWidth > room * 3 / 4)
  {
    int low = 0, high = length;
    while (low < high)
    {
      int mid = low + (high - low) / 2;
      if (TextWidth(dc, text.c_str() + mid, length - mid) > room / 2) low = mid + 1;
      else high = mid;
    }
    tail = low;
    if (tail < length && IS_LOW_SURROGATE(text[tail])) ++tail;
    tailWidth = TextWidth(dc, text.c_str() + tail, length - tail);
  }
  int head = 0;
  SIZE size;
  ::GetTextExtentExPointW(dc, text.c_str(), tail, (std::max)(0, room - tailWidth),
      &head, nullptr, &size);
  if (head && IS_HIGH_SURROGATE(text[head - 1])) --head;
  return text.substr(0, head) + ellipsis + text.substr(tail);
}

inline void SetPath(HWND dialog, HWND tip, const wchar_t *status, const wchar_t *title,
    const wchar_t *path)
{
  std::wstring full;
  if (*status && ::lstrcmpW(status, title)) full = status;
  if (*path)
  {
    if (!full.empty()) full += L"  ";
    full += path;
  }
  HWND line = ::GetDlgItem(dialog, IDT_PROGRESS_FILE_NAME);
  RECT rect;
  ::GetClientRect(line, &rect);
  HDC dc = ::GetDC(line);
  HFONT font = reinterpret_cast<HFONT>(::SendMessageW(line, WM_GETFONT, 0, 0));
  HGDIOBJ old = dc && font ? ::SelectObject(dc, font) : nullptr;
  const std::wstring shown = ShortenPath(dc, full, rect.right);
  if (old) ::SelectObject(dc, old);
  if (dc) ::ReleaseDC(line, dc);
  ::SetWindowTextW(line, shown.c_str());
  if (tip)
  {
    TOOLINFOW tool = { sizeof(tool) };
    tool.hwnd = dialog;
    tool.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    tool.uId = reinterpret_cast<UINT_PTR>(line);
    tool.lpszText = const_cast<wchar_t *>(shown == full ? L"" : full.c_str());
    ::SendMessageW(tip, TTM_SETMAXTIPWIDTH, 0, ::MulDiv(580, NanaZipDialogLayout::DpiForWindow(dialog), 96));
    ::SendMessageW(tip, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&tool));
  }
}
}
// **************** NanaZip Modification End ****************
