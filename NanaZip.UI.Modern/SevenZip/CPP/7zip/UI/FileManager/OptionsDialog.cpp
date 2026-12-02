// OptionsDialog.cpp



#include "StdAfx.h"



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

#include <shellapi.h>

#include <vector>

// **************** NanaZip Modification End ****************



using namespace NWindows;



// **************** NanaZip Modification Start ****************

class CSettingsToolsPage: public NControl::CPropertyPage

{

  bool OnInit() override

  {

    SetItemText(IDB_SETTINGS_BENCHMARK, L"基准测试(&B)…");

    SetItemText(IDT_SETTINGS_BENCHMARK_HELP, L"测试本机的压缩与解压性能。");

    return true;

  }



  bool OnButtonClicked(int buttonID, HWND buttonHWND) override

  {

    if (buttonID == IDB_SETTINGS_BENCHMARK)

      return OnMenuCommand(GetParent(), IDM_BENCHMARK);

    return CPropertyPage::OnButtonClicked(buttonID, buttonHWND);

  }

};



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

    RECT NameBounds = {}, VersionBounds = {}, IconBounds = {};

    const HWND VersionControl = GetItem(IDT_SETTINGS_ABOUT_VERSION);

    if (::GetWindowRect(GetItem(IDT_SETTINGS_ABOUT_NAME), &NameBounds) &&

        ::GetWindowRect(VersionControl, &VersionBounds) &&

        ::GetWindowRect(IconControl, &IconBounds))

    {

      int LineHeight = VersionBounds.bottom - VersionBounds.top;

      const HDC Dc = ::GetDC(VersionControl);

      if (Dc)

      {

        const HFONT Font = reinterpret_cast<HFONT>(::SendMessageW(VersionControl, WM_GETFONT, 0, 0));

        const HGDIOBJ Previous = Font ? ::SelectObject(Dc, Font) : nullptr;

        TEXTMETRICW Metrics = {};

        if (::GetTextMetricsW(Dc, &Metrics))

          LineHeight = Metrics.tmHeight;

        if (Previous)

          ::SelectObject(Dc, Previous);

        ::ReleaseDC(VersionControl, Dc);

      }

      POINT Position = { IconBounds.left,

          NameBounds.top + (VersionBounds.top + LineHeight - NameBounds.top - Size) / 2 };

      ::ScreenToClient((HWND)*this, &Position);

      ::SetWindowPos(IconControl, nullptr, Position.x, Position.y, Size, Size,

          SWP_NOZORDER | SWP_NOACTIVATE);

    }

    if (_logoIcon)

      ::DestroyIcon(_logoIcon);

    _logoIcon = Icon;

    ::InvalidateRect(IconControl, nullptr, TRUE);

  }



  bool OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override

  {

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

    if (_logoIcon)

      ::DestroyIcon(_logoIcon);

    _logoIcon = nullptr;

    return CPropertyPage::OnDestroy();

  }



  bool OnInit() override

  {

    UpdateLogo();

    SetItemText(IDT_SETTINGS_ABOUT_HELP,

        L"\u57fa\u4e8e\u4ee5\u4e0b\u5f00\u6e90\u9879\u76ee\u6784\u5efa");

    SetItemText(IDB_SETTINGS_WEBSITE, L"\u5b98\u65b9\u4e3b\u9875");

    SetItemText(IDB_SETTINGS_7ZIP_WEBSITE, L"\u5b98\u65b9\u4e3b\u9875");

    SetItemText(IDT_SETTINGS_ABOUT_VERSION, L"版本 0.3");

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



void OptionsDialog(HWND hwndOwner, HINSTANCE hInstance, unsigned startPage = 0);

void OptionsDialog(HWND hwndOwner, HINSTANCE /* hInstance */, unsigned startPage)

{

  CMenuPage menuPage;

  CFoldersPage foldersPage;

  CEditPage editPage;

  CSettingsPage settingsPage;

  // **************** NanaZip Modification Start ****************

  CSettingsToolsPage toolsPage;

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

      IDD_SETTINGS_TOOLS,

      IDD_SETTINGS_ABOUT

      // **************** NanaZip Modification End ****************

  };



  // **************** NanaZip Modification Start ****************

  NControl::CPropertyPage *pagePointers[] = {

      &menuPage, &foldersPage, &editPage, &settingsPage, &toolsPage, &aboutPage };

  // **************** NanaZip Modification End ****************



  for (unsigned i = 0; i < ARRAY_SIZE(pageIDs); i++)

  {

    NControl::CPageInfo &page = pages.AddNew();

    page.ID = pageIDs[i];

    LangString_OnlyFromLangFile(page.ID, page.Title);

    // **************** NanaZip Modification Start ****************

    if (page.ID == IDD_SETTINGS_TOOLS)

      page.Title = L"工具";

    else if (page.ID == IDD_SETTINGS_ABOUT)

      page.Title = L"关于";

    else if (page.ID == IDD_SETTINGS)

      page.Title = L"外观";

    // **************** NanaZip Modification End ****************

    page.Page = pagePointers[i];

  }



  // **************** NanaZip Modification Start ****************

  INT_PTR res = NControl::MyPropertySheet(pages, hwndOwner, UString(L"设置"), startPage);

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

