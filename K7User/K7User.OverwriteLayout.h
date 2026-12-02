// **************** NanaZip Modification Start ****************
#include <K7User.XZipLanguage.h>
#pragma once
#include "K7User.DialogCaption.h"
#include "K7User.DialogTextLayout.h"
#include <algorithm>
#include <string>
#include <vector>

namespace NanaZipOverwriteLayout
{
inline std::vector<std::wstring> Lines(HWND item)
{
  const int length = ::GetWindowTextLengthW(item);
  std::wstring text(length + 1, L'\0');
  text.resize(::GetWindowTextW(item, &text[0], length + 1));
  std::vector<std::wstring> lines;
  size_t begin = 0;
  do
  {
    size_t end = text.find(L'\n', begin);
    std::wstring line = text.substr(begin, end == std::wstring::npos ? end : end - begin);
    if (!line.empty() && line.back() == L'\r') line.pop_back();
    lines.push_back(line);
    if (end == std::wstring::npos) break;
    begin = end + 1;
  } while (true);
  lines.resize(3);
  return lines;
}
inline void Place(HWND item, int x, int y, int width, int height)
{
  ::SetWindowPos(item, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
}
inline void Apply(HWND window, const wchar_t* path, int oldText, int newText,
    int oldIcon, int newIcon, bool extra)
{
  const bool chinese = XZipLanguage::IsChinese();
  auto existing = Lines(::GetDlgItem(window, oldText));
  auto incoming = Lines(::GetDlgItem(window, newText));
  RECT unit = { 0, 0, 8, 8 }, client;
  ::MapDialogRect(window, &unit);
  ::GetClientRect(window, &client);
  const int margin = unit.right, gap = unit.right * 2;
  const int width = client.right - margin * 2;
  const int column = (width - gap) / 2;
  HFONT font = reinterpret_cast<HFONT>(::SendMessageW(window, WM_GETFONT, 0, 0));
  HDC dc = ::GetDC(window);
  HGDIOBJ previous = ::SelectObject(dc, font);
  const int lineHeight = NanaZipDialogLayout::TextRowHeight(window);
  auto make = [&](const wchar_t* text, int id, DWORD style = SS_NOPREFIX) -> HWND
  {
    HWND item = ::CreateWindowExW(0, L"Static", text, WS_CHILD | WS_VISIBLE | style,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    ::SendMessageW(item, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    return item;
  };
  int y = unit.bottom;
  Place(::GetDlgItem(window, 3501), margin, y, width, lineHeight);
  y += lineHeight + unit.bottom;
  HWND pathItem = ::CreateWindowExW(0, L"Edit", path,
      WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_READONLY | ES_AUTOHSCROLL,
      margin, y, width, lineHeight, window, reinterpret_cast<HMENU>(3530), nullptr, nullptr);
  ::SendMessageW(pathItem, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
  y += lineHeight + unit.bottom * 2;
  ::SetWindowTextW(::GetDlgItem(window, 3502), chinese ? L"\u5df2\u6709\u6587\u4ef6" : L"Existing file");
  ::SetWindowTextW(::GetDlgItem(window, 3503), chinese ? L"\u5f85\u89e3\u538b\u6587\u4ef6" : L"Incoming file");
  Place(::GetDlgItem(window, 3502), margin, y, column, lineHeight);
  Place(::GetDlgItem(window, 3503), margin + column + gap, y, column, lineHeight);
  y += lineHeight + unit.bottom;
  RECT iconRect;
  ::GetWindowRect(::GetDlgItem(window, oldIcon), &iconRect);
  const int iconWidth = iconRect.right - iconRect.left;
  const int iconHeight = iconRect.bottom - iconRect.top;
  const int textWidth = column - iconWidth - margin;
  const int top = y;
  for (int row = 0; row < 3; ++row)
  {
    RECT left = { 0, 0, textWidth, 0 }, right = left;
    ::DrawTextW(dc, existing[row].c_str(), -1, &left, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    ::DrawTextW(dc, incoming[row].c_str(), -1, &right, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    const int height = (std::max)(lineHeight, (int)(std::max)(left.bottom, right.bottom));
    HWND a = row ? make(existing[row].c_str(), 3531 + row) : ::GetDlgItem(window, oldText);
    HWND b = row ? make(incoming[row].c_str(), 3534 + row) : ::GetDlgItem(window, newText);
    ::SetWindowTextW(a, existing[row].c_str());
    ::SetWindowTextW(b, incoming[row].c_str());
    Place(a, margin + iconWidth + margin, y, textWidth, height);
    Place(b, margin + column + gap + iconWidth + margin, y, textWidth, height);
    y += height;
  }
  ::SelectObject(dc, previous);
  ::ReleaseDC(window, dc);
  Place(::GetDlgItem(window, oldIcon), margin, top + (y - top - iconHeight) / 2, iconWidth, iconHeight);
  Place(::GetDlgItem(window, newIcon), margin + column + gap,
      top + (y - top - iconHeight) / 2, iconWidth, iconHeight);
  y += unit.bottom * 2;
  RECT button = { 0, 0, 0, 14 };
  ::MapDialogRect(window, &button);
  const int buttonWidth = (width - margin * 2) / 3;
  const int ids[] = { IDYES, IDNO, 3505, 440, 441, IDCANCEL };
  const wchar_t* zh[] = { L"\u66ff\u6362\u5f53\u524d(&Y)", L"\u8df3\u8fc7\u5f53\u524d(&N)",
    L"\u81ea\u52a8\u91cd\u547d\u540d(&U)", L"\u5168\u90e8\u66ff\u6362(&A)",
    L"\u5168\u90e8\u8df3\u8fc7(&L)", L"\u53d6\u6d88" };
  const wchar_t* en[] = { L"Replace (&Y)", L"Skip (&N)", L"Auto rename (&U)",
    L"Replace all (&A)", L"Skip all (&L)", L"Cancel" };
  for (int i = 0; i < 6; ++i)
  {
    HWND item = ::GetDlgItem(window, ids[i]);
    ::SetWindowTextW(item, chinese ? zh[i] : en[i]);
    const int col = extra ? i % 3 : (i == 5 ? 2 : i);
    const int row = extra ? i / 3 : 0;
    if (!extra && i != 0 && i != 1 && i != 5) continue;
    Place(item, margin + col * (buttonWidth + margin), y + row * (button.bottom + unit.bottom),
        buttonWidth, button.bottom);
  }
  y += (extra ? 2 : 1) * (button.bottom + unit.bottom);
  RECT outer;
  ::GetWindowRect(window, &outer);
  ::SetWindowPos(window, nullptr, 0, 0, outer.right - outer.left,
      outer.bottom - outer.top + y - client.bottom, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  NanaZipDialogCaption::Install(window);
}
}
// **************** NanaZip Modification End ****************
