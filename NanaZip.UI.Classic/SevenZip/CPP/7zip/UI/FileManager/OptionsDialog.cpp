// OptionsDialog.cpp



#include "StdAfx.h"
#include <K7User.XZipLanguage.h>



#include "../../../Windows/Control/Dialog.h"

#include "../../../Windows/Control/PropertyPage.h"



#include "DialogSize.h"



#include "EditPage.h"

#include "EditPageRes.h"

#include "FoldersPage.h"

#include "FoldersPageRes.h"

#include "MenuPage.h"

#include "MenuPageRes.h"

#include "SettingsPage.h"

#include "SettingsPageRes.h"



#include "App.h"

#include "LangUtils.h"

#include "MyLoadMenu.h"



#include "resource.h"

#include "resourceGui.h"

// **************** NanaZip Modification Start ****************

#include <appmodel.h>
#include <K7User.DialogTextLayout.h>

#include <shellapi.h>
#include "../../../../../../NanaZip.Core/SevenZip/C/7zVersion.h"
#ifndef XZIP_UPSTREAM_VERSION
#error XZIP_UPSTREAM_VERSION must be supplied from NanaZipUpstreamVersion
#endif

#include <vector>

#ifndef XZIP_DISPLAY_VERSION
#error XZIP_DISPLAY_VERSION must be supplied from XZipVersion
#endif
#define XZIP_STRINGIZE_VERSION_INNER(Value) #Value
#define XZIP_STRINGIZE_VERSION(Value) XZIP_STRINGIZE_VERSION_INNER(Value)

// **************** NanaZip Modification End ****************



using namespace NWindows;



// **************** NanaZip Modification Start ****************

class CSettingsAboutPage: public NControl::CPropertyPage

{

  HICON _logoIcon = nullptr;



  void UpdateLogo()

  {

    const HWND IconControl = GetItem(IDT_SETTINGS_ABOUT_ICON);

    if (!IconControl)

      return;

    const UINT Dpi = ::GetDpiForWindow((HWND)*this);

    const int Size = ::MulDiv(48, Dpi ? Dpi : 96, 96);

    const HICON Icon = static_cast<HICON>(::LoadImageW(::GetModuleHandleW(nullptr),

        MAKEINTRESOURCEW(IDI_ICON), IMAGE_ICON, Size, Size, LR_DEFAULTCOLOR));

    if (!Icon)

      return;

    const RECT bounds = NanaZipDialogLayout::ChildBounds(*this, IconControl);
    ::SetWindowPos(IconControl, nullptr, bounds.left, bounds.top, Size, Size,
        SWP_NOZORDER | SWP_NOACTIVATE);

    if (_logoIcon)

      ::DestroyIcon(_logoIcon);

    _logoIcon = Icon;

    ::InvalidateRect(IconControl, nullptr, TRUE);

  }



  bool OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override

  {

    if (message == WM_INITDIALOG)
      ::SetPropW(*this, L"xZip.BodyActionsOnly", reinterpret_cast<HANDLE>(1));

    if (message == WM_DRAWITEM)

    {

      const auto Draw = reinterpret_cast<const DRAWITEMSTRUCT *>(lParam);

      if (Draw && Draw->CtlType == ODT_STATIC && Draw->CtlID == IDT_SETTINGS_ABOUT_ICON)

      {

        const HBRUSH Background = reinterpret_cast<HBRUSH>(::SendMessageW((HWND)*this,

            WM_CTLCOLORSTATIC, reinterpret_cast<WPARAM>(Draw->hDC),

            reinterpret_cast<LPARAM>(Draw->hwndItem)));

        ::FillRect(Draw->hDC, &Draw->rcItem,

            Background ? Background : ::GetSysColorBrush(COLOR_BTNFACE));

        if (_logoIcon)

          ::DrawIconEx(Draw->hDC, Draw->rcItem.left, Draw->rcItem.top, _logoIcon,

              Draw->rcItem.right - Draw->rcItem.left, Draw->rcItem.bottom - Draw->rcItem.top,

              0, nullptr, DI_NORMAL);

        return true;

      }

    }

    if (message == WM_DPICHANGED || message == WM_DPICHANGED_AFTERPARENT)

      UpdateLogo();

    return CPropertyPage::OnMessage(message, wParam, lParam);

  }



  bool OnDestroy() override

  {
    ::RemovePropW(*this, L"xZip.BodyActionsOnly");

    if (_logoIcon)

      ::DestroyIcon(_logoIcon);

    _logoIcon = nullptr;

    return CPropertyPage::OnDestroy();

  }



  bool OnInit() override

  {

    UpdateLogo();

    SetItemText(IDT_SETTINGS_ABOUT_HELP,

        XZipLanguage::Text(L"基于以下开源项目构建", L"Built on the following open-source projects"));

    SetItemText(IDB_SETTINGS_WEBSITE, XZipLanguage::Text(L"官方主页", L"Website"));

    SetItemText(IDB_SETTINGS_7ZIP_WEBSITE, XZipLanguage::Text(L"官方主页", L"Website"));
    SetItemTextA(IDT_SETTINGS_ABOUT_NAME, "xZip " XZIP_STRINGIZE_VERSION(XZIP_DISPLAY_VERSION));
    SetItemTextA(IDT_SETTINGS_NANAZIP_NAME, "NanaZip " XZIP_STRINGIZE_VERSION(XZIP_UPSTREAM_VERSION));
    SetItemTextA(IDT_SETTINGS_7ZIP_NAME, "7-Zip " MY_VERSION_NUMBERS);

    return true;

  }



  bool OnButtonClicked(int buttonID, HWND buttonHWND) override

  {

    const wchar_t *Url = nullptr;

    switch (buttonID)

    {
      case IDB_SETTINGS_WEBSITE: Url = L"https://nanazip.org/"; break;

      case IDB_SETTINGS_GITHUB: Url = L"https://github.com/M2Team/NanaZip"; break;

      case IDB_SETTINGS_7ZIP_WEBSITE: Url = L"https://www.7-zip.org/"; break;

      case IDB_SETTINGS_7ZIP_GITHUB: Url = L"https://github.com/ip7z/7zip"; break;

      default: break;

    }

    if (!Url)

      return CPropertyPage::OnButtonClicked(buttonID, buttonHWND);

    ::ShellExecuteW(*this, L"open", Url, nullptr, nullptr, SW_SHOWNORMAL);

    return true;

  }

};

// **************** NanaZip Modification End ****************



// **************** NanaZip Modification Start ****************
void OptionsDialog(HWND hwndOwner, HINSTANCE hInstance, unsigned startPageID = 0);
// **************** NanaZip Modification End ****************

// **************** NanaZip Modification Start ****************
void OptionsDialog(HWND hwndOwner, HINSTANCE /* hInstance */, unsigned startPageID)
// **************** NanaZip Modification End ****************

{

  CMenuPage menuPage;

  CFoldersPage foldersPage;

  CEditPage editPage;

  CSettingsPage settingsPage;

  // **************** NanaZip Modification Start ****************

  CSettingsAboutPage aboutPage;

  // **************** NanaZip Modification End ****************



  CObjectVector<NControl::CPageInfo> pages;

  BIG_DIALOG_SIZE(200, 200);



  const UINT pageIDs[] = {

      SIZED_DIALOG(IDD_MENU),

      SIZED_DIALOG(IDD_FOLDERS),

      SIZED_DIALOG(IDD_EDIT),

      SIZED_DIALOG(IDD_SETTINGS),

      // **************** NanaZip Modification Start ****************

      IDD_SETTINGS_ABOUT

      // **************** NanaZip Modification End ****************

  };



  // **************** NanaZip Modification Start ****************

  NControl::CPropertyPage *pagePointers[] = {

      &menuPage, &foldersPage, &editPage, &settingsPage, &aboutPage };

  static_assert(ARRAY_SIZE(pageIDs) == ARRAY_SIZE(pagePointers), "Settings page mapping mismatch");
  unsigned startPage = 0;

  // **************** NanaZip Modification End ****************



  for (unsigned i = 0; i < ARRAY_SIZE(pageIDs); i++)

  {

    NControl::CPageInfo &page = pages.AddNew();

    page.ID = pageIDs[i];

    LangString_OnlyFromLangFile(page.ID, page.Title);

    // **************** NanaZip Modification Start ****************

    if (page.ID == IDD_SETTINGS_ABOUT)

      page.Title = XZipLanguage::Text(L"关于", L"About");

    else if (page.ID == IDD_SETTINGS)

      page.Title = XZipLanguage::Text(L"外观", L"Appearance");

    // **************** NanaZip Modification End ****************

    page.Page = pagePointers[i];

    // **************** NanaZip Modification Start ****************
    if (page.ID == startPageID)
      startPage = i;
    // **************** NanaZip Modification End ****************

  }



  // **************** NanaZip Modification Start ****************

  INT_PTR res = NControl::MyPropertySheet(pages, hwndOwner, UString(XZipLanguage::Text(L"设置", L"Settings")), startPage);

  // **************** NanaZip Modification End ****************



  if (res != -1 && res != 0)

  {

    g_App.SetListSettings();

    g_App.RefreshAllPanels();

    // **************** NanaZip Modification Start ****************

    g_App.ApplyViewBars();

    // **************** NanaZip Modification End ****************

    // ::PostMessage(hwndOwner, kLangWasChangedMessage, 0 , 0);

  }

}

