// MenuPage.cpp

#include "StdAfx.h"

#include "../Common/ZipRegistry.h"

#include "../../../Windows/DLL.h"
#include "../../../Windows/ErrorMsg.h"
#include "../../../Windows/FileFind.h"

#include "../Explorer/ContextMenuFlags.h"
#include "../Explorer/resource.h"

#include "../FileManager/PropertyNameRes.h"

#include "../GUI/ExtractDialogRes.h"

#include "FormatUtils.h"
#include "LangUtils.h"
#include "MenuPage.h"
#include "MenuPageRes.h"

// **************** NanaZip Modification Start ****************
#include <K7User.h>
// **************** NanaZip Modification End ****************

using namespace NWindows;
using namespace NContextMenuFlags;

static const UInt32 kLangIDs[] =
{
  IDB_SYSTEM_ASSOCIATE,
  IDX_EXTRACT_ELIM_DUP,
  IDT_SYSTEM_ZONE,
  // **************** NanaZip Modification Start ****************
  IDX_EXTRACT_ON_OPEN,
// **************** NanaZip Modification End ****************
  IDT_SYSTEM_CONTEXT_MENU_ITEMS
};

struct CContextMenuItem
{
  int ControlID;
  UInt32 Flag;
  // **************** NanaZip Modification Start ****************
  int GroupID;
  // **************** NanaZip Modification End ****************
};

// **************** NanaZip Modification Start ****************
static const CContextMenuItem kMenuItems[] =
{
  // kExtract opens the destination dialog; kExtractTo uses a named folder.
  { IDS_CONTEXT_OPEN, kOpen, 1 },
  { IDS_CONTEXT_EXTRACT, kExtract, 1 },
  { IDS_CONTEXT_EXTRACT_HERE, kExtractHere, 1 },
  { IDS_CONTEXT_EXTRACT_TO, kExtractTo, 1 },
  { 2332, kExtractEach, 1 },
  { 2335, kExtractOnlyArchives, 1 },
  { IDS_CONTEXT_COMPRESS, kCompress, 2 },
  { IDS_CONTEXT_COMPRESS_TO, kCompressToZip, 2 },
  { IDS_CONTEXT_COMPRESS_TO, kCompressTo7z, 2 },
  { 2334, kCompressEach, 2 },
  #ifndef UNDER_CE
  { IDS_CONTEXT_COMPRESS_TO_EMAIL, kCompressToZipEmail, 2 },
  #endif
};

static void FitMenuColumn(HWND window)
{
  RECT rect;
  ::GetClientRect(window, &rect);
  const int width = rect.right > 2 ? rect.right - 2 : 0;
  if (ListView_GetColumnWidth(window, 0) != width)
    ListView_SetColumnWidth(window, 0, width);
}

static LRESULT CALLBACK MenuListSubclassProc(HWND window, UINT message,
    WPARAM wParam, LPARAM lParam, UINT_PTR subclassID, DWORD_PTR)
{
  if (message == WM_NCDESTROY)
    ::RemoveWindowSubclass(window, MenuListSubclassProc, subclassID);
  const LRESULT result = ::DefSubclassProc(window, message, wParam, lParam);
  if (message == WM_SIZE)
    FitMenuColumn(window);
  return result;
}
// **************** NanaZip Modification End ****************


#if !defined(_WIN64)
extern bool g_Is_Wow64;
#endif

#ifndef KEY_WOW64_64KEY
  #define KEY_WOW64_64KEY (0x0100)
#endif

#ifndef KEY_WOW64_32KEY
  #define KEY_WOW64_32KEY (0x0200)
#endif


static void LoadLang_Spec(UString &s, UInt32 id, const char *eng)
{
  LangString(id, s);
  if (s.IsEmpty())
    s = eng;
  s.RemoveChar(L'&');
}


bool CMenuPage::OnInit()
{
  _initMode = true;

  Clear_MenuChanged();

  LangSetDlgItems(*this, kLangIDs, ARRAY_SIZE(kLangIDs));

  CContextMenuInfo ci;
  ci.Load();

  CheckButton(IDX_EXTRACT_ELIM_DUP, ci.ElimDup.Val);

  // **************** NanaZip Modification Start ****************
  CheckButton(IDX_EXTRACT_ON_OPEN, ci.ExtractOnOpen.Val);
  // **************** NanaZip Modification End ****************

  _listView.Attach(GetItem(IDL_SYSTEM_OPTIONS));
  _zoneCombo.Attach(GetItem(IDC_SYSTEM_ZONE));

  {
    unsigned wz = ci.WriteZone;
    if (wz == (UInt32)(Int32)-1)
      wz = NExtract::NZoneIdMode::Default; // NanaZip Modification
    for (unsigned i = 0; i <= 3; i++)
    {
      unsigned val = i;
      UString s;
      if (i == 3)
      {
        if (wz < 3)
          break;
        val = wz;
      }
      else
      {
        #define MY_IDYES  406
        #define MY_IDNO   407
        if (i == 0)
          LoadLang_Spec(s, MY_IDNO, "No");
        else if (i == 1)
          LoadLang_Spec(s, MY_IDYES, "Yes");
        else
          LangString(IDT_ZONE_FOR_OFFICE, s);
      }
      if (s.IsEmpty())
        s.Add_UInt32(val);
      if (i == NExtract::NZoneIdMode::Default) // NanaZip Modification
      {
        // **************** NanaZip Modification Start ****************
        s += L" *";
        // **************** NanaZip Modification End ****************
      }
      const int index = (int)_zoneCombo.AddString(s);
      _zoneCombo.SetItemData(index, val);
      if (val == wz)
        _zoneCombo.SetCurSel(index);
    }
  }


  const UInt32 newFlags = LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT;
  _listView.SetExtendedListViewStyle(newFlags, newFlags);

  _listView.InsertColumn(0, L"", 200);

  // **************** NanaZip Modification Start ****************
  const UInt32 groupTextIDs[] = { IDS_MENU_GROUP_EXTRACT, IDS_MENU_GROUP_COMPRESS };
  for (unsigned g = 0; g < ARRAY_SIZE(groupTextIDs); g++)
  {
    UString title = LangString(groupTextIDs[g]);
    if (title.IsEmpty())
      title = g == 0 ? "Extract" : "Compress";
    LVGROUP group = {};
    group.cbSize = sizeof(group);
    group.mask = LVGF_HEADER | LVGF_GROUPID;
    group.iGroupId = (int)g + 1;
    group.pszHeader = (LPWSTR)(LPCWSTR)title;
    ::SendMessageW(_listView, LVM_INSERTGROUP, (WPARAM)-1, (LPARAM)&group);
  }
  ListView_EnableGroupView((HWND)_listView, TRUE);
  // **************** NanaZip Modification End ****************

  for (unsigned i = 0; i < ARRAY_SIZE(kMenuItems); i++)
  {
    const CContextMenuItem &menuItem = kMenuItems[i];

    UString s = LangString(menuItem.ControlID);
    if (menuItem.Flag == kCRC)
      s = "HASH";

    switch (menuItem.ControlID)
    {
      case IDS_CONTEXT_EXTRACT_TO:
      {
        s = MyFormatNew(s, LangString(IDS_CONTEXT_FOLDER));
        break;
      }
      case IDS_CONTEXT_COMPRESS_TO:
      case IDS_CONTEXT_COMPRESS_TO_EMAIL:
      {
        UString s2 = LangString(IDS_CONTEXT_ARCHIVE);
        switch (menuItem.Flag)
        {
          case kCompressTo7z:
          case kCompressTo7zEmail:
            s2 += (".7z");
            break;
          case kCompressToZip:
          case kCompressToZipEmail:
            s2 += (".zip");
            break;
        }
        s = MyFormatNew(s, s2);
        break;
      }
    }

    int itemIndex = _listView.InsertItem(i, s);
    // **************** NanaZip Modification Start ****************
    LVITEMW item = {};
    item.mask = LVIF_GROUPID;
    item.iItem = itemIndex;
    item.iGroupId = menuItem.GroupID;
    ::SendMessageW(_listView, LVM_SETITEMW, 0, (LPARAM)&item);
    // **************** NanaZip Modification End ****************
    _listView.SetCheckState(itemIndex, ((ci.Flags & menuItem.Flag) != 0));
  }

  // **************** NanaZip Modification Start ****************
  ::SetWindowSubclass(_listView, MenuListSubclassProc, 1, 0);
  FitMenuColumn(_listView);
  // **************** NanaZip Modification End ****************
  _initMode = false;

  return CPropertyPage::OnInit();
}

LONG CMenuPage::OnApply()
{
  // **************** NanaZip Modification Start ****************
  // if (_elimDup_Changed || _writeZone_Changed || _flags_Changed)
  if (
    _elimDup_Changed ||
    _writeZone_Changed ||
    _flags_Changed ||
    m_ExtractOnOpenChanged)
  // **************** NanaZip Modification End ****************
  {
    CContextMenuInfo ci;

    ci.ElimDup.Val = IsButtonCheckedBool(IDX_EXTRACT_ELIM_DUP);
    ci.ElimDup.Def = _elimDup_Changed;

    {
      int zoneIndex = (int)_zoneCombo.GetItemData_of_CurSel();
      // **************** NanaZip Modification Start ****************
      // if (zoneIndex <= 0)
      if (zoneIndex < 0 ||
          zoneIndex > NExtract::NZoneIdMode::kOffice ||
          zoneIndex == NExtract::NZoneIdMode::Default)
      // **************** NanaZip Modification End ****************
        zoneIndex = -1;
      ci.WriteZone = (UInt32)(Int32)zoneIndex;
    }

    ci.Flags = 0;

    for (unsigned i = 0; i < ARRAY_SIZE(kMenuItems); i++)
      if (_listView.GetCheckState(i))
        ci.Flags |= kMenuItems[i].Flag;

    ci.Flags_Def = _flags_Changed;

    // **************** NanaZip Modification Start ****************
    ci.ExtractOnOpen.Val = IsButtonCheckedBool(IDX_EXTRACT_ON_OPEN);
    ci.ExtractOnOpen.Def = m_ExtractOnOpenChanged;
    // **************** NanaZip Modification End ****************

    ci.Save();

    Clear_MenuChanged();
  }

  // UnChanged();

  return PSNRET_NOERROR;
}

bool CMenuPage::OnButtonClicked(int buttonID, HWND buttonHWND)
{
  switch (buttonID)
  {
    case IDX_EXTRACT_ELIM_DUP: _elimDup_Changed = true; break;

    // **************** NanaZip Modification Start ****************
    case IDX_EXTRACT_ON_OPEN:
      m_ExtractOnOpenChanged = true;
      break;
    // **************** NanaZip Modification End ****************

    // case IDX_EXTRACT_WRITE_ZONE: _writeZone_Changed = true; break;

    case IDB_SYSTEM_ASSOCIATE:
    {
      // **************** NanaZip Modification Start ****************
      ::K7UserModernLaunchDefaultAppsSettings();
      // **************** NanaZip Modification End ****************
    }

    default:
      return CPropertyPage::OnButtonClicked(buttonID, buttonHWND);
  }

  Changed();
  return true;
}


bool CMenuPage::OnCommand(int code, int itemID, LPARAM param)
{
  if (code == CBN_SELCHANGE && itemID == IDC_SYSTEM_ZONE)
  {
    _writeZone_Changed = true;
    Changed();
    return true;
  }
  return CPropertyPage::OnCommand(code, itemID, param);
}


bool CMenuPage::OnNotify(UINT controlID, LPNMHDR lParam)
{
  if (lParam->hwndFrom == HWND(_listView))
  {
    switch (lParam->code)
    {
      case (LVN_ITEMCHANGED):
        return OnItemChanged((const NMLISTVIEW *)lParam);
    }
  }
  return CPropertyPage::OnNotify(controlID, lParam);
}


bool CMenuPage::OnItemChanged(const NMLISTVIEW *info)
{
  if (_initMode)
    return true;
  if ((info->uChanged & LVIF_STATE) != 0)
  {
    UINT oldState = info->uOldState & LVIS_STATEIMAGEMASK;
    UINT newState = info->uNewState & LVIS_STATEIMAGEMASK;
    if (oldState != newState)
    {
      _flags_Changed = true;
      Changed();
    }
  }
  return true;
}
