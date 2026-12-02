// Windows/Control/PropertyPage.cpp

#include "StdAfx.h"
#include <K7User.XZipLanguage.h>

#ifndef _UNICODE
#include "../../Common/StringConvert.h"
#endif

#include "PropertyPage.h"
// **************** NanaZip Modification Start ****************
#include <commctrl.h>
// **************** NanaZip Modification End ****************

extern HINSTANCE g_hInstance;
#ifndef _UNICODE
extern bool g_IsNT;
#endif

namespace NWindows {
namespace NControl {

// **************** NanaZip Modification Start ****************
// Options pages use Microsoft YaHei UI at a 12-point (14-DIP) body size, applied
// to every control because the dialog templates keep the upstream font.
static thread_local HFONT g_PropertySheetFont = NULL;

struct CPropertySheetFont
{
  HFONT Previous;
  HFONT Font;
  CPropertySheetFont(HWND owner): Previous(g_PropertySheetFont)
  {
    LOGFONTW info = {};
    info.lfHeight = -::MulDiv(12, (int)::GetDpiForWindow(owner), 96);
    info.lfWeight = FW_NORMAL;
    info.lfCharSet = DEFAULT_CHARSET;
    info.lfQuality = CLEARTYPE_QUALITY;
    ::lstrcpyW(info.lfFaceName, L"Microsoft YaHei UI");
    Font = ::CreateFontIndirectW(&info);
    g_PropertySheetFont = Font;
  }
  ~CPropertySheetFont()
  {
    g_PropertySheetFont = Previous;
    if (Font)
      ::DeleteObject(Font);
  }
};

static BOOL CALLBACK SetPropertySheetControlFont(HWND window, LPARAM font)
{
  ::SendMessageW(window, WM_SETFONT, (WPARAM)font, TRUE);
  return TRUE;
}

static void SetPropertySheetFont(HWND window)
{
  if (g_PropertySheetFont)
  {
    SetPropertySheetControlFont(window, (LPARAM)g_PropertySheetFont);
    ::EnumChildWindows(window, SetPropertySheetControlFont, (LPARAM)g_PropertySheetFont);
  }
}

static int CALLBACK PropertySheetFontCallback(HWND window, UINT message, LPARAM)
{
  if (message == PSCB_INITIALIZED)
  {
    SetPropertySheetFont(window);
    ::SetDlgItemTextW(window, IDOK, XZipLanguage::Text(L"确定", L"OK"));
    ::SetDlgItemTextW(window, IDCANCEL, XZipLanguage::Text(L"取消", L"Cancel"));
    const int applyButton = 0x3021; // Property sheet Apply button (prsht.h).
    ::SetDlgItemTextW(window, applyButton, XZipLanguage::Text(L"应用(&A)", L"&Apply"));
    // Keep native tab painting and height; allow four CJK characters plus padding.
    HWND tab = PropSheet_GetTabControl(window);
    RECT item = {};
    const int index = TabCtrl_GetItemCount(tab) > 1 ? 1 : 0;
    if (TabCtrl_GetItemRect(tab, index, &item))
    {
      HDC dc = ::GetDC(tab);
      if (dc)
      {
        HGDIOBJ previous = ::SelectObject(dc, g_PropertySheetFont);
        SIZE text = {};
        const BOOL measured = ::GetTextExtentPoint32W(dc, L"设置选项", 4, &text);
        const int count = TabCtrl_GetItemCount(tab);
        for (int i = 0; i < count; ++i)
        {
          wchar_t caption[128] = {};
          TCITEMW tabItem = {};
          tabItem.mask = TCIF_TEXT;
          tabItem.pszText = caption;
          tabItem.cchTextMax = ARRAYSIZE(caption);
          SIZE width = {};
          if (::SendMessageW(tab, TCM_GETITEMW, i, reinterpret_cast<LPARAM>(&tabItem)) &&
              ::GetTextExtentPoint32W(dc, caption, ::lstrlenW(caption), &width) && width.cx > text.cx)
            text.cx = width.cx;
        }
        ::SelectObject(dc, previous);
        ::ReleaseDC(tab, dc);
        if (measured)
        {
          ::SetWindowLongPtrW(tab, GWL_STYLE,
              ::GetWindowLongPtrW(tab, GWL_STYLE) | TCS_FIXEDWIDTH);
          TabCtrl_SetItemSize(tab,
              text.cx + ::MulDiv(12, (int)::GetDpiForWindow(tab), 96),
              item.bottom - item.top);
        }
      }
    }
  }
  return 0;
}
// **************** NanaZip Modification End ****************

static INT_PTR APIENTRY MyProperyPageProcedure(HWND dialogHWND, UINT message, WPARAM wParam, LPARAM lParam)
{
  CWindow tempDialog(dialogHWND);
  if (message == WM_INITDIALOG)
    tempDialog.SetUserDataLongPtr(((PROPSHEETPAGE *)lParam)->lParam);
  CDialog *dialog = (CDialog *)(tempDialog.GetUserDataLongPtr());
  if (dialog == NULL)
    return FALSE;
  if (message == WM_INITDIALOG)
  {
    dialog->Attach(dialogHWND);
    // **************** NanaZip Modification Start ****************
    SetPropertySheetFont(dialogHWND);
    // **************** NanaZip Modification End ****************
  }
  try { return BoolToBOOL(dialog->OnMessage(message, wParam, lParam)); }
  catch(...) { return TRUE; }
}

bool CPropertyPage::OnNotify(UINT /* controlID */, LPNMHDR lParam)
{
  switch (lParam->code)
  {
    case PSN_APPLY: SetMsgResult(OnApply(LPPSHNOTIFY(lParam))); break;
    case PSN_KILLACTIVE: SetMsgResult(BoolToBOOL(OnKillActive(LPPSHNOTIFY(lParam)))); break;
    case PSN_SETACTIVE: SetMsgResult(OnSetActive(LPPSHNOTIFY(lParam))); break;
    case PSN_RESET: OnReset(LPPSHNOTIFY(lParam)); break;
    default: return false;
  }
  return true;
}

INT_PTR MyPropertySheet(const CObjectVector<CPageInfo> &pagesInfo, HWND hwndParent, const UString &title, unsigned startPage)
{
  CPropertySheetFont font(hwndParent);
  #ifndef _UNICODE
  AStringVector titles;
  #endif
  #ifndef _UNICODE
  CRecordVector<PROPSHEETPAGEA> pagesA;
  #endif
  CRecordVector<PROPSHEETPAGEW> pagesW;

  unsigned i;
  #ifndef _UNICODE
  for (i = 0; i < pagesInfo.Size(); i++)
    titles.Add(GetSystemString(pagesInfo[i].Title));
  #endif

  for (i = 0; i < pagesInfo.Size(); i++)
  {
    const CPageInfo &pageInfo = pagesInfo[i];
    #ifndef _UNICODE
    {
      PROPSHEETPAGE page;
      page.dwSize = sizeof(page);
      page.dwFlags = 0;
      page.hInstance = g_hInstance;
      page.pszTemplate = MAKEINTRESOURCE(pageInfo.ID);
      page.pszIcon = NULL;
      page.pfnDlgProc = NWindows::NControl::MyProperyPageProcedure;

      if (titles[i].IsEmpty())
        page.pszTitle = NULL;
      else
      {
        page.dwFlags |= PSP_USETITLE;
        page.pszTitle = titles[i];
      }
      page.lParam = (LPARAM)pageInfo.Page;
      page.pfnCallback = NULL;
      pagesA.Add(page);
    }
    #endif
    {
      PROPSHEETPAGEW page;
      page.dwSize = sizeof(page);
      page.dwFlags = 0;
      page.hInstance = g_hInstance;
      page.pszTemplate = MAKEINTRESOURCEW(pageInfo.ID);
      page.pszIcon = NULL;
      page.pfnDlgProc = NWindows::NControl::MyProperyPageProcedure;

      if (pageInfo.Title.IsEmpty())
        page.pszTitle = NULL;
      else
      {
        page.dwFlags |= PSP_USETITLE;
        page.pszTitle = pageInfo.Title;
      }
      page.lParam = (LPARAM)pageInfo.Page;
      page.pfnCallback = NULL;
      pagesW.Add(page);
    }
  }

  #ifndef _UNICODE
  if (!g_IsNT)
  {
    PROPSHEETHEADER sheet;
    sheet.dwSize = sizeof(sheet);
    sheet.dwFlags = PSH_PROPSHEETPAGE | PSH_NOCONTEXTHELP;
    sheet.hwndParent = hwndParent;
    sheet.hInstance = g_hInstance;
    AString titleA (GetSystemString(title));
    sheet.pszCaption = titleA;
    sheet.nPages = pagesInfo.Size();
    sheet.nStartPage = startPage;
    sheet.ppsp = &pagesA.Front();
    sheet.pfnCallback = NULL;
    return ::PropertySheetA(&sheet);
  }
  else
  #endif
  {
    PROPSHEETHEADERW sheet;
    sheet.dwSize = sizeof(sheet);
    sheet.dwFlags = PSH_PROPSHEETPAGE | PSH_NOCONTEXTHELP | PSH_USECALLBACK;
    sheet.hwndParent = hwndParent;
    sheet.hInstance = g_hInstance;
    sheet.pszCaption = title;
    sheet.nPages = pagesInfo.Size();
    sheet.nStartPage = startPage;
    sheet.ppsp = &pagesW.Front();
    // **************** NanaZip Modification Start ****************
    sheet.pfnCallback = PropertySheetFontCallback;
    // **************** NanaZip Modification End ****************
    return ::PropertySheetW(&sheet);
  }
}

}}
