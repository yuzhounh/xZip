// SplitDialog.cpp

#include "StdAfx.h"

#include "../../../Windows/FileName.h"

#ifdef LANG
#include "LangUtils.h"
#endif

#include "BrowseDialog.h"
#include "CopyDialogRes.h"
#include "SplitDialog.h"
// **************** NanaZip Modification Start ****************
#include <K7User.DialogSourcePath.h>
#include <Mile.Helpers.h>
// **************** NanaZip Modification End ****************
#include "SplitUtils.h"
#include "resourceGui.h"

using namespace NWindows;

#ifdef LANG
static const UInt32 kLangIDs[] =
{
  IDT_SPLIT_PATH,
  IDT_SPLIT_VOLUME
};
#endif


bool CSplitDialog::OnInit()
{
  #ifdef LANG
  LangSetWindowText(*this, IDD_SPLIT);
  LangSetDlgItems(*this, kLangIDs, ARRAY_SIZE(kLangIDs));
  #endif
  _pathCombo.Attach(GetItem(IDC_SPLIT_PATH));
  _volumeCombo.Attach(GetItem(IDC_SPLIT_VOLUME));

  // **************** NanaZip Modification Start ****************
  // Explicit Chinese labels and title for Plan A
  SetText(L"\x5206\x5272"); // "分割"
  SetItemText(IDT_SPLIT_PATH, L"\x5206\x5272\x5230(&S):"); // "分割到(&S):"
  SetItemText(IDT_SPLIT_VOLUME, L"\x5206\x5272\x5927\x5c0f(&V):"); // "分割大小(&V):"

  // Remove titlebar icon
  SetIcon(ICON_SMALL, NULL);
  SetIcon(ICON_BIG, NULL);

  // The file name line is no longer shown in the split dialog.
  ::MileSetWindowCaptionColorAttribute(*this, ::GetSysColor(COLOR_BTNFACE));
  // **************** NanaZip Modification End ****************
  _pathCombo.SetText(Path);
  AddVolumeItems(_volumeCombo);
  _volumeCombo.SetCurSel(0);
  NormalizeSize();
  return CModalDialog::OnInit();
}

bool CSplitDialog::OnSize(WPARAM /* wParam */, int /* xSize */, int /* ySize */)
{
  // **************** NanaZip Modification Start ****************
  // Fixed-size dialog: the template already positions every control, so there
  // is no runtime repositioning to keep the label/box rows aligned.
  return false;
  // **************** NanaZip Modification End ****************
}

bool CSplitDialog::OnButtonClicked(int buttonID, HWND buttonHWND)
{
  switch (buttonID)
  {
    case IDB_SPLIT_PATH:
      OnButtonSetPath();
      return true;
  }
  return CModalDialog::OnButtonClicked(buttonID, buttonHWND);
}

void CSplitDialog::OnButtonSetPath()
{
  UString currentPath;
  _pathCombo.GetText(currentPath);
  // UString title = "Specify a location for output folder";
  UString title = LangString(IDS_SET_FOLDER);

  UString resultPath;
  if (!MyBrowseForFolder(*this, title, currentPath, resultPath))
    return;
  NFile::NName::NormalizeDirPathPrefix(resultPath);
  _pathCombo.SetCurSel(-1);
  _pathCombo.SetText(resultPath);
}

void CSplitDialog::OnOK()
{
  _pathCombo.GetText(Path);
  UString volumeString;
  _volumeCombo.GetText(volumeString);
  volumeString.Trim();
  if (!ParseVolumeSizes(volumeString, VolumeSizes) || VolumeSizes.Size() == 0)
  {
    ::MessageBoxW(*this, LangString(IDS_INCORRECT_VOLUME_SIZE), L"xZip", MB_ICONERROR);
    return;
  }
  CModalDialog::OnOK();
}
