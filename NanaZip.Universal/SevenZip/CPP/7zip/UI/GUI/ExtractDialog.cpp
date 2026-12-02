// ExtractDialog.cpp

#include "StdAfx.h"
#include <K7User.XZipLanguage.h>

#include "../../../Common/StringConvert.h"
#include "../../../Common/Wildcard.h"

#include "../../../Windows/FileName.h"
#include "../../../Windows/FileDir.h"
#include "../../../Windows/ResourceString.h"

// **************** NanaZip Modification Start ****************
//#ifndef Z7_NO_REGISTRY
//#include "../FileManager/HelpUtils.h"
//#endif
// **************** NanaZip Modification End ****************


#include "../FileManager/BrowseDialog.h"
#include "../FileManager/LangUtils.h"
#include "../FileManager/resourceGui.h"

#include "ExtractDialog.h"
// **************** NanaZip Modification Start ****************
#include <K7User.DialogSourcePath.h>
#include <K7User.PasswordEye.h>
#include <K7User.DialogTextLayout.h>
// **************** NanaZip Modification End ****************
#include "ExtractDialogRes.h"
#include "ExtractRes.h"

using namespace NWindows;
using namespace NFile;
using namespace NName;

extern HINSTANCE g_hInstance;

#ifndef Z7_SFX

static const UInt32 kPathMode_IDs[] =
{
  IDS_EXTRACT_PATHS_FULL,
  IDS_EXTRACT_PATHS_NO,
  IDS_EXTRACT_PATHS_ABS
};

static const UInt32 kOverwriteMode_IDs[] =
{
  IDS_EXTRACT_OVERWRITE_ASK,
  IDS_EXTRACT_OVERWRITE_WITHOUT_PROMPT,
  IDS_EXTRACT_OVERWRITE_SKIP_EXISTING,
  IDS_EXTRACT_OVERWRITE_RENAME,
  IDS_EXTRACT_OVERWRITE_RENAME_EXISTING
};

static const
  // NExtract::NPathMode::EEnum
  int
  kPathModeButtonsVals[] =
{
  NExtract::NPathMode::kFullPaths,
  NExtract::NPathMode::kNoPaths,
  NExtract::NPathMode::kAbsPaths
};

static const
  int
  // NExtract::NOverwriteMode::EEnum
  kOverwriteButtonsVals[] =
{
  NExtract::NOverwriteMode::kAsk,
  NExtract::NOverwriteMode::kOverwrite,
  NExtract::NOverwriteMode::kSkip,
  NExtract::NOverwriteMode::kRename,
  NExtract::NOverwriteMode::kRenameExisting
};

#endif

#ifdef Z7_LANG

static const UInt32 kLangIDs[] =
{
  IDT_EXTRACT_EXTRACT_TO,
  IDT_EXTRACT_NAME,
  IDT_EXTRACT_PATH_MODE,
  IDT_EXTRACT_OVERWRITE_MODE,
  IDT_EXTRACT_ELIM_DUP,
  IDX_EXTRACT_NT_SECUR,
  // **************** NanaZip Modification Start ****************
  IDX_EXTRACT_OPEN_FOLDER,
  // **************** NanaZip Modification End ****************
  IDG_PASSWORD,
  IDX_PASSWORD_SHOW
};
#endif

// static const int kWildcardsButtonIndex = 2;

#ifndef Z7_NO_REGISTRY
static const unsigned kHistorySize = 16;
#endif

#ifndef Z7_SFX

// it's used in CompressDialog also
void AddComboItems(NControl::CComboBox &combo, const UInt32 *langIDs, unsigned numItems, const int *values, int curVal);
void AddComboItems(NControl::CComboBox &combo, const UInt32 *langIDs, unsigned numItems, const int *values, int curVal)
{
  unsigned curSel = 0;
  for (unsigned i = 0; i < numItems; i++)
  {
    UString s = LangString(langIDs[i]);
    s.RemoveChar(L'&');
    combo.AddString_SetItemData(s, (LPARAM)i);
    if (values[i] == curVal)
      curSel = i;
  }
  combo.SetCurSel(curSel);
}

// it's used in CompressDialog also
bool GetBoolsVal(const CBoolPair &b1, const CBoolPair &b2);
bool GetBoolsVal(const CBoolPair &b1, const CBoolPair &b2)
{
  if (b1.Def) return b1.Val;
  if (b2.Def) return b2.Val;
  return b1.Val;
}

void CExtractDialog::CheckButton_TwoBools(UINT id, const CBoolPair &b1, const CBoolPair &b2)
{
  CheckButton(id, GetBoolsVal(b1, b2));
}

void CExtractDialog::GetButton_Bools(UINT id, CBoolPair &b1, CBoolPair &b2)
{
  const bool val = IsButtonCheckedBool(id);
  const bool oldVal = GetBoolsVal(b1, b2);
  if (val != oldVal)
    b1.Def = b2.Def = true;
  b1.Val = b2.Val = val;
}

#endif

bool CExtractDialog::OnInit()
{
  #ifdef Z7_LANG
  {
    UString s;
    LangString_OnlyFromLangFile(IDD_EXTRACT, s);
    LangSetDlgItems(*this, kLangIDs, Z7_ARRAY_SIZE(kLangIDs));
  }
  #endif

  // **************** NanaZip Modification Start ****************
  // Explicit native Chinese labels and title
  SetText(XZipLanguage::Text(L"解压", L"Extract")); // "解压"
  SetItemText(IDT_EXTRACT_EXTRACT_TO, XZipLanguage::Text(L"解压到(&X):", L"E&xtract to:")); // "解压到(&X):"
  SetItemText(IDT_EXTRACT_NAME, XZipLanguage::Text(L"创建同名文件夹:", L"Create matching folder:")); // "创建同名文件夹:"
  SetItemText(IDT_EXTRACT_ELIM_DUP, XZipLanguage::Text(L"消除重复文件夹:", L"Remove duplicate folder:")); // "消除重复文件夹:"
  SetItemText(IDG_PASSWORD, XZipLanguage::Text(L"密码：", L"Password:")); // "密码："
  NanaZipPasswordEye::Install(GetItem(IDE_EXTRACT_PASSWORD), IDX_PASSWORD_SHOW);
  ::ShowWindow(GetItem(IDX_PASSWORD_SHOW), SW_HIDE);
  // **************** NanaZip Modification End ****************

  #ifndef Z7_SFX
  _passwordControl.Attach(GetItem(IDE_EXTRACT_PASSWORD));
  _passwordControl.SetText(Password);
  _passwordControl.SetPasswordChar(TEXT('*'));
  #endif

  #ifdef Z7_NO_REGISTRY
  
  PathMode = NExtract::NPathMode::kFullPaths;
  OverwriteMode = NExtract::NOverwriteMode::kAsk;
  
  #else
  
  _info.Load();

  if (_info.PathMode == NExtract::NPathMode::kCurPaths)
    _info.PathMode = NExtract::NPathMode::kFullPaths;

  if (!PathMode_Force && _info.PathMode_Force)
    PathMode = _info.PathMode;
  if (!OverwriteMode_Force && _info.OverwriteMode_Force)
    OverwriteMode = _info.OverwriteMode;

  // CheckButton_TwoBools(IDX_EXTRACT_ALT_STREAMS, AltStreams, _info.AltStreams);
  CheckButton_TwoBools(IDX_EXTRACT_NT_SECUR,    NtSecurity, _info.NtSecurity);
// CheckButton_TwoBools(IDX_EXTRACT_ELIM_DUP, ElimDup, _info.ElimDup);
  // **************** NanaZip Modification Start ****************
  CheckButton_TwoBools(IDX_EXTRACT_OPEN_FOLDER, OpenFolder, _info.OpenFolder);
  // **************** NanaZip Modification End ****************

  CheckButton(IDX_PASSWORD_SHOW, _info.ShowPassword.Val);
  UpdatePasswordControl();

  #endif

  _path.Attach(GetItem(IDC_EXTRACT_PATH));

  UString pathPrefix = DirPath;

  #ifndef Z7_SFX
  const wchar_t * const yesStr = XZipLanguage::Text(L"是", L"Yes"); // "是"
  const wchar_t * const noStr = XZipLanguage::Text(L"否", L"No");  // "否"

  _splitDest.Attach(GetItem(IDC_EXTRACT_NAME_ENABLE));
  _splitDest.AddString(yesStr);
  _splitDest.AddString(noStr);

  if (SmartExtract)
  {
    ShowItem_Bool(IDT_EXTRACT_NAME, false);
    ShowItem_Bool(IDC_EXTRACT_NAME_ENABLE, false);
  }
  else
  {
    SplitPathToParts_Smart(DirPath, pathPrefix, _pathNameString);
    if (pathPrefix.IsEmpty())
    {
      pathPrefix = _pathNameString;
      _pathNameString.Empty();
    }
    _splitDest.SetCurSel(_info.SplitDest.Val ? 0 : 1);
  }

  _elimDup.Attach(GetItem(IDC_EXTRACT_ELIM_DUP));
  _elimDup.AddString(yesStr);
  _elimDup.AddString(noStr);
  bool elimDupVal = false;
  if (ElimDup.Def)
    elimDupVal = ElimDup.Val;
  else if (_info.ElimDup.Def)
    elimDupVal = _info.ElimDup.Val;
  _elimDup.SetCurSel(elimDupVal ? 0 : 1);
  #endif

  _path.SetText(pathPrefix);

  #ifndef Z7_NO_REGISTRY
  for (unsigned i = 0; i < _info.Paths.Size() && i < kHistorySize; i++)
    _path.AddString(_info.Paths[i]);
  #endif

  /*
  if (_info.Paths.Size() > 0)
    _path.SetCurSel(0);
  else
    _path.SetCurSel(-1);
  */

  #ifndef Z7_SFX

  _pathMode.Attach(GetItem(IDC_EXTRACT_PATH_MODE));
  _overwriteMode.Attach(GetItem(IDC_EXTRACT_OVERWRITE_MODE));

  AddComboItems(_pathMode, kPathMode_IDs, Z7_ARRAY_SIZE(kPathMode_IDs), kPathModeButtonsVals, PathMode);
  AddComboItems(_overwriteMode, kOverwriteMode_IDs, Z7_ARRAY_SIZE(kOverwriteMode_IDs), kOverwriteButtonsVals, OverwriteMode);

  #endif

  // **************** NanaZip Modification Start ****************
  // No icon on dialog titlebar
  SetIcon(ICON_SMALL, NULL);
  SetIcon(ICON_BIG, NULL);
  // **************** NanaZip Modification End ****************
 
  // CWindow filesWindow = GetItem(IDC_EXTRACT_RADIO_FILES);
  // filesWindow.Enable(_enableFilesButton);

// **************** NanaZip Modification Start ****************
  // Smart extraction omits the entire subfolder row. Move both columns together.
  if (SmartExtract && GetItem(IDT_EXTRACT_NAME) && GetItem(IDC_EXTRACT_PATH_MODE))
  {
    const RECT subfolder = NanaZipDialogLayout::ChildBounds(*this, GetItem(IDC_EXTRACT_NAME_ENABLE));
    const RECT pathMode = NanaZipDialogLayout::ChildBounds(*this, GetItem(IDC_EXTRACT_PATH_MODE));
    const int removed = pathMode.top - subfolder.top;
    if (removed > 0)
    {
      for (HWND item = ::GetWindow(*this, GW_CHILD); item; item = ::GetWindow(item, GW_HWNDNEXT))
      {
        if (::GetPropW(item, L"xZip.InlineButton")) continue;
        const RECT bounds = NanaZipDialogLayout::ChildBounds(*this, item);
        if (bounds.top >= pathMode.top)
          NanaZipDialogLayout::MoveToRow(*this, item, bounds.top - removed);
      }
      RECT outer;
      GetWindowRect(&outer);
      ::SetWindowPos(*this, nullptr, 0, 0, outer.right - outer.left,
          outer.bottom - outer.top - removed, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
  }
// **************** NanaZip Modification End ****************
  NormalizePosition();

  return CModalDialog::OnInit();
}

#ifndef Z7_SFX
void CExtractDialog::UpdatePasswordControl()
{
  _passwordControl.SetPasswordChar(IsShowPasswordChecked() ? 0 : TEXT('*'));
  UString password;
  _passwordControl.GetText(password);
  _passwordControl.SetText(password);
}
#endif

bool CExtractDialog::OnButtonClicked(unsigned buttonID, HWND buttonHWND)
{
  switch (buttonID)
  {
    case IDB_EXTRACT_SET_PATH:
      OnButtonSetPath();
      return true;
    #ifndef Z7_SFX
    case IDX_PASSWORD_SHOW:
    {
      UpdatePasswordControl();
      return true;
    }
    case NanaZipPasswordEye::kPasswordEyeButtonId:
    {
      CheckButton(IDX_PASSWORD_SHOW, !IsShowPasswordChecked());
      UpdatePasswordControl();
      ::InvalidateRect(GetItem(IDE_EXTRACT_PASSWORD), NULL, TRUE);
      return true;
    }
    #endif
  }
  return CModalDialog::OnButtonClicked(buttonID, buttonHWND);
}

void CExtractDialog::OnButtonSetPath()
{
  UString currentPath;
  _path.GetText(currentPath);
  UString title = LangString(IDS_EXTRACT_SET_FOLDER);
  UString resultPath;
  if (!MyBrowseForFolder(*this, title, currentPath, resultPath))
    return;
  #ifndef Z7_NO_REGISTRY
  _path.SetCurSel(-1);
  #endif
  _path.SetText(resultPath);
}

void AddUniqueString(UStringVector &list, const UString &s);
void AddUniqueString(UStringVector &list, const UString &s)
{
  FOR_VECTOR (i, list)
    if (s.IsEqualTo_NoCase(list[i]))
      return;
  list.Add(s);
}

void CExtractDialog::OnOK()
{
  #ifndef Z7_SFX
  int pathMode2 = kPathModeButtonsVals[_pathMode.GetCurSel()];
  if (PathMode != NExtract::NPathMode::kCurPaths ||
      pathMode2 != NExtract::NPathMode::kFullPaths)
    PathMode = (NExtract::NPathMode::EEnum)pathMode2;

  OverwriteMode = (NExtract::NOverwriteMode::EEnum)kOverwriteButtonsVals[_overwriteMode.GetCurSel()];

  // _filesMode = (NExtractionDialog::NFilesMode::EEnum)GetFilesMode();

  _passwordControl.GetText(Password);

  #endif

  #ifndef Z7_NO_REGISTRY

  // GetButton_Bools(IDX_EXTRACT_ALT_STREAMS, AltStreams, _info.AltStreams);
  GetButton_Bools(IDX_EXTRACT_NT_SECUR,    NtSecurity, _info.NtSecurity);
// GetButton_Bools(IDX_EXTRACT_ELIM_DUP, ElimDup, _info.ElimDup);
  // **************** NanaZip Modification Start ****************
  GetButton_Bools(IDX_EXTRACT_OPEN_FOLDER, OpenFolder, _info.OpenFolder);
  // **************** NanaZip Modification End ****************

  bool showPassword = IsShowPasswordChecked();
  if (showPassword != _info.ShowPassword.Val)
  {
    _info.ShowPassword.Def = true;
    _info.ShowPassword.Val = showPassword;
  }

  if (_info.PathMode != pathMode2)
  {
    _info.PathMode_Force = true;
    _info.PathMode = (NExtract::NPathMode::EEnum)pathMode2;
    /*
    // we allow kAbsPaths in registry.
    if (_info.PathMode == NExtract::NPathMode::kAbsPaths)
      _info.PathMode = NExtract::NPathMode::kFullPaths;
    */
  }

  if (!OverwriteMode_Force && _info.OverwriteMode != OverwriteMode)
    _info.OverwriteMode_Force = true;
  _info.OverwriteMode = OverwriteMode;


  #else
  
// ElimDup.Val = IsButtonCheckedBool(IDX_EXTRACT_ELIM_DUP);

  #endif
  
  UString s;
  
  #ifdef Z7_NO_REGISTRY
  
  _path.GetText(s);
  
  #else

  int currentItem = _path.GetCurSel();
  if (currentItem == CB_ERR)
  {
    _path.GetText(s);
    if (_path.GetCount() >= (int)kHistorySize)
      currentItem = _path.GetCount() - 1;
  }
  else
    _path.GetLBText(currentItem, s);
  
  #endif

  s.Trim();
  NName::NormalizeDirPathPrefix(s);
  
  #ifndef Z7_SFX
  bool elimDupVal = (_elimDup.GetCurSel() == 0);
  ElimDup.Val = elimDupVal;
  ElimDup.Def = true;
  #ifndef Z7_NO_REGISTRY
  _info.ElimDup.Val = elimDupVal;
  _info.ElimDup.Def = true;
  #endif

  const bool splitDest = !SmartExtract && (_splitDest.GetCurSel() == 0);
  if (splitDest && !_pathNameString.IsEmpty())
  {
    s += _pathNameString;
    NName::NormalizeDirPathPrefix(s);
  }
  if (!SmartExtract && splitDest != _info.SplitDest.Val)
  {
    _info.SplitDest.Def = true;
    _info.SplitDest.Val = splitDest;
  }
  #endif

  DirPath = s;
  
  #ifndef Z7_NO_REGISTRY
  _info.Paths.Clear();
  #ifndef Z7_SFX
  AddUniqueString(_info.Paths, s);
  #endif
  for (int i = 0; i < _path.GetCount(); i++)
    if (i != currentItem)
    {
      UString sTemp;
      _path.GetLBText(i, sTemp);
      sTemp.Trim();
      AddUniqueString(_info.Paths, sTemp);
    }
  _info.Save();
  #endif
  
  CModalDialog::OnOK();
}

// **************** NanaZip Modification Start ****************
//#ifndef Z7_NO_REGISTRY
//#define kHelpTopic "fm/plugins/7-zip/extract.htm"
//void CExtractDialog::OnHelp()
//{
//  ShowHelpWindow(kHelpTopic);
//  CModalDialog::OnHelp();
//}
//#endif
// **************** NanaZip Modification End ****************
