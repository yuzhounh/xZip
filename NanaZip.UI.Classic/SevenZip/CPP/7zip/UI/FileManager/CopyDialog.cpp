// CopyDialog.cpp

#include "StdAfx.h"
#include <K7User.XZipLanguage.h>
// **************** NanaZip Modification Start ****************
#include "../../../Common/Defs.h"
#include <K7User.DialogTextLayout.h>
// **************** NanaZip Modification End ****************

#include "../../../Windows/FileName.h"
#include "../../../Windows/Control/Static.h"

#include "BrowseDialog.h"
#include "CopyDialog.h"
#include <Mile.Helpers.h>

#include <vector>
#include <string>
#include <sstream>
#include <CommCtrl.h>
#pragma comment(lib, "comctl32.lib")

#ifdef LANG
#include "LangUtils.h"
#endif

using namespace NWindows;

struct CCopyInfoRow
{
    std::wstring Key;
    std::wstring Val;
    // **************** NanaZip Modification Start ****************
    bool FileName = false;
    bool SourceHeading = false;
    // **************** NanaZip Modification End ****************
};

struct CCopyInfoSubclassData
{
    std::vector<CCopyInfoRow> Rows;
    // **************** NanaZip Modification Start ****************
    int KeyWidth = 0;
    int Gap = 0;
    int RowHeight = 0;
    int SectionGap = 0;
    int FileIndent = 0;
    HWND Tooltip = nullptr;
    // **************** NanaZip Modification End ****************
};

// **************** NanaZip Modification Start ****************
static void UpdateCopyInfoTooltips(HWND window, CCopyInfoSubclassData *data)
{
    if (!data || !data->Tooltip) return;
    RECT client;
    ::GetClientRect(window, &client);
    HDC dc = ::GetDC(window);
    if (!dc) return;
    HFONT font = (HFONT)::SendMessageW(window, WM_GETFONT, 0, 0);
    HGDIOBJ oldFont = font ? ::SelectObject(dc, font) : nullptr;
    int y = 0;
    UINT_PTR index = 0;
    for (const auto &row : data->Rows)
    {
        TOOLINFOW tool = {};
        tool.cbSize = sizeof(tool);
        tool.hwnd = window;
        tool.uId = ++index;
        ::SendMessageW(data->Tooltip, TTM_DELTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
        tool.rect = { data->KeyWidth + data->Gap + (row.FileName ? data->FileIndent : 0),
            y, client.right, y + data->RowHeight };
        y += data->RowHeight;
        if (tool.rect.bottom > client.bottom || tool.rect.right <= tool.rect.left ||
            !(row.SourceHeading || row.FileName) || row.Val.empty()) continue;
        SIZE extent = {};
        ::GetTextExtentPoint32W(dc, row.Val.c_str(), (int)row.Val.size(), &extent);
        if (extent.cx <= tool.rect.right - tool.rect.left) continue;
        tool.uFlags = TTF_SUBCLASS;
        // The rows own their full strings for the lifetime of the tooltip.
        tool.lpszText = const_cast<wchar_t *>(row.Val.c_str());
        ::SendMessageW(data->Tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
    }
    if (oldFont) ::SelectObject(dc, oldFont);
    ::ReleaseDC(window, dc);
}
// **************** NanaZip Modification End ****************

static LRESULT CALLBACK CopyInfoSubclassProc(
    HWND hWnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam,
    UINT_PTR uIdSubclass,
    DWORD_PTR dwRefData)
{
    CCopyInfoSubclassData* data = reinterpret_cast<CCopyInfoSubclassData*>(dwRefData);

    if (uMsg == WM_NCDESTROY)
    {
        // **************** NanaZip Modification Start ****************
        if (data && data->Tooltip) ::DestroyWindow(data->Tooltip);
        // **************** NanaZip Modification End ****************
        ::RemoveWindowSubclass(hWnd, CopyInfoSubclassProc, uIdSubclass);
        delete data;
        return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
    }

    // **************** NanaZip Modification Start ****************
    if (uMsg == WM_SIZE || uMsg == WM_SETFONT)
    {
        const LRESULT result = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
        UpdateCopyInfoTooltips(hWnd, data);
        return result;
    }
    // **************** NanaZip Modification End ****************

    if (uMsg == WM_PAINT && data)
    {
        PAINTSTRUCT ps;
        HDC hdc = ::BeginPaint(hWnd, &ps);
        if (hdc)
        {
            HFONT hFont = (HFONT)::SendMessageW(hWnd, WM_GETFONT, 0, 0);
            HGDIOBJ oldFont = hFont ? ::SelectObject(hdc, hFont) : nullptr;
            ::SetBkMode(hdc, TRANSPARENT);
            ::SetTextColor(hdc, ::GetSysColor(COLOR_WINDOWTEXT));

            HWND hParent = ::GetParent(hWnd);
            HBRUSH hbr = (HBRUSH)::SendMessageW(hParent, WM_CTLCOLORSTATIC, (WPARAM)hdc, (LPARAM)hWnd);
            if (!hbr)
                hbr = ::GetSysColorBrush(COLOR_BTNFACE);

            RECT clientRect;
            ::GetClientRect(hWnd, &clientRect);
            ::FillRect(hdc, &clientRect, hbr);

            // **************** NanaZip Modification Start ****************
            const int lineHeight = data->RowHeight;
            const int maxKeyWidth = data->KeyWidth;
            const int colGap = data->Gap;
            // **************** NanaZip Modification End ****************
            int y = 0;
            for (const auto& r : data->Rows)
            {
                if (y + lineHeight > clientRect.bottom && y > 0)
                    break;

                if (!r.Key.empty())
                {
                    RECT rk = { 0, y, maxKeyWidth, y + lineHeight };
                    ::DrawTextW(hdc, r.Key.c_str(), (int)r.Key.length(), &rk,
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                }
                if (!r.Val.empty())
                {
                    // **************** NanaZip Modification Start ****************
                    RECT rv = { maxKeyWidth + colGap + (r.FileName ? data->FileIndent : 0),
                        y, clientRect.right, y + lineHeight };
                    // **************** NanaZip Modification End ****************
                    ::DrawTextW(hdc, r.Val.c_str(), (int)r.Val.length(), &rv,
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_PATH_ELLIPSIS);
                }
                y += lineHeight;
            }

            if (oldFont)
                ::SelectObject(hdc, oldFont);
            ::EndPaint(hWnd, &ps);
        }
        return 0;
    }

    return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

bool CCopyDialog::OnInit()
{
  #ifdef LANG
  LangSetDlgItems(*this, NULL, 0);
  #endif

  // Remove titlebar icon
  SetIcon(ICON_SMALL, NULL);
  SetIcon(ICON_BIG, NULL);
  ::MileSetWindowCaptionColorAttribute(*this, ::GetSysColor(COLOR_BTNFACE));

  const wchar_t *t = Title.Ptr();
  bool isChinese = (XZipLanguage::IsChinese());
  if (t && (wcsstr(t, L"\x5408\x5e76") || wcsstr(t, L"Combine"))) // 合并
  {
    SetText(isChinese ? L"\x5408\x5e76" : L"Combine");
    SetItemText(IDT_COPY, isChinese ? L"\x5408\x5e76\x5230(&T)\xFF1A" : L"&Combine to:");
  }
  else if (t && (wcsstr(t, L"\x79fb\x52a8") || wcsstr(t, L"Move"))) // 移动
  {
    SetText(isChinese ? L"\x79fb\x52a8\x5230" : L"Move to");
    SetItemText(IDT_COPY, isChinese ? L"\x76ee\x6807\x6587\x4ef6\x5939(&T)\xFF1A" : L"&Destination folder:");
  }
  else
  {
    SetText(isChinese ? L"\x590d\x5236\x5230" : L"Copy to");
    SetItemText(IDT_COPY, isChinese ? L"\x76ee\x6807\x6587\x4ef6\x5939(&T)\xFF1A" : L"&Destination folder:");
  }

  _path.Attach(GetItem(IDC_COPY));
  FOR_VECTOR (i, Strings)
    _path.AddString(Strings[i]);
  _path.SetText(Value);

  HWND hInfo = GetItem(IDT_COPY_INFO);
  if (hInfo)
  {
    SetItemText(IDT_COPY_INFO, L"");
    CCopyInfoSubclassData* data = new CCopyInfoSubclassData();

    const wchar_t* p = Info.Ptr();
    if (p)
    {
      std::wistringstream ss(p);
      std::wstring line;
      // **************** NanaZip Modification Start ****************
      bool sourceFiles = false;
      // **************** NanaZip Modification End ****************
      while (std::getline(ss, line))
      {
        if (!line.empty() && line.back() == L'\r')
          line.pop_back();

        size_t first = line.find_first_not_of(L" \t");
        if (first == std::wstring::npos)
        {
          // **************** NanaZip Modification Start ****************
          // Blank text rows are spacing, not information rows.
          // **************** NanaZip Modification End ****************
          continue;
        }

        auto colon = line.find_first_of(L":\uFF1A");
        // **************** NanaZip Modification Start ****************
        if (!(sourceFiles && first > 0) && colon != std::wstring::npos && colon > 1 &&
            !(colon + 1 < line.size() && (line[colon + 1] == L'/' || line[colon + 1] == L'\\')))
        // **************** NanaZip Modification End ****************
        {
          std::wstring key = line.substr(0, colon);
          size_t kfirst = key.find_first_not_of(L" \t");
          size_t klast = key.find_last_not_of(L" \t");
          if (kfirst != std::wstring::npos)
            key = key.substr(kfirst, klast - kfirst + 1);
          else
            key.clear();

          size_t vstart = colon;
          while (vstart < line.size() && (line[vstart] == L':' || line[vstart] == L'\uFF1A' || line[vstart] == L' ' || line[vstart] == L'\t'))
          {
            vstart++;
          }
          std::wstring val = (vstart < line.size()) ? line.substr(vstart) : L"";
          size_t vlast = val.find_last_not_of(L" \t");
          if (vlast != std::wstring::npos)
            val = val.substr(0, vlast + 1);

          // **************** NanaZip Modification Start ****************
          const bool source = key == L"原文件" || key == L"源文件" ||
              key == L"Source" || key == L"Source files";
          sourceFiles = source;
          const wchar_t *colonText = isChinese ? L"\xFF1A" :
              NanaZipDialogLayout::LabelColon(key.c_str());
          data->Rows.push_back({ key + colonText, val, false, source });
          // **************** NanaZip Modification End ****************
        }
        else
        {
          // **************** NanaZip Modification Start ****************
          std::wstring val = sourceFiles && line.compare(0, 2, L"  ") == 0 ?
              line.substr(2) : line.substr(first);
          // **************** NanaZip Modification End ****************
          // **************** NanaZip Modification Start ****************
          if (!sourceFiles)
          {
            const size_t vlast = val.find_last_not_of(L" \t");
            if (vlast != std::wstring::npos) val.resize(vlast + 1);
          }
          data->Rows.push_back({ L"", val, sourceFiles, false });
          // **************** NanaZip Modification End ****************
        }
      }
    }

    // **************** NanaZip Modification Start ****************
    // Measure one key column for the destination selector and every info row.
    HDC dc = ::GetDC(hInfo);
    HFONT font = (HFONT)::SendMessageW(hInfo, WM_GETFONT, 0, 0);
    HGDIOBJ oldFont = font ? ::SelectObject(dc, font) : nullptr;
    data->Gap = Units_To_Pixels_X(6);
    data->RowHeight = NanaZipDialogLayout::TextRowHeight(hInfo);
    data->SectionGap = NanaZipDialogLayout::TextSectionGap(hInfo);
    SIZE spaces = {};
    ::GetTextExtentPoint32W(dc, L"    ", 4, &spaces);
    data->FileIndent = spaces.cx;
    for (const auto &row : data->Rows)
    {
      SIZE size = {};
      ::GetTextExtentPoint32W(dc, row.Key.c_str(), (int)row.Key.size(), &size);
      data->KeyWidth = MyMax(data->KeyWidth, (int)size.cx);
    }
    wchar_t destinationLabel[256];
    ::GetWindowTextW(GetItem(IDT_COPY), destinationLabel, ARRAY_SIZE(destinationLabel));
    RECT measured = {};
    ::DrawTextW(dc, destinationLabel, -1, &measured, DT_CALCRECT | DT_SINGLELINE);
    data->KeyWidth = MyMax(data->KeyWidth, (int)measured.right);
    if (oldFont) ::SelectObject(dc, oldFont);
    ::ReleaseDC(hInfo, dc);

    RECT infoRect, pathRect, browseRect, buttonRect, client, outer;
    GetClientRectOfItem(IDT_COPY_INFO, infoRect);
    GetClientRectOfItem(IDC_COPY, pathRect);
    GetClientRectOfItem(IDB_COPY_SET_PATH, browseRect);
    GetClientRectOfItem(IDCANCEL, buttonRect);
    GetClientRect(&client);
    GetWindowRect(&outer);
    const int valueX = infoRect.left + data->KeyWidth + data->Gap;
    ::SetWindowLongPtrW(GetItem(IDT_COPY), GWL_STYLE,
        ::GetWindowLongPtrW(GetItem(IDT_COPY), GWL_STYLE) | SS_CENTERIMAGE);
    MoveItem(IDT_COPY, infoRect.left, pathRect.top, data->KeyWidth,
        pathRect.bottom - pathRect.top);
    MoveItem(IDC_COPY, valueX, pathRect.top,
        MyMax((int)browseRect.left - Units_To_Pixels_X(4) - valueX, 1),
        pathRect.bottom - pathRect.top);
    NanaZipDialogLayout::AlignBrowseButton(*this, GetItem(IDB_COPY_SET_PATH), pathRect);
    const int gapY = Units_To_Pixels_Y(6);
    const int infoTop = pathRect.bottom + gapY;
    int infoHeight = MyMax((int)data->Rows.size(), 4) * data->RowHeight;
    MoveItem(IDT_COPY_INFO, infoRect.left, infoTop,
        infoRect.right - infoRect.left, infoHeight);
    const int buttonY = infoTop + infoHeight + gapY + data->SectionGap;
    const int buttons[] = { IDOK, IDCANCEL, IDB_COPY_EXTRACT_ALL };
    for (unsigned i = 0; i < ARRAY_SIZE(buttons); i++)
    {
      RECT bounds;
      GetClientRectOfItem(buttons[i], bounds);
      MoveItem(buttons[i], bounds.left, buttonY,
          bounds.right - bounds.left, bounds.bottom - bounds.top);
    }
    const int clientHeight = buttonY + buttonRect.bottom - buttonRect.top + Units_To_Pixels_Y(8);
    ::SetWindowPos(*this, nullptr, 0, 0, outer.right - outer.left,
        clientHeight + (outer.bottom - outer.top) - (client.bottom - client.top),
        SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    // **************** NanaZip Modification End ****************

    ::SetWindowSubclass(hInfo, CopyInfoSubclassProc, 1, reinterpret_cast<DWORD_PTR>(data));
    // **************** NanaZip Modification Start ****************
    // Static controls must receive their own mouse messages for row hit testing.
    ::SetWindowLongPtrW(hInfo, GWL_STYLE, ::GetWindowLongPtrW(hInfo, GWL_STYLE) | SS_NOTIFY);
    data->Tooltip = ::CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
        WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
        hInfo, nullptr, nullptr, nullptr);
    if (data->Tooltip)
    {
        ::SendMessageW(data->Tooltip, TTM_SETMAXTIPWIDTH, 0,
            ::MulDiv(640, NanaZipDialogLayout::DpiForWindow(hInfo), 96));
        ::SendMessageW(data->Tooltip, WM_SETFONT,
            ::SendMessageW(hInfo, WM_GETFONT, 0, 0), FALSE);
        UpdateCopyInfoTooltips(hInfo, data);
    }
    // **************** NanaZip Modification End ****************
    ::InvalidateRect(hInfo, NULL, TRUE);
  }

  if (m_ShowExtractAll)
  {
    SetItemText(IDB_COPY_EXTRACT_ALL, isChinese ? L"\x5168\x90e8\x89e3\x538b(&A)" : L"Extract &all"); // "全部解压(&A)"
    ShowItem_Bool(IDB_COPY_EXTRACT_ALL, true);
  }
  else
  {
    ShowItem_Bool(IDB_COPY_EXTRACT_ALL, false);
  }

  return CModalDialog::OnInit();
}

bool CCopyDialog::OnSize(WPARAM /* wParam */, int /* xSize */, int /* ySize */)
{
  return false;
}

bool CCopyDialog::OnButtonClicked(int buttonID, HWND buttonHWND)
{
  switch (buttonID)
  {
    case IDB_COPY_SET_PATH:
      OnButtonSetPath();
      return true;
    case IDB_COPY_EXTRACT_ALL:
      _path.GetText(Value);
      End(IDRETRY);
      return true;
  }
  return CModalDialog::OnButtonClicked(buttonID, buttonHWND);
}

void CCopyDialog::OnButtonSetPath()
{
  UString currentPath;
  _path.GetText(currentPath);

  const UString title = LangString(IDS_SET_FOLDER);

  UString resultPath;
  if (!MyBrowseForFolder(*this, title, currentPath, resultPath))
    return;
  NFile::NName::NormalizeDirPathPrefix(resultPath);
  _path.SetCurSel(-1);
  _path.SetText(resultPath);
}

void CCopyDialog::OnOK()
{
  _path.GetText(Value);
  CModalDialog::OnOK();
}
