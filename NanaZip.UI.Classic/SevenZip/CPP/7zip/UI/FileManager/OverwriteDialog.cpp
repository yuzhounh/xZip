// OverwriteDialog.cpp

#include "StdAfx.h"
// **************** NanaZip Modification Start ****************
#include <K7User.FormatSize.h>
#include <K7User.DialogTextLayout.h>
// **************** NanaZip Modification End ****************

#include "../../../Common/StringConvert.h"

#include "../../../Windows/PropVariantConv.h"
#include "../../../Windows/ResourceString.h"

#include "../../../Windows/Control/Static.h"

#include "FormatUtils.h"
#include "LangUtils.h"
#include "OverwriteDialog.h"

#include "PropertyNameRes.h"

using namespace NWindows;

#ifdef LANG
static const UInt32 kLangIDs[] =
{
  IDT_OVERWRITE_HEADER,
  IDT_OVERWRITE_QUESTION_BEGIN,
  IDT_OVERWRITE_QUESTION_END,
  IDB_YES_TO_ALL,
  IDB_NO_TO_ALL,
  IDB_AUTO_RENAME
};
#endif

static const unsigned kCurrentFileNameSizeLimit = 82;
static const unsigned kCurrentFileNameSizeLimit2 = 30;

void COverwriteDialog::ReduceString(UString &s)
{
  unsigned size = _isBig ? kCurrentFileNameSizeLimit : kCurrentFileNameSizeLimit2;
  if (s.Len() > size)
  {
    s.Delete(size / 2, s.Len() - size);
    s.Insert(size / 2, L" ... ");
  }
  if (!s.IsEmpty() && s.Back() == ' ')
  {
    // s += (wchar_t)(0x2423);
    s.InsertAtFront(L'\"');
    s += L'\"';
  }
}

void COverwriteDialog::SetFileInfoControl(int textID, int iconID,
    const NOverwriteDialog::CFileInfo &fileInfo)
{
  UString sizeString;
  if (fileInfo.SizeIsDefined)
    sizeString = NanaZipDisplay::Size(fileInfo.Size).c_str();
  // **************** NanaZip Modification Start ****************
  else
    sizeString = NanaZipDialogLayout::HasChineseText(LangString(IDS_PROP_SIZE).Ptr()) ?
        L"未计算" : L"Not calculated";
  // **************** NanaZip Modification End ****************

  const UString &fileName = fileInfo.Name;
  int slashPos = fileName.ReverseFind_PathSepar();
  UString s1 = fileName.Left((unsigned)(slashPos + 1));
  UString s2 = fileName.Ptr((unsigned)(slashPos + 1));

  ReduceString(s1);
  ReduceString(s2);
  
  // **************** NanaZip Modification Start ****************
  UString rows[4];
  rows[0] = s1;
  rows[1] = L"    ";
  rows[1] += s2;
  rows[2] = sizeString;
  if (fileInfo.TimeIsDefined)
  {
    AddLangString(rows[3], IDS_PROP_MTIME);
    rows[3] += NanaZipDialogLayout::LabelColon(rows[3].Ptr());
    rows[3] += L" ";
    char t[32];
    ConvertUtcFileTimeToString(fileInfo.Time, t);
    rows[3] += t;
  }

  HWND info = GetItem(textID);
  HFONT font = (HFONT)::SendMessageW(info, WM_GETFONT, 0, 0);
  const int pitch = NanaZipDialogLayout::TextRowHeight(info);
  RECT bounds;
  ::GetWindowRect(info, &bounds);
  ::MapWindowPoints(nullptr, *this, reinterpret_cast<POINT *>(&bounds), 2);
  const int extra = 4 * pitch - (bounds.bottom - bounds.top);
  if (extra > 0)
  {
    // Grow the original block in place and move only the controls below it.
    for (HWND item = ::GetWindow(*this, GW_CHILD); item; item = ::GetWindow(item, GW_HWNDNEXT))
    {
      RECT itemRect;
      ::GetWindowRect(item, &itemRect);
      ::MapWindowPoints(nullptr, *this, reinterpret_cast<POINT *>(&itemRect), 2);
      if (itemRect.top >= bounds.bottom)
        ::SetWindowPos(item, nullptr, itemRect.left, itemRect.top + extra, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    RECT outer;
    ::GetWindowRect(*this, &outer);
    ::SetWindowPos(*this, nullptr, 0, 0, outer.right - outer.left,
        outer.bottom - outer.top + extra, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  }
  for (unsigned row = 0; row < 4; ++row)
  {
    HWND item = row ? ::CreateWindowExW(0, L"Static", rows[row].Ptr(),
        WS_CHILD | WS_VISIBLE | SS_NOPREFIX | SS_CENTERIMAGE | SS_PATHELLIPSIS,
        0, 0, 0, 0, *this, nullptr, nullptr, nullptr) : info;
    if (!item) continue;
    ::SetWindowLongPtrW(item, GWL_STYLE,
        (::GetWindowLongPtrW(item, GWL_STYLE) & ~SS_TYPEMASK) |
        SS_NOPREFIX | SS_CENTERIMAGE | SS_PATHELLIPSIS);
    ::SetWindowTextW(item, rows[row].Ptr());
    ::SendMessageW(item, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
    ::SetWindowPos(item, nullptr, bounds.left, bounds.top + (int)row * pitch,
        bounds.right - bounds.left, pitch, SWP_NOZORDER | SWP_NOACTIVATE);
  }
  // **************** NanaZip Modification End ****************

  SHFILEINFO shellFileInfo;
  if (::SHGetFileInfo(
      GetSystemString(fileInfo.Name), FILE_ATTRIBUTE_NORMAL, &shellFileInfo,
      sizeof(shellFileInfo), SHGFI_ICON | SHGFI_USEFILEATTRIBUTES | SHGFI_LARGEICON))
  {
    NControl::CStatic staticContol;
    staticContol.Attach(GetItem(iconID));
    staticContol.SetIcon(shellFileInfo.hIcon);
  }
}

bool COverwriteDialog::OnInit()
{
  #ifdef LANG
  LangSetWindowText(*this, IDD_OVERWRITE);
  LangSetDlgItems(*this, kLangIDs, ARRAY_SIZE(kLangIDs));
  #endif
  SetFileInfoControl(IDT_OVERWRITE_OLD_FILE_SIZE_TIME, IDI_OVERWRITE_OLD_FILE, OldFileInfo);
  SetFileInfoControl(IDT_OVERWRITE_NEW_FILE_SIZE_TIME, IDI_OVERWRITE_NEW_FILE, NewFileInfo);
  NormalizePosition();

  if (!ShowExtraButtons)
  {
    HideItem(IDB_YES_TO_ALL);
    HideItem(IDB_NO_TO_ALL);
    HideItem(IDB_AUTO_RENAME);
  }

  if (DefaultButton_is_NO)
  {
    PostMsg(DM_SETDEFID, IDNO);
    HWND h = GetItem(IDNO);
    PostMsg(WM_NEXTDLGCTL, (WPARAM)h, TRUE);
    // ::SetFocus(h);
  }

  return CModalDialog::OnInit();
}

bool COverwriteDialog::OnButtonClicked(int buttonID, HWND buttonHWND)
{
  switch (buttonID)
  {
    case IDYES:
    case IDNO:
    case IDB_YES_TO_ALL:
    case IDB_NO_TO_ALL:
    case IDB_AUTO_RENAME:
      End(buttonID);
      return true;
  }
  return CModalDialog::OnButtonClicked(buttonID, buttonHWND);
}
