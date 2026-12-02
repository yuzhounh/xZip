// FoldersPage.cpp

#include "StdAfx.h"

#include "FoldersPageRes.h"
#include "FoldersPage.h"

#include "../FileManager/BrowseDialog.h"
#include "../FileManager/LangUtils.h"
// **************** NanaZip Modification Start ****************
#include <K7User.DialogTextLayout.h>
// **************** NanaZip Modification End ****************

using namespace NWindows;

// **************** NanaZip Modification Start ****************
// The "Specified:" path box is disabled while another working folder mode is
// active.  A disabled edit gets a fill that is nearly the same as the page
// background, so the box looks like an empty gap.  While it is disabled an
// owner drawn plate is placed on top of it: light gray fill, thin border and
// the current path in gray.  As soon as the box is enabled the plate is hidden
// and the normal themed edit is shown, so it then matches the three edit boxes
// of the Editor page.
static const int kPathShadeID = 4001;
static const int kBrowseShadeID = 4002;
static const UINT kRefreshPathShadesMessage = WM_APP + 0x4E5;

struct CPathShadeColors
{
  COLORREF Fill;
  COLORREF Border;
  COLORREF Text;
};

static CPathShadeColors GetPathShadeColors(HWND page, HDC dc)
{
  HIGHCONTRASTW contrast = {};
  contrast.cbSize = sizeof(contrast);
  if (::SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
      (contrast.dwFlags & HCF_HIGHCONTRASTON))
    return { ::GetSysColor(COLOR_BTNFACE), ::GetSysColor(COLOR_BTNTEXT),
        ::GetSysColor(COLOR_GRAYTEXT) };

  // Ask the existing dialog theme for its effective background instead of
  // querying the registry or maintaining another dark-mode preference.
  COLORREF background = ::GetSysColor(COLOR_BTNFACE);
  const int saved = ::SaveDC(dc);
  if (saved)
  {
    ::SetBkColor(dc, background);
    HBRUSH brush = reinterpret_cast<HBRUSH>(::SendMessageW(page, WM_CTLCOLORDLG,
        reinterpret_cast<WPARAM>(dc), reinterpret_cast<LPARAM>(page)));
    LOGBRUSH info = {};
    background = ::GetBkColor(dc);
    if (brush && ::GetObjectW(brush, sizeof(info), &info) && info.lbStyle == BS_SOLID)
      background = info.lbColor;
    ::RestoreDC(dc, saved);
  }
  const unsigned luminance = 299 * GetRValue(background) +
      587 * GetGValue(background) + 114 * GetBValue(background);
  if (luminance < 128000)
    return { RGB(0x20, 0x20, 0x20), RGB(0x50, 0x50, 0x50), RGB(0xA0, 0xA0, 0xA0) };
  // Preserve the customized light-theme appearance.
  return { RGB(0xF5, 0xF5, 0xF5), RGB(0xD4, 0xD4, 0xD4), RGB(0x80, 0x80, 0x80) };
}

static void RefreshPathShade(HWND page, HWND shade, HWND control)
{
  RECT bounds = {};
  if (!shade || !control || !::GetWindowRect(control, &bounds))
    return;
  ::MapWindowPoints(NULL, page, reinterpret_cast<POINT *>(&bounds), 2);
  ::SetWindowPos(shade, NULL, bounds.left, bounds.top,
      bounds.right - bounds.left, bounds.bottom - bounds.top,
      SWP_NOZORDER | SWP_NOACTIVATE);
  ::InvalidateRect(shade, NULL, TRUE);
}

static void DrawPathShade(const DRAWITEMSTRUCT &dis, HWND pathEdit, bool browseButton)
{
  HDC dc = dis.hDC;
  RECT rc = dis.rcItem;
  const CPathShadeColors colors = GetPathShadeColors(::GetParent(pathEdit), dc);
  const UINT dpi = NanaZipDialogLayout::DpiForWindow(pathEdit);

  const HBRUSH fill = ::CreateSolidBrush(colors.Fill);
  ::FillRect(dc, &rc, fill);
  ::DeleteObject(fill);

  const HPEN pen = ::CreatePen(PS_SOLID, ::MulDiv(1, dpi, 96), colors.Border);
  HGDIOBJ oldPen = ::SelectObject(dc, pen);
  HGDIOBJ oldBrush = ::SelectObject(dc, ::GetStockObject(NULL_BRUSH));
  ::Rectangle(dc, rc.left, rc.top, rc.right, rc.bottom);
  ::SelectObject(dc, oldBrush);
  ::SelectObject(dc, oldPen);
  ::DeleteObject(pen);

  wchar_t text[1024];
  text[0] = 0;
  ::GetWindowTextW(pathEdit, text, ARRAY_SIZE(text));
  if (!text[0])
    return;

  HFONT font = (HFONT)::SendMessageW(pathEdit, WM_GETFONT, 0, 0);
  HGDIOBJ oldFont = font ? ::SelectObject(dc, font) : NULL;
  const int oldMode = ::SetBkMode(dc, TRANSPARENT);
  const COLORREF oldColor = ::SetTextColor(dc, colors.Text);

  RECT textRect = rc;
  textRect.left += ::MulDiv(browseButton ? 4 : 6, dpi, 96);
  textRect.right -= ::MulDiv(4, dpi, 96);
  ::DrawTextW(dc, text, -1, &textRect,
      (browseButton ? DT_CENTER : DT_LEFT) |
      DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

  ::SetTextColor(dc, oldColor);
  ::SetBkMode(dc, oldMode);
  if (oldFont)
    ::SelectObject(dc, oldFont);
}
// **************** NanaZip Modification End ****************

static const UInt32 kLangIDs[] =
{
  IDT_FOLDERS_WORKING_FOLDER,
  IDR_FOLDERS_WORK_SYSTEM,
  IDR_FOLDERS_WORK_CURRENT,
  IDR_FOLDERS_WORK_SPECIFIED,
  IDX_FOLDERS_WORK_FOR_REMOVABLE
};

static const int kWorkModeButtons[] =
{
  IDR_FOLDERS_WORK_SYSTEM,
  IDR_FOLDERS_WORK_CURRENT,
  IDR_FOLDERS_WORK_SPECIFIED
};

static const unsigned kNumWorkModeButtons = ARRAY_SIZE(kWorkModeButtons);

bool CFoldersPage::OnInit()
{
  _initMode = true;
  _needSave = false;

  LangSetDlgItems(*this, kLangIDs, ARRAY_SIZE(kLangIDs));
  m_WorkDirInfo.Load();

  CheckButton(IDX_FOLDERS_WORK_FOR_REMOVABLE, m_WorkDirInfo.ForRemovableOnly);

  CheckRadioButton(kWorkModeButtons[0], kWorkModeButtons[kNumWorkModeButtons - 1],
      kWorkModeButtons[m_WorkDirInfo.Mode]);

  m_WorkPath.Init(*this, IDE_FOLDERS_WORK_PATH);

  m_WorkPath.SetText(fs2us(m_WorkDirInfo.Path));

  // **************** NanaZip Modification Start ****************
  {
    RECT r;
    HWND pathEdit = GetItem(IDE_FOLDERS_WORK_PATH);
    ::GetWindowRect(pathEdit, &r);
    ::MapWindowPoints(NULL, *this, (LPPOINT)&r, 2);
    m_PathShade = ::CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_OWNERDRAW,
        r.left, r.top, r.right - r.left, r.bottom - r.top,
        *this, (HMENU)(UINT_PTR)kPathShadeID, NULL, NULL);
    ::GetWindowRect(GetItem(IDB_FOLDERS_WORK_PATH), &r);
    ::MapWindowPoints(NULL, *this, (LPPOINT)&r, 2);
    m_BrowseShade = ::CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_OWNERDRAW,
        r.left, r.top, r.right - r.left, r.bottom - r.top,
        *this, (HMENU)(UINT_PTR)kBrowseShadeID, NULL, NULL);
  }
  // **************** NanaZip Modification End ****************

  MyEnableControls();

  _initMode = false;
  return CPropertyPage::OnInit();
}

int CFoldersPage::GetWorkMode() const
{
  for (unsigned i = 0; i < kNumWorkModeButtons; i++)
    if (IsButtonCheckedBool(kWorkModeButtons[i]))
      return i;
  throw 0;
}

void CFoldersPage::MyEnableControls()
{
  bool enablePath = (GetWorkMode() == NWorkDir::NMode::kSpecified);
  m_WorkPath.Enable(enablePath);
  EnableItem(IDB_FOLDERS_WORK_PATH, enablePath);

  // **************** NanaZip Modification Start ****************
  if (m_PathShade)
  {
    ::ShowWindow(m_PathShade, enablePath ? SW_HIDE : SW_SHOW);
    if (!enablePath)
      ::InvalidateRect(m_PathShade, NULL, TRUE);
  }
  if (m_BrowseShade)
  {
    ::ShowWindow(m_BrowseShade, enablePath ? SW_HIDE : SW_SHOW);
    if (!enablePath)
      ::InvalidateRect(m_BrowseShade, NULL, TRUE);
  }
  // **************** NanaZip Modification End ****************
}

// **************** NanaZip Modification Start ****************
bool CFoldersPage::OnMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  if (message == kRefreshPathShadesMessage)
  {
    RefreshPathShade(*this, m_PathShade, GetItem(IDE_FOLDERS_WORK_PATH));
    RefreshPathShade(*this, m_BrowseShade, GetItem(IDB_FOLDERS_WORK_PATH));
    return true;
  }
  if (message == WM_INITDIALOG || message == WM_SIZE || message == WM_SETFONT ||
      message == WM_THEMECHANGED || message == WM_SYSCOLORCHANGE ||
      message == WM_SETTINGCHANGE || message == WM_DPICHANGED ||
      message == NanaZipDialogLayout::kDpiChangedAfterParent)
  {
    // Run after native dialog initialization/scaling has resized the real controls.
    ::PostMessageW(*this, kRefreshPathShadesMessage, 0, 0);
  }
  if (message == WM_DRAWITEM && lParam)
  {
    const DRAWITEMSTRUCT &dis = *(const DRAWITEMSTRUCT *)lParam;
    if (dis.CtlID == kPathShadeID)
    {
      DrawPathShade(dis, GetItem(IDE_FOLDERS_WORK_PATH), false);
      return true;
    }
    if (dis.CtlID == kBrowseShadeID)
    {
      DrawPathShade(dis, GetItem(IDB_FOLDERS_WORK_PATH), true);
      return true;
    }
  }
  return CPropertyPage::OnMessage(message, wParam, lParam);
}
// **************** NanaZip Modification End ****************

void CFoldersPage::GetWorkDir(NWorkDir::CInfo &workDirInfo)
{
  UString s;
  m_WorkPath.GetText(s);
  workDirInfo.Path = us2fs(s);
  workDirInfo.ForRemovableOnly = IsButtonCheckedBool(IDX_FOLDERS_WORK_FOR_REMOVABLE);
  workDirInfo.Mode = NWorkDir::NMode::EEnum(GetWorkMode());
}

/*
bool CFoldersPage::WasChanged()
{
  NWorkDir::CInfo workDirInfo;
  GetWorkDir(workDirInfo);
  return (workDirInfo.Mode != m_WorkDirInfo.Mode ||
      workDirInfo.ForRemovableOnly != m_WorkDirInfo.ForRemovableOnly ||
      workDirInfo.Path.Compare(m_WorkDirInfo.Path) != 0);
}
*/

void CFoldersPage::ModifiedEvent()
{
  if (!_initMode)
  {
    _needSave = true;
    Changed();
  }
  /*
  if (WasChanged())
    Changed();
  else
    UnChanged();
  */
}

bool CFoldersPage::OnButtonClicked(int buttonID, HWND buttonHWND)
{
  for (unsigned i = 0; i < kNumWorkModeButtons; i++)
    if (buttonID == kWorkModeButtons[i])
    {
      MyEnableControls();
      ModifiedEvent();
      return true;
    }

  switch (buttonID)
  {
    case IDB_FOLDERS_WORK_PATH:
      OnFoldersWorkButtonPath();
      return true;
    case IDX_FOLDERS_WORK_FOR_REMOVABLE:
      break;
    default:
      return CPropertyPage::OnButtonClicked(buttonID, buttonHWND);
  }

  ModifiedEvent();
  return true;
}

bool CFoldersPage::OnCommand(int code, int itemID, LPARAM lParam)
{
  if (code == EN_CHANGE && itemID == IDE_FOLDERS_WORK_PATH)
  {
    ModifiedEvent();
    return true;
  }
  return CPropertyPage::OnCommand(code, itemID, lParam);
}

void CFoldersPage::OnFoldersWorkButtonPath()
{
  UString currentPath;
  m_WorkPath.GetText(currentPath);
  UString title = LangString(IDS_FOLDERS_SET_WORK_PATH_TITLE);
  UString resultPath;
  if (MyBrowseForFolder(*this, title, currentPath, resultPath))
    m_WorkPath.SetText(resultPath);
}

LONG CFoldersPage::OnApply()
{
  if (_needSave)
  {
    GetWorkDir(m_WorkDirInfo);
    m_WorkDirInfo.Save();
    _needSave = false;
  }
  return PSNRET_NOERROR;
}
