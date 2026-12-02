// CopyDialog.cpp

#include "StdAfx.h"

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
};

struct CCopyInfoSubclassData
{
    std::vector<CCopyInfoRow> Rows;
};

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
        ::RemoveWindowSubclass(hWnd, CopyInfoSubclassProc, uIdSubclass);
        delete data;
        return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
    }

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

            TEXTMETRICW tm = {};
            ::GetTextMetricsW(hdc, &tm);
            const int lineHeight = tm.tmHeight + 2;

            int maxKeyWidth = 0;
            for (const auto& r : data->Rows)
            {
                if (!r.Key.empty())
                {
                    SIZE sz = {};
                    ::GetTextExtentPoint32W(hdc, r.Key.c_str(), (int)r.Key.length(), &sz);
                    if (sz.cx > maxKeyWidth)
                        maxKeyWidth = sz.cx;
                }
            }

            const int colGap = (maxKeyWidth > 0) ? 12 : 0;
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
                    RECT rv = { maxKeyWidth + colGap, y, clientRect.right, y + lineHeight };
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
  bool isChinese = (PRIMARYLANGID(::GetUserDefaultUILanguage()) == LANG_CHINESE);
  if (t && (wcsstr(t, L"\x5408\x5e76") || wcsstr(t, L"Combine"))) // 合并
  {
    SetText(isChinese ? L"\x5408\x5e76" : L"Combine");
    SetItemText(IDT_COPY, isChinese ? L"\x5408\x5e76\x5230(&T):" : L"&Combine to:");
  }
  else if (t && (wcsstr(t, L"\x79fb\x52a8") || wcsstr(t, L"Move"))) // 移动
  {
    SetText(isChinese ? L"\x79fb\x52a8\x5230" : L"Move to");
    SetItemText(IDT_COPY, isChinese ? L"\x76ee\x6807\x6587\x4ef6\x5939(&T):" : L"&Destination folder:");
  }
  else
  {
    SetText(isChinese ? L"\x590d\x5236\x5230" : L"Copy to");
    SetItemText(IDT_COPY, isChinese ? L"\x76ee\x6807\x6587\x4ef6\x5939(&T):" : L"&Destination folder:");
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
      bool inSourceFiles = false;
      while (std::getline(ss, line))
      {
        if (!line.empty() && line.back() == L'\r')
          line.pop_back();

        size_t first = line.find_first_not_of(L" \t");
        if (first == std::wstring::npos)
        {
          data->Rows.push_back({ L"", L"" });
          continue;
        }

        auto colon = line.find_first_of(L":\uFF1A");
        if (colon != std::wstring::npos && colon > 1 &&
            !(colon + 1 < line.size() && (line[colon + 1] == L'/' || line[colon + 1] == L'\\')))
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

          if (key.find(L"\u6E90\u6587\u4EF6") != std::wstring::npos || key.find(L"Source") != std::wstring::npos)
            inSourceFiles = true;

          data->Rows.push_back({ key + L":", val });
        }
        else
        {
          std::wstring val = line.substr(first);
          size_t vlast = val.find_last_not_of(L" \t");
          if (vlast != std::wstring::npos)
            val = val.substr(0, vlast + 1);

          data->Rows.push_back({ L"", val });
        }
      }
    }

    ::SetWindowSubclass(hInfo, CopyInfoSubclassProc, 1, reinterpret_cast<DWORD_PTR>(data));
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
