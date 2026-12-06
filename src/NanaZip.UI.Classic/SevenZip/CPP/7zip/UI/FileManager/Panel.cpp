// Panel.cpp

#include "StdAfx.h"

#include <WindowsX.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
// #include <stdio.h>

#include "../../../Common/IntToString.h"
#include "../../../Common/StringConvert.h"

#include "../../../Windows/FileName.h"
#include "../../../Windows/ErrorMsg.h"
#include "../../../Windows/PropVariant.h"
#include "../../../Windows/Thread.h"

#include "../../PropID.h"

#include "resource.h"
#include "../GUI/ExtractRes.h"

#include "../Common/ArchiveName.h"
#include "../Common/CompressCall.h"
#include "../Common/ZipRegistry.h"

#include "../Agent/IFolderArchive.h"

#include "App.h"
#include "ExtractCallback.h"
#include "FSFolder.h"
#include "FormatUtils.h"
#include "Panel.h"
#include "RootFolder.h"
// **************** NanaZip Modification Start ****************
#include <K7Base.h>
#include <K7User.h>
#include <K7User.ListViewCellTip.h>
#include "NativeToolbar.h"
// **************** NanaZip Modification End ****************

#include "PropertyNameRes.h"

using namespace NWindows;
using namespace NControl;

#ifndef _UNICODE
extern bool g_IsNT;
#endif

static const UINT_PTR kTimerID = 1;
static const UINT kTimerElapse = 1000;
// **************** NanaZip Modification Start ****************
static const UINT kFitColumnWidthsMessage = WM_APP + 0x4E7;
// **************** NanaZip Modification End ****************

static DWORD kStyles[4] = { LVS_ICON, LVS_SMALLICON, LVS_LIST, LVS_REPORT };

// static const int kCreateFolderID = 101;

extern HINSTANCE g_hInstance;
extern DWORD g_ComCtl32Version;

void CPanel::Release()
{
  // It's for unloading COM dll's: don't change it.
  CloseOpenFolders();
  _sevenZipContextMenu.Release();
  _systemContextMenu.Release();
}

CPanel::~CPanel()
{
  CloseOpenFolders();
}

HWND CPanel::GetParent() const
{
  HWND h = CWindow2::GetParent();
  return (h == 0) ? _mainWindow : h;
}

static bool RenderFluentGlyphToImageList(
    HIMAGELIST hImageList,
    int slotSize,
    int iconSize,
    wchar_t glyph,
    COLORREF color)
{
    using namespace Gdiplus;
    Bitmap bitmap(slotSize, slotSize, PixelFormat32bppARGB);
    Graphics g(&bitmap);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.Clear(Color(0, 0, 0, 0));

    FontFamily fontFamily(L"Segoe Fluent Icons");
    const FontFamily* pFamily = &fontFamily;
    FontFamily fallbackFamily(L"Segoe MDL2 Assets");
    if (!fontFamily.IsAvailable())
        pFamily = &fallbackFamily;

    Font font(pFamily, (REAL)iconSize, FontStyleRegular, UnitPixel);
    SolidBrush brush(Color(255, GetRValue(color), GetGValue(color), GetBValue(color)));

    StringFormat format;
    format.SetAlignment(StringAlignmentCenter);
    format.SetLineAlignment(StringAlignmentCenter);
    RectF layoutRect(0, 0, (REAL)slotSize, (REAL)slotSize);
    g.DrawString(&glyph, 1, &font, layoutRect, &format, &brush);

    HICON hIcon = NULL;
    if (bitmap.GetHICON(&hIcon) == Ok && hIcon)
    {
        ImageList_AddIcon(hImageList, hIcon);
        DestroyIcon(hIcon);
        return true;
    }
    return false;
}

// **************** NanaZip Modification Start ****************
static RECT AddressDropdownRect(HWND window)
{
  RECT rect;
  ::GetClientRect(window, &rect);
  const int side = MyMin((int)(rect.bottom - rect.top), (int)(rect.right - rect.left));
  rect.left = rect.right - side;
  return rect;
}

// Keep the native editable ComboBoxEx, its history and notifications. Only
// replace its frame and dropdown button. Mouse gestures still use the native
// button so capture, popup dismissal and history notifications remain intact.
static LRESULT CALLBACK AddressComboSubclassProc(HWND window, UINT message,
    WPARAM wParam, LPARAM lParam, UINT_PTR subclassID, DWORD_PTR)
{
  wchar_t className[32] = {};
  ::GetClassNameW(window, className, ARRAY_SIZE(className));
  const bool outer = wcscmp(className, WC_COMBOBOXEXW) == 0;
  HWND nativeCombo = outer ? (HWND)::SendMessageW(window, CBEM_GETCOMBOCONTROL, 0, 0) : window;
  if (!nativeCombo) nativeCombo = window;
  if (message == WM_NCDESTROY)
  {
    ::RemoveWindowSubclass(window, AddressComboSubclassProc, subclassID);
    return ::DefSubclassProc(window, message, wParam, lParam);
  }
  if (!outer && (message == WM_LBUTTONDOWN || message == WM_LBUTTONDBLCLK ||
      message == WM_LBUTTONUP || message == WM_MOUSEMOVE))
  {
    const RECT button = AddressDropdownRect(window);
    POINT point = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    if (::PtInRect(&button, point))
    {
      COMBOBOXINFO info = {};
      info.cbSize = sizeof(info);
      if (::GetComboBoxInfo(window, &info))
        lParam = MAKELPARAM((info.rcButton.left + info.rcButton.right) / 2,
            (info.rcButton.top + info.rcButton.bottom) / 2);
    }
    if (message == WM_MOUSEMOVE)
    {
      TRACKMOUSEEVENT track = { sizeof(track), TME_LEAVE, window, 0 };
      ::TrackMouseEvent(&track);
      ::InvalidateRect(window, &button, FALSE);
    }
  }
  else if (message == WM_MOUSELEAVE)
  {
    const RECT button = AddressDropdownRect(window);
    ::InvalidateRect(window, &button, FALSE);
  }
  if (message == WM_CTLCOLOREDIT || message == WM_CTLCOLORSTATIC ||
      message == WM_CTLCOLORLISTBOX)
  {
    const NXZipNative::CColors colors;
    HDC dc = (HDC)wParam;
    ::SetTextColor(dc, colors.Text);
    ::SetBkColor(dc, colors.Face);
    ::SetDCBrushColor(dc, colors.Face);
    return (LRESULT)::GetStockObject(DC_BRUSH);
  }

  const LRESULT result = ::DefSubclassProc(window, message, wParam, lParam);
  if (message == WM_PAINT || message == WM_PRINTCLIENT)
  {
    HDC dc = message == WM_PRINTCLIENT ? (HDC)wParam : ::GetDC(window);
    if (dc)
    {
      RECT rect;
      ::GetClientRect(window, &rect);
      const int savedDC = ::SaveDC(dc);
      const NXZipNative::CColors colors;
      const RECT button = AddressDropdownRect(window);
      POINT cursor;
      ::GetCursorPos(&cursor);
      ::ScreenToClient(window, &cursor);
      const bool enabled = ::IsWindowEnabled(window) != FALSE;
      const bool hot = enabled && ::PtInRect(&button, cursor);
      const bool dropped = ::SendMessageW(nativeCombo, CB_GETDROPPEDSTATE, 0, 0) != 0;
      // Also clear the reserved gap after the edit control: ComboBoxEx can
      // leave a native edge there before the address field receives focus.
      RECT buttonBackground = button;
      buttonBackground.left = MyMax((int)rect.left,
          (int)button.left - NXZipNative::Scale(window, 3));
      COMBOBOXINFO info = {};
      info.cbSize = sizeof(info);
      RECT editRect;
      if (::GetComboBoxInfo(nativeCombo, &info) && info.hwndItem &&
          ::GetWindowRect(info.hwndItem, &editRect))
      {
        ::MapWindowPoints(NULL, window, (POINT *)&editRect, 2);
        buttonBackground.left = MyMin(button.left, MyMax(rect.left, editRect.right));
      }
      NXZipNative::Fill(dc, buttonBackground, colors.Face);
      // Centre the background and chevron inside the frame's visible interior;
      // retain the complete square above for native dropdown hit testing.
      const int inset = NXZipNative::Scale(window, 3);
      RECT interior = rect;
      ::InflateRect(&interior, -inset, -inset);
      RECT buttonFaceRect;
      if (!::IntersectRect(&buttonFaceRect, &button, &interior)) buttonFaceRect = button;
      // Paint only a state background, without a separate button outline.
      // The enclosing address frame is drawn below.
      const COLORREF buttonFace = dropped ? colors.Pressed : hot ? colors.Hot : colors.Face;
      NXZipNative::DrawCard(window, dc, buttonFaceRect, buttonFace, buttonFace);
      {
        Gdiplus::Graphics graphics(dc);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        const Gdiplus::REAL x = (buttonFaceRect.left + buttonFaceRect.right - 1) / 2.0f;
        const Gdiplus::REAL y = (buttonFaceRect.top + buttonFaceRect.bottom - 1) / 2.0f;
        const Gdiplus::REAL arm = (Gdiplus::REAL)NXZipNative::Scale(window, 4);
        const COLORREF ink = enabled ? colors.Text : ::GetSysColor(COLOR_GRAYTEXT);
        Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(ink), GetGValue(ink),
            GetBValue(ink)), (Gdiplus::REAL)NXZipNative::Scale(window, 1));
        const Gdiplus::PointF points[] = {
          Gdiplus::PointF(x - arm, y - arm / 2),
          Gdiplus::PointF(x, y + arm / 2),
          Gdiplus::PointF(x + arm, y - arm / 2)
        };
        graphics.DrawLines(&pen, points, 3);
      }
      ::ExcludeClipRect(dc, rect.left + inset, rect.top + inset,
          rect.right - inset, rect.bottom - inset);
      NXZipNative::Fill(dc, rect, colors.Background);
      if (rect.right > inset * 2 && rect.bottom > inset * 2)
        NXZipNative::DrawCard(window, dc, rect, colors.Face, colors.Border, inset);
      ::RestoreDC(dc, savedDC);
      if (message != WM_PRINTCLIENT)
        ::ReleaseDC(window, dc);
    }
  }
  return result;
}
// **************** NanaZip Modification End ****************

#define kClassName L"NanaZip::Panel"


HRESULT CPanel::Create(HWND mainWindow, HWND parentWindow, UINT id,
    const UString &currentFolderPrefix,
    const UString &arcFormat,
    CPanelCallback *panelCallback, CAppState *appState,
    bool needOpenArc,
    COpenResult &openRes)
{
  _mainWindow = mainWindow;
  _processTimer = true;
  _processNotify = true;
  _processStatusBar = true;

  _panelCallback = panelCallback;
  _appState = appState;
  // _index = index;
  _baseID = id;
  _comboBoxID = _baseID + 3;
  _statusBarID = _comboBoxID + 1;

  UString cfp = currentFolderPrefix;

  if (!currentFolderPrefix.IsEmpty())
    if (currentFolderPrefix[0] == L'.')
    {
      FString cfpF;
      if (NFile::NDir::MyGetFullPathName(us2fs(currentFolderPrefix), cfpF))
        cfp = fs2us(cfpF);
    }

  RINOK(BindToPath(cfp, arcFormat, openRes));

  if (needOpenArc && !openRes.ArchiveIsOpened)
    return S_OK;

  // **************** NanaZip Modification Start ****************
  if (!CreateEx(0, kClassName, 0, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
      0, 0, _xSize, 260,
      parentWindow, (HMENU)(UINT_PTR)id, g_hInstance))
    return E_FAIL;
  // **************** NanaZip Modification End ****************
  PanelCreated = true;

  return S_OK;
}

// extern UInt32 g_NumMessages;

LRESULT CPanel::OnMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // g_NumMessages++;
  switch (message)
  {
    // **************** NanaZip Modification Start ****************
    case kFitColumnWidthsMessage:
      AutoFitLastColumn();
      _needSaveInfo = true;
      SaveListViewInfo();
      return 0;
    // **************** NanaZip Modification End ****************
    // **************** NanaZip Modification Start ****************
    case WM_PAINT:
    {
      // K7User replaces the panel's erased background with white/black after
      // WM_ERASEBKGND. Paint the exposed header surface in the final paint
      // pass, using the same palette as the toolbar. WS_CLIPCHILDREN keeps
      // the native path field, up button and file list out of this fill.
      PAINTSTRUCT paint;
      HDC dc = ::BeginPaint(*this, &paint);
      const NXZipNative::CColors colors;
      NXZipNative::Fill(dc, paint.rcPaint, colors.Background);
      ::EndPaint(*this, &paint);
      return 0;
    }
    case WM_ERASEBKGND:
    {
      HDC hdc = (HDC)wParam;
      RECT rc;
      ::GetClientRect(*this, &rc);
      bool isDark = false;
      HKEY hKey;
      if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
      {
        DWORD light = 1, size = sizeof(light);
        if (RegQueryValueExW(hKey, L"AppsUseLightTheme", NULL, NULL, (LPBYTE)&light, &size) == ERROR_SUCCESS && light == 0)
          isDark = true;
        RegCloseKey(hKey);
      }
      COLORREF bg = isDark ? RGB(32, 32, 32) : RGB(243, 243, 243);
      HBRUSH hbr = ::CreateSolidBrush(bg);
      ::FillRect(hdc, &rc, hbr);
      ::DeleteObject(hbr);
      return TRUE;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    {
      bool isDark = false;
      HKEY hKey;
      if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
      {
        DWORD light = 1, size = sizeof(light);
        if (RegQueryValueExW(hKey, L"AppsUseLightTheme", NULL, NULL, (LPBYTE)&light, &size) == ERROR_SUCCESS && light == 0)
          isDark = true;
        RegCloseKey(hKey);
      }
      COLORREF bg = isDark ? RGB(32, 32, 32) : RGB(243, 243, 243);
      static HBRUSH s_panelBrush = NULL;
      if (s_panelBrush) ::DeleteObject(s_panelBrush);
      s_panelBrush = ::CreateSolidBrush(bg);
      HDC hdc = (HDC)wParam;
      ::SetBkColor(hdc, bg);
      return (LRESULT)s_panelBrush;
    }
    // **************** NanaZip Modification End ****************
    case kShiftSelectMessage:
      OnShiftSelectMessage();
      return 0;
    case kReLoadMessage:
      RefreshListCtrl(_selectedState);
      return 0;
    case kSetFocusToListView:
      _listView.SetFocus();
      return 0;
    case kOpenItemChanged:
      // **************** NanaZip Modification Start ****************
      return OnOpenItemChanged(lParam, wParam != 0);
      // **************** NanaZip Modification End ****************
    case kRefresh_StatusBar:
      if (_processStatusBar)
        Refresh_StatusBar();
      return 0;
    #ifdef UNDER_CE
    case kRefresh_HeaderComboBox:
      LoadFullPathAndShow();
      return 0;
    #endif
    case WM_TIMER:
      OnTimer();
      return 0;
    case WM_CONTEXTMENU:
      if (OnContextMenu(HANDLE(wParam), GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)))
        return 0;
      break;
    /*
    case WM_DROPFILES:
      CompressDropFiles(HDROP(wParam));
      return 0;
    */
  }
  return CWindow2::OnMessage(message, wParam, lParam);
}

LRESULT CMyListView::OnMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // **************** NanaZip Modification Start ****************
  if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN)
  {
    _initialFocus = false;
    ::SendMessageW(*this, WM_UPDATEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEFOCUS), 0);
  }
  // **************** NanaZip Modification End ****************
  if (message == WM_CHAR)
  {
    UINT scanCode = (UINT)((lParam >> 16) & 0xFF);
    bool extended = ((lParam & 0x1000000) != 0);
    UINT virtualKey = MapVirtualKey(scanCode, 1);
    if (virtualKey == VK_MULTIPLY || virtualKey == VK_ADD ||
        virtualKey == VK_SUBTRACT)
      return 0;
    if ((wParam == '/' && extended)
        || wParam == '\\' || wParam == '/')
    {
      _panel->OpenDrivesFolder();
      return 0;
    }
  }
  else if (message == WM_SYSCHAR)
  {
    // For Alt+Enter Beep disabling
    UINT scanCode = (UINT)(lParam >> 16) & 0xFF;
    UINT virtualKey = MapVirtualKey(scanCode, 1);
    if (virtualKey == VK_RETURN || virtualKey == VK_MULTIPLY ||
        virtualKey == VK_ADD || virtualKey == VK_SUBTRACT)
      return 0;
  }
  /*
  else if (message == WM_SYSKEYDOWN)
  {
    // return 0;
  }
  */
  else if (message == WM_KEYDOWN)
  {
    bool alt = IsKeyDown(VK_MENU);
    bool ctrl = IsKeyDown(VK_CONTROL);
    bool shift = IsKeyDown(VK_SHIFT);
    switch (wParam)
    {
      /*
      case VK_RETURN:
      {
        if (shift && !alt && !ctrl)
        {
          _panel->OpenSelectedItems(false);
          return 0;
        }
        break;
      }
      */
      case VK_NEXT:
      {
        if (ctrl && !alt && !shift)
        {
          _panel->OpenFocusedItemAsInternal();
          return 0;
        }
        break;
      }
      case VK_PRIOR:
      if (ctrl && !alt && !shift)
      {
        _panel->OpenParentFolder();
        return 0;
      }
    }
  }
  #ifdef UNDER_CE
  else if (message == WM_KEYUP)
  {
    if (wParam == VK_F2) // it's VK_TSOFT2
    {
      // Activate Menu
      ::PostMessage(g_HWND, WM_SYSCOMMAND, SC_KEYMENU, 0);
      return 0;
    }
  }
  #endif
  else if (message == WM_SETFOCUS)
  {
    _panel->_lastFocusedIsList = true;
    _panel->_panelCallback->PanelWasFocused();
    // **************** NanaZip Modification Start ****************
    if (_initialFocus)
    {
      _initialFocus = false;
      HIGHCONTRASTW contrast = { sizeof(contrast) };
      BOOL alwaysShow = FALSE;
      ::SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0);
      ::SystemParametersInfoW(SPI_GETKEYBOARDCUES, 0, &alwaysShow, 0);
      if (!alwaysShow && !(contrast.dwFlags & HCF_HIGHCONTRASTON) && !IsKeyDown(VK_TAB))
        ::SendMessageW(*this, WM_UPDATEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS), 0);
    }
    else if (IsKeyDown(VK_TAB))
      ::SendMessageW(*this, WM_UPDATEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEFOCUS), 0);
    // **************** NanaZip Modification End ****************
  }
  // **************** NanaZip Modification Start ****************
  const LRESULT result = CListView2::OnMessage(message, wParam, lParam);
  if (message == WM_NCPAINT)
  {
    const NXZipNative::CColors colors;
    HIGHCONTRASTW contrast = {};
    contrast.cbSize = sizeof(contrast);
    ::SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0);
    if (!colors.Dark && !(contrast.dwFlags & HCF_HIGHCONTRASTON))
    {
      RECT bounds;
      ::GetWindowRect(*this, &bounds);
      POINT clientOrigin = {};
      ::ClientToScreen(*this, &clientOrigin);
      const int edgeX = clientOrigin.x - bounds.left;
      const int edgeY = clientOrigin.y - bounds.top;
      ::OffsetRect(&bounds, -bounds.left, -bounds.top);
      HDC dc = ::GetWindowDC(*this);
      if (dc && edgeX > 0 && edgeY > 0)
      {
        const int saved = ::SaveDC(dc);
        ::ExcludeClipRect(dc, edgeX, edgeY, bounds.right - edgeX, bounds.bottom - edgeY);
        NXZipNative::Fill(dc, bounds, ListView_GetBkColor(*this));
        HBRUSH border = ::CreateSolidBrush(RGB(225, 225, 225));
        ::FrameRect(dc, &bounds, border);
        ::DeleteObject(border);
        ::RestoreDC(dc, saved);
      }
      if (dc) ::ReleaseDC(*this, dc);
    }
  }
  return result;
  // **************** NanaZip Modification End ****************
}

/*
static LRESULT APIENTRY ComboBoxSubclassProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  CWindow tempDialog(hwnd);
  CMyComboBox *w = (CMyComboBox *)(tempDialog.GetUserDataLongPtr());
  if (w == NULL)
    return 0;
  return w->OnMessage(message, wParam, lParam);
}

LRESULT CMyComboBox::OnMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  return CallWindowProc(_origWindowProc, *this, message, wParam, lParam);
}
*/

#ifndef UNDER_CE

static LRESULT APIENTRY ComboBoxEditSubclassProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  CWindow tempDialog(hwnd);
  CMyComboBoxEdit *w = (CMyComboBoxEdit *)(tempDialog.GetUserDataLongPtr());
  if (w == NULL)
    return 0;
  return w->OnMessage(message, wParam, lParam);
}

#endif

LRESULT CMyComboBoxEdit::OnMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // See MSDN / Subclassing a Combo Box / Creating a Combo-box Toolbar
  switch (message)
  {
    // **************** NanaZip Modification Start ****************
    case WM_WINDOWPOSCHANGING:
    {
      WINDOWPOS *position = (WINDOWPOS *)lParam;
      if (!(position->flags & SWP_NOSIZE))
      {
        HWND combo = (HWND)::SendMessageW(_panel->_headerComboBox,
            CBEM_GETCOMBOCONTROL, 0, 0);
        if (combo)
        {
          const RECT button = AddressDropdownRect(combo);
          POINT edge = { button.left, 0 };
          HWND parent = ::GetParent(*this);
          ::MapWindowPoints(combo, parent, &edge, 1);
          RECT editRect;
          ::GetWindowRect(*this, &editRect);
          ::MapWindowPoints(NULL, parent, (POINT *)&editRect, 2);
          const int x = (position->flags & SWP_NOMOVE) ? editRect.left : position->x;
          const int width = MyMax((int)edge.x - x, 0);
          position->cx = MyMin(position->cx, width);
        }
      }
      break;
    }
    // **************** NanaZip Modification End ****************
    case WM_SYSKEYDOWN:
      switch (wParam)
      {
        case VK_F1:
        case VK_F2:
        {
          // check ALT
          if ((lParam & (1<<29)) == 0)
            break;
          bool alt = IsKeyDown(VK_MENU);
          bool ctrl = IsKeyDown(VK_CONTROL);
          bool shift = IsKeyDown(VK_SHIFT);
          if (alt && !ctrl && !shift)
          {
            _panel->_panelCallback->SetFocusToPath(wParam == VK_F1 ? 0 : 1);
            return 0;
          }
          break;
        }
      }
      break;
    case WM_KEYDOWN:
      switch (wParam)
      {
        case VK_TAB:
          // SendMessage(hwndMain, WM_ENTER, 0, 0);
          _panel->SetFocusToList();
          return 0;
        case VK_F9:
        {
          bool alt = IsKeyDown(VK_MENU);
          bool ctrl = IsKeyDown(VK_CONTROL);
          bool shift = IsKeyDown(VK_SHIFT);
          if (!alt && !ctrl && !shift)
          {
            g_App.SwitchOnOffOnePanel();
            return 0;
          }
          break;
        }
      }
      break;
    case WM_CHAR:
      switch (wParam)
      {
        case VK_TAB:
        case VK_ESCAPE:
          return 0;
      }
  }
  #ifndef _UNICODE
  if (g_IsNT)
    return CallWindowProcW(_origWindowProc, *this, message, wParam, lParam);
  else
  #endif
    return CallWindowProc(_origWindowProc, *this, message, wParam, lParam);
}

bool CPanel::OnCreate(CREATESTRUCT * /* createStruct */)
{
  // _virtualMode = false;
  // _sortIndex = 0;
  _sortID = kpidName;
  _ascending = true;
  _lastFocusedIsList = true;

  DWORD style = WS_CHILD | WS_VISIBLE; //  | WS_BORDER ; // | LVS_SHAREIMAGELISTS; //  | LVS_SHOWSELALWAYS;

  style |= LVS_SHAREIMAGELISTS;
  // style  |= LVS_AUTOARRANGE;
  style |= WS_CLIPCHILDREN;
  style |= WS_CLIPSIBLINGS;

  const UInt32 kNumListModes = ARRAY_SIZE(kStyles);
  if (_ListViewMode >= kNumListModes)
    _ListViewMode = kNumListModes - 1;

  style |= kStyles[_ListViewMode]
    | WS_TABSTOP
    | LVS_EDITLABELS;
  if (_mySelectMode)
    style |= LVS_SINGLESEL;

  /*
  if (_virtualMode)
    style |= LVS_OWNERDATA;
  */

  DWORD exStyle;
  exStyle = WS_EX_CLIENTEDGE;

  if (!_listView.CreateEx(exStyle, style, 0, 0, 116, 260,
      *this, (HMENU)(UINT_PTR)(_baseID + 1), g_hInstance, NULL))
    return false;

  _listView.SetUnicodeFormat();
  _listView._panel = this;
  _listView.SetWindowProc();
  // **************** NanaZip Modification Start ****************
  NanaZipListViewCellTip::Install(_listView);
  // **************** NanaZip Modification End ****************

  _listView.SetImageList(GetSysImageList(true), LVSIL_SMALL);
  _listView.SetImageList(GetSysImageList(false), LVSIL_NORMAL);

  // _exStyle |= LVS_EX_HEADERDRAGDROP;
  // DWORD extendedStyle = _listView.GetExtendedListViewStyle();
  // extendedStyle |= _exStyle;
  //  _listView.SetExtendedListViewStyle(extendedStyle);
  SetExtendedStyle();

  _listView.Show(SW_SHOW);
  _listView.InvalidateRect(NULL, true);
  _listView.Update();

  // Ensure that the common control DLL is loaded.
  INITCOMMONCONTROLSEX icex;

  icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
  icex.dwICC  = ICC_BAR_CLASSES;
  InitCommonControlsEx(&icex);

  TBBUTTON tbb [ ] =
  {
    // {0, 0, TBSTATE_ENABLED, BTNS_SEP, 0L, 0},
    {0, kParentFolderID, TBSTATE_ENABLED, BTNS_BUTTON, { 0, 0 }, 0, 0 },
    // {0, 0, TBSTATE_ENABLED, BTNS_SEP, 0L, 0},
    // {VIEW_NEWFOLDER, kCreateFolderID, TBSTATE_ENABLED, BTNS_BUTTON, 0L, 0},
  };

  // **************** NanaZip Modification Start ****************
  // Both controls belong to the panel. ReBar bands must not reorder them.
  _headerToolBar.Attach(::CreateWindowExW(0, TOOLBARCLASSNAMEW, NULL,
      WS_CHILD | WS_VISIBLE | TBSTYLE_TOOLTIPS | TBSTYLE_FLAT |
      TBSTYLE_TRANSPARENT | CCS_NODIVIDER | CCS_NORESIZE | CCS_NOPARENTALIGN,
      0, 0, 0, 0, *this,
      (HMENU)(UINT_PTR)(_baseID + 2), g_hInstance, NULL));
  // **************** NanaZip Modification End ****************

  _headerToolBar.ButtonStructSize();

  // **************** NanaZip Modification Start ****************
  TBMETRICS headerMetrics = {};
  headerMetrics.cbSize = sizeof(headerMetrics);
  headerMetrics.dwMask = TBMF_BARPAD | TBMF_BUTTONSPACING;
  ::SendMessageW(_headerToolBar, TB_SETMETRICS, 0, (LPARAM)&headerMetrics);
  ::SendMessageW(_headerToolBar, TB_SETPADDING, 0, 0);
  // **************** NanaZip Modification End ****************

  int ControlDpi = ::GetDpiForWindow(*this);
  if (ControlDpi == 0) ControlDpi = USER_DEFAULT_SCREEN_DPI;
  // **************** NanaZip Modification Start ****************
  int upBtnWidth = ::MulDiv(32, ControlDpi, USER_DEFAULT_SCREEN_DPI);
  int upBtnHeight = upBtnWidth;
  // **************** NanaZip Modification End ****************
  int slotSize = ::MulDiv(24, ControlDpi, USER_DEFAULT_SCREEN_DPI);
  int iconSize = ::MulDiv(16, ControlDpi, USER_DEFAULT_SCREEN_DPI);

  _headerImageList.Destroy();
  _headerImageList.Create(slotSize, slotSize, ILC_COLOR32, 1, 0);

  COLORREF iconColor = RGB(36, 36, 36);
  HKEY hKey;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
  {
      DWORD light = 1, size = sizeof(light);
      if (RegQueryValueExW(hKey, L"AppsUseLightTheme", NULL, NULL, (LPBYTE)&light, &size) == ERROR_SUCCESS && light == 0)
          iconColor = RGB(225, 225, 225);
      RegCloseKey(hKey);
  }

  Gdiplus::GdiplusStartupInput gdiInput;
  ULONG_PTR gdiToken = 0;
  Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, NULL);

  RenderFluentGlyphToImageList(_headerImageList, slotSize, iconSize, 0xE110, iconColor);

  Gdiplus::GdiplusShutdown(gdiToken);

  _headerToolBar.SetImageList(0, _headerImageList);
  SendMessageW(_headerToolBar, TB_SETBUTTONSIZE, 0, MAKELPARAM(upBtnWidth, upBtnHeight));

  SendMessageW(
    _headerToolBar,
    TB_ADDBUTTONSW,
    ARRAY_SIZE(tbb),
    (LPARAM)&tbb);

  #ifndef UNDER_CE
  // Load ComboBoxEx class
  icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
  icex.dwICC = ICC_USEREX_CLASSES;
  InitCommonControlsEx(&icex);
  #endif

  _headerComboBox.CreateEx(0,
      #ifdef UNDER_CE
      WC_COMBOBOXW
      #else
      WC_COMBOBOXEXW
      #endif
      , NULL,
    // **************** NanaZip Modification Start ****************
    WS_VISIBLE | WS_CHILD | CBS_DROPDOWN | CBS_AUTOHSCROLL,
      0, 0, 100, 520,
      *this,
    // **************** NanaZip Modification End ****************
      (HMENU)(UINT_PTR)(_comboBoxID),
      g_hInstance, NULL);
  #ifndef UNDER_CE
  _headerComboBox.SetUnicodeFormat(true);
  // **************** NanaZip Modification Start ****************
  HWND combo = (HWND)::SendMessageW(_headerComboBox, CBEM_GETCOMBOCONTROL, 0, 0);
  if (combo)
    ::SetWindowSubclass(combo, AddressComboSubclassProc, 1, 0);
  // ComboBoxEx can paint its selection field after the child combo. Apply
  // the same final appearance at the outer host's paint/print completion.
  ::SetWindowSubclass(_headerComboBox, AddressComboSubclassProc, 1, 0);
  // **************** NanaZip Modification End ****************

  _headerComboBox.SetImageList(GetSysImageList(true));

  _headerComboBox.SetExtendedStyle(CBES_EX_PATHWORDBREAKPROC, CBES_EX_PATHWORDBREAKPROC);

  /*
  _headerComboBox.SetUserDataLongPtr(LONG_PTR(&_headerComboBox));
  _headerComboBox._panel = this;
  _headerComboBox._origWindowProc =
      (WNDPROC)_headerComboBox.SetLongPtr(GWLP_WNDPROC,
      LONG_PTR(ComboBoxSubclassProc));
  */
  _comboBoxEdit.Attach(_headerComboBox.GetEditControl());

  // _comboBoxEdit.SendMessage(CCM_SETUNICODEFORMAT, (WPARAM)(BOOL)TRUE, 0);

  _comboBoxEdit.SetUserDataLongPtr(LONG_PTR(&_comboBoxEdit));
  _comboBoxEdit._panel = this;
   #ifndef _UNICODE
   if (g_IsNT)
     _comboBoxEdit._origWindowProc =
      (WNDPROC)_comboBoxEdit.SetLongPtrW(GWLP_WNDPROC, LONG_PTR(ComboBoxEditSubclassProc));
   else
   #endif
     _comboBoxEdit._origWindowProc =
      (WNDPROC)_comboBoxEdit.SetLongPtr(GWLP_WNDPROC, LONG_PTR(ComboBoxEditSubclassProc));

  // **************** NanaZip Modification Start ****************
  // Keep whitespace inside the edit rather than leaving an unpainted strip
  // between the edit window and the custom dropdown square.
  ::SendMessageW(_comboBoxEdit, EM_SETMARGINS, EC_RIGHTMARGIN,
      MAKELPARAM(0, NXZipNative::Scale(_comboBoxEdit, 6)));
  // **************** NanaZip Modification End ****************

  #endif

  // **************** NanaZip Modification Start ****************
  _statusBar.Create(WS_CHILD | WS_VISIBLE | CCS_NODIVIDER, L"Status", (*this), _statusBarID);
  ::SetWindowSubclass(_statusBar, NXZipNative::StatusBarProcedure, 0x585A5342, 0);
  // **************** NanaZip Modification End ****************
  // _statusBar2.Create(WS_CHILD | WS_VISIBLE, L"Status", (*this), _statusBarID + 1);

  // **************** NanaZip Modification Start ****************
  {
    const int edge = -1;
    _statusBar.SetParts(1, &edge);
  }
  // **************** NanaZip Modification End ****************
  // _statusBar2.SetParts(5, sizes);

  /*
  RECT rect;
  GetClientRect(&rect);
  OnSize(0, RECT_SIZE_X(rect), RECT_SIZE_Y(rect));
  */

  SetTimer(kTimerID, kTimerElapse);

  // InitListCtrl();
  RefreshListCtrl();

  return true;
}

void CPanel::OnDestroy()
{
  SaveListViewInfo();
  CWindow2::OnDestroy();
}

// **************** NanaZip Modification Start ****************
// Retain the existing entry point, but distribute width across all columns.
void CPanel::AutoFitLastColumn()
{
  if (_columnSizingBusy || !_columnSizingReady || _columnWidthDragging ||
      !_listView || !::IsWindow(_listView) ||
      (::GetWindowLongPtrW(_listView, GWL_STYLE) & LVS_TYPEMASK) != LVS_REPORT)
    return;
  const size_t count = _visibleColumns.Size();
  if (!count) return;
  RECT rect;
  _listView.GetClientRect(&rect);
  const int available = RECT_SIZE_X(rect);
  if (available <= 0) return;
  _columnSizingBusy = true;
  struct CReset { bool &Value; ~CReset() { Value = false; } } reset = { _columnSizingBusy };
  const UINT dpi = NanaZipDialogLayout::DpiForWindow(_listView);
  const int padding = ::MulDiv(28, dpi, 96);
  HDC dc = ::GetDC(_listView);
  if (!dc) return;
  const HFONT font = (HFONT)::SendMessageW(_listView, WM_GETFONT, 0, 0);
  const HGDIOBJ previous = font ? ::SelectObject(dc, font) : nullptr;
  struct CReleaseDc
  {
    HWND Window; HDC Dc; HGDIOBJ Previous;
    ~CReleaseDc() { if (Previous) ::SelectObject(Dc, Previous); ::ReleaseDC(Window, Dc); }
  } release = { _listView, dc, previous };
  std::vector<int> minima(count), widths(count, 0);
  const bool measure = _columnWidthWeights.size() != count;
  if (measure) _columnWidthWeights.assign(count, 1);
  const int rows = _listView.GetItemCount();
  const int samples = MyMin(rows, 128);
  for (size_t column = 0; column < count; ++column)
  {
    SIZE extent = {};
    const CPropColumn &property = _visibleColumns[(unsigned)column];
    ::GetTextExtentPoint32W(dc, property.Name, (int)property.Name.Len(), &extent);
    minima[column] = MyMax((int)extent.cx + padding,
        ::MulDiv(property.ID == kpidName ? 96 : 48, dpi, 96));
    if (!measure) continue;
    if (_manualColumnSizing && property.Width > 0)
      _columnWidthWeights[column] = property.Width;
    else
    {
      std::vector<int> measured;
      for (int sample = 0; sample < samples; ++sample)
      {
        const int row = samples > 1 ? (int)((UInt64)sample * (rows - 1) / (samples - 1)) : 0;
        wchar_t text[1024] = {};
        LVITEMW item = {};
        item.iSubItem = (int)column;
        item.pszText = text;
        item.cchTextMax = ARRAY_SIZE(text);
        const int length = (int)::SendMessageW(_listView, LVM_GETITEMTEXTW, row, (LPARAM)&item);
        ::GetTextExtentPoint32W(dc, text, length, &extent);
        measured.push_back((int)extent.cx + padding);
      }
      std::sort(measured.begin(), measured.end());
      // A few unusually long entries should not consume the whole viewport.
      const int content = measured.empty() ? minima[column] : measured[(measured.size() - 1) * 9 / 10];
      _columnWidthWeights[column] = MyMax(minima[column], MyMin(content, ::MulDiv(480, dpi, 96)));
    }
  }
  Int64 minimumTotal = 0, weightTotal = 0;
  for (size_t i = 0; i < count; ++i)
  {
    minimumTotal += minima[i];
    weightTotal += _columnWidthWeights[i];
  }
  if (minimumTotal >= available)
    widths = minima; // Keep readable headers; scroll when the minima cannot fit.
  else
  {
    Int64 remaining = available;
    std::vector<bool> fixed(count, false);
    for (;;)
    {
      bool changed = false;
      for (size_t i = 0; i < count; ++i)
        if (!fixed[i] && remaining * _columnWidthWeights[i] < (Int64)minima[i] * weightTotal)
        {
          widths[i] = minima[i];
          fixed[i] = true;
          remaining -= minima[i];
          weightTotal -= _columnWidthWeights[i];
          changed = true;
        }
      if (!changed) break;
    }
    Int64 assigned = available - remaining;
    for (size_t i = 0; i < count; ++i)
      if (!fixed[i])
      {
        widths[i] = (int)(remaining * _columnWidthWeights[i] / weightTotal);
        assigned += widths[i];
      }
    // Distribute integer rounding, never the entire free area, to later columns.
    for (size_t i = 0; assigned < available && i < count; ++i)
      if (!fixed[i]) { ++widths[i]; ++assigned; }
  }
  for (size_t i = 0; i < count; ++i)
    if (_listView.GetColumnWidth((int)i) != widths[i])
      _listView.SetColumnWidth((int)i, widths[i]);
}

void CPanel::OnColumnWidthNotify(const NMHDR *header)
{
  if (_columnSizingBusy || !_columnSizingReady) return;
  const UINT code = header->code;
  if (code == (UINT)HDN_BEGINTRACKW || code == (UINT)HDN_BEGINTRACKA)
    _columnWidthDragging = true;
  else if (code == (UINT)HDN_ENDTRACKW || code == (UINT)HDN_ENDTRACKA)
  {
    _columnWidthDragging = false;
    _manualColumnSizing = true;
    _columnWidthWeights.clear();
    FOR_VECTOR (i, _visibleColumns)
      _columnWidthWeights.push_back(MyMax(1, _listView.GetColumnWidth((int)i)));
    // ENDTRACK can precede the header's own final-width update (no full drag).
    const NMHEADER *change = reinterpret_cast<const NMHEADER *>(header);
    if (change->iItem >= 0 && (size_t)change->iItem < _columnWidthWeights.size() &&
        change->pitem && (change->pitem->mask & HDI_WIDTH))
      _columnWidthWeights[change->iItem] = MyMax(1, change->pitem->cxy);
    ::PostMessageW(*this, kFitColumnWidthsMessage, 0, 0);
  }
}
// **************** NanaZip Modification End ****************

void CPanel::ChangeWindowSize(int xSize, int ySize)
{
  if ((HWND)*this == 0)
    return;
  // **************** NanaZip Modification Start ****************
  const int kHeaderSize = NXZipNative::Scale(*this, 48);
  // **************** NanaZip Modification End ****************
  int kStatusBarSize;
  // int kStatusBar2Size;
  RECT rect;
  _statusBar.GetWindowRect(&rect);
  kStatusBarSize = RECT_SIZE_Y(rect);

  // _statusBar2.GetWindowRect(&rect);
  // kStatusBar2Size = RECT_SIZE_Y(rect);

  int yListViewSize = MyMax(ySize - kHeaderSize - kStatusBarSize, 0);
  // **************** NanaZip Modification Start ****************
  const int margin = NXZipNative::Scale(*this, 8);
  const int top = NXZipNative::Scale(*this, 8);
  const int side = NXZipNative::Scale(*this, 32);
  const int pathX = margin + side + margin;
  // Native toolbar padding must not offset the single square button.
  ::SendMessageW(_headerToolBar, TB_SETPADDING, 0, 0);
  ::SendMessageW(_headerToolBar, TB_SETBUTTONSIZE, 0, MAKELPARAM(side, side));
  _headerToolBar.Move(margin, top, side, side);
  #ifndef UNDER_CE
  HWND combo = (HWND)::SendMessageW(_headerComboBox, CBEM_GETCOMBOCONTROL, 0, 0);
  if (combo)
  {
    RECT closed;
    ::GetWindowRect(combo, &closed);
    const int itemHeight = (int)::SendMessageW(combo, CB_GETITEMHEIGHT, (WPARAM)-1, 0);
    if (itemHeight > 0 && closed.bottom - closed.top != side)
      ::SendMessageW(combo, CB_SETITEMHEIGHT, (WPARAM)-1,
          itemHeight + side - (closed.bottom - closed.top));
  }
  #endif
  _headerComboBox.Move(pathX, top, MyMax(xSize - pathX - margin, 0),
      NXZipNative::Scale(*this, 520));
  // ComboBoxEx determines its closed height from the font and selection field.
  // Centre that measured height on the adjacent 32-DIP card.
  _headerComboBox.GetWindowRect(&rect);
  ::SetWindowPos(_headerComboBox, NULL, pathX,
      top + (side - RECT_SIZE_Y(rect)) / 2, 0, 0,
      SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
  // **************** NanaZip Modification End ****************
  _listView.Move(0, kHeaderSize, xSize, yListViewSize);
  AutoFitLastColumn();
  _statusBar.Move(0, kHeaderSize + yListViewSize, xSize, kStatusBarSize);
  // **************** NanaZip Modification Start ****************
  ResizeStatusBarParts();
  // **************** NanaZip Modification End ****************
  // _statusBar2.MoveWindow(0, kHeaderSize + yListViewSize + kStatusBarSize, xSize, kStatusBar2Size);
  // _statusBar.MoveWindow(0, 100, xSize, kStatusBarSize);
  // _statusBar2.MoveWindow(0, 200, xSize, kStatusBar2Size);
}

bool CPanel::OnSize(WPARAM /* wParam */, int xSize, int ySize)
{
  if ((HWND)*this == 0)
    return true;
  ChangeWindowSize(xSize, ySize);
  return true;
}

/*
UInt32 g_OnNotify = 0;
UInt32 g_LVIF_TEXT = 0;
UInt32 g_Time = 0;

void Print_OnNotify(const char *name)
{
  char s[256];
  DWORD tim = GetTickCount();
  sprintf(s,
      "Time = %7u ms, Notify = %9u, TEXT = %9u, %s",
      tim - g_Time,
      g_OnNotify,
      g_LVIF_TEXT,
      name);
  g_Time = tim;
  OutputDebugStringA(s);
  g_OnNotify = 0;
  g_LVIF_TEXT = 0;
}
*/

bool CPanel::OnNotify(UINT /* controlID */, LPNMHDR header, LRESULT &result)
{
  /*
  g_OnNotify++;

  if (header->hwndFrom == _listView)
  {
    if (header->code == LVN_GETDISPINFOW)
    {
      LV_DISPINFOW *dispInfo = (LV_DISPINFOW *)header;
        if ((dispInfo->item.mask & LVIF_TEXT))
          g_LVIF_TEXT++;
    }
  }
  */

  if (!_processNotify)
    return false;

  // **************** NanaZip Modification Start ****************
  if (header->hwndFrom == _headerToolBar && header->code == NM_CUSTOMDRAW)
  {
    result = NXZipNative::DrawToolbar((LPNMCUSTOMDRAW)header, true, false);
    return true;
  }
  // **************** NanaZip Modification End ****************
  if (header->hwndFrom == _headerComboBox)
    return OnNotifyComboBox(header, result);
  else if (header->hwndFrom == _listView)
    return OnNotifyList(header, result);
  else if (::GetParent(header->hwndFrom) == _listView)
  {
    // NMHDR:code is UINT
    // NM_RCLICK is unsigned in windows sdk
    // NM_RCLICK is int      in MinGW
    if (header->code == (UINT)NM_RCLICK)
      return OnRightClick((MY_NMLISTVIEW_NMITEMACTIVATE *)header, result);
    // **************** NanaZip Modification Start ****************
    OnColumnWidthNotify(header);
    // **************** NanaZip Modification End ****************
  }
  return false;
}

bool CPanel::OnCommand(int code, int itemID, LPARAM lParam, LRESULT &result)
{
  if (itemID == kParentFolderID)
  {
    OpenParentFolder();
    result = 0;
    return true;
  }
  /*
  if (itemID == kCreateFolderID)
  {
    CreateFolder();
    result = 0;
    return true;
  }
  */
  if (itemID == _comboBoxID)
  {
    if (OnComboBoxCommand(code, lParam, result))
      return true;
  }
  return CWindow2::OnCommand(code, itemID, lParam, result);
}



/*
void CPanel::MessageBox_Info(LPCWSTR message, LPCWSTR caption) const
  { ::MessageBoxW((HWND)*this, message, caption, MB_OK); }
void CPanel::MessageBox_Warning(LPCWSTR message) const
  { ::MessageBoxW((HWND)*this, message, L"xZip", MB_OK | MB_ICONWARNING); }
*/

void CPanel::MessageBox_Error_Caption(LPCWSTR message, LPCWSTR caption) const
  { ::MessageBoxW((HWND)*this, message, caption, MB_OK | MB_ICONSTOP); }

void CPanel::MessageBox_Error(LPCWSTR message) const
  { MessageBox_Error_Caption(message, L"xZip"); }

static UString ErrorHResult_To_Message(HRESULT errorCode)
{
  if (errorCode == 0)
    errorCode = E_FAIL;
  return HResultToMessage(errorCode);
}

void CPanel::MessageBox_Error_HRESULT_Caption(HRESULT errorCode, LPCWSTR caption) const
{
  MessageBox_Error_Caption(ErrorHResult_To_Message(errorCode), caption);
}

void CPanel::MessageBox_Error_HRESULT(HRESULT errorCode) const
  { MessageBox_Error_HRESULT_Caption(errorCode, L"xZip"); }

void CPanel::MessageBox_Error_2Lines_Message_HRESULT(LPCWSTR message, HRESULT errorCode) const
{
  UString m = message;
  m.Add_LF();
  m += ErrorHResult_To_Message(errorCode);
  MessageBox_Error(m);
}

void CPanel::MessageBox_LastError(LPCWSTR caption) const
  { MessageBox_Error_HRESULT_Caption(::GetLastError(), caption); }

void CPanel::MessageBox_LastError() const
  { MessageBox_LastError(L"xZip"); }

void CPanel::MessageBox_Error_LangID(UINT resourceID) const
  { MessageBox_Error(LangString(resourceID)); }

void CPanel::MessageBox_Error_UnsupportOperation() const
  { MessageBox_Error_LangID(IDS_OPERATION_IS_NOT_SUPPORTED); }




void CPanel::SetFocusToList()
{
  _listView.SetFocus();
  // SetCurrentPathText();
}

void CPanel::SetFocusToLastRememberedItem()
{
  if (_lastFocusedIsList)
    SetFocusToList();
  else
    _headerComboBox.SetFocus();
}

UString CPanel::GetFolderTypeID() const
{
  {
    NCOM::CPropVariant prop;
    if (_folder->GetFolderProperty(kpidType, &prop) == S_OK)
      if (prop.vt == VT_BSTR)
        return (const wchar_t *)prop.bstrVal;
  }
  return UString();
}

bool CPanel::IsFolderTypeEqTo(const char *s) const
{
  return StringsAreEqual_Ascii(GetFolderTypeID(), s);
}

bool CPanel::IsRootFolder() const { return IsFolderTypeEqTo("RootFolder"); }
bool CPanel::IsFSFolder() const { return IsFolderTypeEqTo("FSFolder"); }
bool CPanel::IsFSDrivesFolder() const { return IsFolderTypeEqTo("FSDrives"); }
bool CPanel::IsAltStreamsFolder() const { return IsFolderTypeEqTo("AltStreamsFolder"); }
bool CPanel::IsArcFolder() const
{
  return GetFolderTypeID().IsPrefixedBy_Ascii_NoCase("NanaZip");
}

bool CPanel::IsHashFolder() const
{
  if (_folder)
  {
    NCOM::CPropVariant prop;
    if (_folder->GetFolderProperty(kpidIsHash, &prop) == S_OK)
      if (prop.vt == VT_BOOL)
        return VARIANT_BOOLToBool(prop.boolVal);
  }
  return false;
}

UString CPanel::GetFsPath() const
{
  if (IsFSDrivesFolder() && !IsDeviceDrivesPrefix() && !IsSuperDrivesPrefix())
    return UString();
  return _currentFolderPrefix;
}

UString CPanel::GetDriveOrNetworkPrefix() const
{
  if (!IsFSFolder())
    return UString();
  UString drive = GetFsPath();
  drive.DeleteFrom(NFile::NName::GetRootPrefixSize(drive));
  return drive;
}

void CPanel::SetListViewMode(UInt32 index)
{
  if (index >= 4)
    return;
  _ListViewMode = index;
  DWORD oldStyle = (DWORD)_listView.GetStyle();
  DWORD newStyle = kStyles[index];

  // DWORD tickCount1 = GetTickCount();
  if ((oldStyle & LVS_TYPEMASK) != newStyle)
    _listView.SetStyle((oldStyle & ~LVS_TYPEMASK) | newStyle);
  // RefreshListCtrlSaveFocused();
  /*
  DWORD tickCount2 = GetTickCount();
  char s[256];
  sprintf(s, "SetStyle = %5d",
      tickCount2 - tickCount1
      );
  OutputDebugStringA(s);
  */

}

void CPanel::ChangeFlatMode()
{
  _flatMode = !_flatMode;
  if (_parentFolders.Size() > 0)
    _flatModeForArc = _flatMode;
  else
    _flatModeForDisk = _flatMode;
  RefreshListCtrl_SaveFocused();
}

/*
void CPanel::Change_ShowNtfsStrems_Mode()
{
  _showNtfsStrems_Mode = !_showNtfsStrems_Mode;
  if (_parentFolders.Size() > 0)
    _showNtfsStrems_ModeForArc = _showNtfsStrems_Mode;
  else
    _showNtfsStrems_ModeForDisk = _showNtfsStrems_Mode;
  RefreshListCtrlSaveFocused();
}
*/

void CPanel::Post_Refresh_StatusBar()
{
  if (_processStatusBar)
    PostMsg(kRefresh_StatusBar);
}

// **************** NanaZip Modification Start ****************
void CPanel::AddToExistingArchive()
{
    if (!DoesItSupportOperations() || _parentFolders.Size() != 1)
    {
        MessageBox_Error_UnsupportOperation();
        return;
    }

    CFolderLink &Link = _parentFolders.Back();
    const UString &ArchivePath = Link.VirtualPath;

    // MyBrowseForFile doesn't have multiselect, so use IFileOpenDialog directly
    CMyComPtr<IFileOpenDialog> FileDialog;
    if (FAILED(::CoCreateInstance(
        CLSID_FileOpenDialog,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&FileDialog))))
    {
        return;
    }

    FILEOPENDIALOGOPTIONS DialogOptions;
    if (FAILED(FileDialog->GetOptions(&DialogOptions)))
    {
        return;
    }
    DialogOptions |= FOS_ALLOWMULTISELECT | FOS_FORCEFILESYSTEM;
    if (FAILED(FileDialog->SetOptions(DialogOptions)))
    {
        return;
    }
    {
        CMyComPtr<IShellItem> DefaultFolder;
        if (SUCCEEDED(::SHCreateItemFromParsingName(
            ArchivePath,
            nullptr,
            IID_PPV_ARGS(&DefaultFolder))))
        {
            FileDialog->SetDefaultFolder(DefaultFolder);
        }
    }

    CMyComPtr<IShellItemArray> Items;
    if (FAILED(FileDialog->Show(GetParent())) ||
        FAILED(FileDialog->GetResults(&Items)))
    {
        return;
    }

    UStringVector SelectedPaths;
    DWORD Count;
    if (FAILED(Items->GetCount(&Count)))
    {
        return;
    }
    for (DWORD i = 0; i < Count; ++i)
    {
        CMyComPtr<IShellItem> Item;
        if (SUCCEEDED(Items->GetItemAt(
            i,
            &Item)))
        {
            LPWSTR DisplayName = nullptr;
            if (SUCCEEDED(Item->GetDisplayName(
                SIGDN_FILESYSPATH,
                &DisplayName)))
            {
                SelectedPaths.Add(UString(DisplayName));
                ::CoTaskMemFree(DisplayName);
            }
        }
    }

    if (SelectedPaths.Size() == 0)
    {
        return;
    }
    // we can't use CompressFiles here, since that uses NanaZipG which doesn't
    // support adding files to an archive subdirectory, and there's no way to
    // just use the dialog from within FM without actually committing files
    CopyFromAsk(SelectedPaths);
}
// **************** NanaZip Modification End ****************

void CPanel::AddToArchive()
{
  CRecordVector<UInt32> indices;
  GetOperatedItemIndices(indices);
  if (!Is_IO_FS_Folder())
  {
    // **************** NanaZip Modification Start ****************
    // MessageBox_Error_UnsupportOperation();
    if (IsArcFolder())
    {
        AddToExistingArchive();
    }
    else
    {
        MessageBox_Error_UnsupportOperation();
    }
    // **************** NanaZip Modification End ****************
    return;
  }
  if (indices.Size() == 0)
  {
    MessageBox_Error_LangID(IDS_SELECT_FILES);
    return;
  }
  UStringVector names;

  const UString curPrefix = GetFsPath();
  UString destCurDirPrefix = curPrefix;
  if (IsFSDrivesFolder())
    destCurDirPrefix = ROOT_FS_FOLDER;

  FOR_VECTOR (i, indices)
    names.Add(curPrefix + GetItemRelPath2(indices[i]));

  const UString arcName = CreateArchiveName(names);

  HRESULT res = CompressFiles(destCurDirPrefix, arcName, L"",
      true, // addExtension
      names, false, true, false);
  if (res != S_OK)
  {
    if (destCurDirPrefix.Len() >= MAX_PATH)
      MessageBox_Error_LangID(IDS_MESSAGE_UNSUPPORTED_OPERATION_FOR_LONG_PATH_FOLDER);
  }
  // KillSelection();
}

// function from ContextMenu.cpp
UString GetSubFolderNameForExtract(const UString &arcPath);

static UString GetSubFolderNameForExtract2(const UString &arcPath)
{
  int slashPos = arcPath.ReverseFind_PathSepar();
  UString s;
  UString name = arcPath;
  if (slashPos >= 0)
  {
    s = arcPath.Left((unsigned)(slashPos + 1));
    name = arcPath.Ptr((unsigned)(slashPos + 1));
  }
  s += GetSubFolderNameForExtract(name);
  return s;
}

void CPanel::GetFilePaths(const CRecordVector<UInt32> &indices, UStringVector &paths, bool allowFolders)
{
  const UString prefix = GetFsPath();
  FOR_VECTOR (i, indices)
  {
    int index = indices[i];
    if (!allowFolders && IsItem_Folder(index))
    {
      paths.Clear();
      break;
    }
    paths.Add(prefix + GetItemRelPath2(index));
  }
  if (paths.Size() == 0)
  {
    MessageBox_Error_LangID(IDS_SELECT_FILES);
    return;
  }
}

void CPanel::ExtractArchives()
{
  if (_parentFolders.Size() > 0)
  {
    ExtractFromArchive();
    return;
  }
  CRecordVector<UInt32> indices;
  GetOperatedItemIndices(indices);
  UStringVector paths;
  GetFilePaths(indices, paths);
  if (paths.IsEmpty())
    return;

  UString outFolder = GetFsPath();
  if (indices.Size() == 1)
    outFolder += GetSubFolderNameForExtract2(GetItemRelPath(indices[0]));
  else
    outFolder += '*';
  outFolder.Add_PathSepar();

  CContextMenuInfo ci;
  ci.Load();

  ::ExtractArchives(paths, outFolder
      , true // showDialog
      , false // elimDup
      , ci.WriteZone
      );
}

void CPanel::ExtractFromArchive()
{
  if (_parentFolders.Size() > 1) {
    _panelCallback->OnCopy(false, false);
    return;
  }

  CRecordVector<UInt32> indices;
  GetOperatedItemIndices(indices);
  if (indices.Size() > 0) {
    _panelCallback->OnCopy(false, false);
    return;
  }

  UString path = GetFsPath();
  if (IsPathSepar(path.Back()))
      path.DeleteBack();
  if (path != _parentFolders[0].VirtualPath) {
    _panelCallback->OnCopy(false, false);
    return;
  }
  UStringVector paths;
  paths.Add(path);
  UString outFolder = GetSubFolderNameForExtract2(path);

  CContextMenuInfo ci;
  ci.Load();

  ::ExtractArchives(paths, outFolder
      , true // showDialog
      , false // elimDup
      , ci.WriteZone
      );
}

/*
static void AddValuePair(UINT resourceID, UInt64 value, UString &s)
{
  AddLangString(s, resourceID);
  char sz[32];
  s += ": ";
  ConvertUInt64ToString(value, sz);
  s += sz;
  s.Add_LF();
}

// now we don't need CThreadTest, since now we call CopyTo for "test command

class CThreadTest: public CProgressThreadVirt
{
  HRESULT ProcessVirt();
public:
  CRecordVector<UInt32> Indices;
  CExtractCallbackImp *ExtractCallbackSpec;
  CMyComPtr<IFolderArchiveExtractCallback> ExtractCallback;
  CMyComPtr<IArchiveFolder> ArchiveFolder;
};

HRESULT CThreadTest::ProcessVirt()
{
  RINOK(ArchiveFolder->Extract(&Indices[0], Indices.Size(),
      true, // includeAltStreams
      false, // replaceAltStreamColon
      NExtract::NPathMode::kFullPathnames,
      NExtract::NOverwriteMode::kAskBefore,
      NULL, // path
      BoolToInt(true), // testMode
      ExtractCallback));
  if (ExtractCallbackSpec->IsOK())
  {
    UString s;
    AddValuePair(IDS_PROP_FOLDERS, ExtractCallbackSpec->NumFolders, s);
    AddValuePair(IDS_PROP_FILES, ExtractCallbackSpec->NumFiles, s);
    // AddValuePair(IDS_PROP_SIZE, ExtractCallbackSpec->UnpackSize, s);
    // AddSizePair(IDS_COMPRESSED_COLON, Stat.PackSize, s);
    s.Add_LF();
    // Successful statistics do not need an extra no-error message.
    FinalMessage.OkMessage.Message = s;
  }
  return S_OK;
}

static void AddSizePair(UInt32 langID, UInt64 value, UString &s)
{
  char sz[32];
  AddLangString(s, langID);
  s += L' ';
  ConvertUInt64ToString(value, sz);
  s += sz;
  ConvertUInt64ToString(value >> 20, sz);
  s += " (";
  s += sz;
  s += " MB)";
  s.Add_LF();
}
*/

void CPanel::TestArchives()
{
  CRecordVector<UInt32> indices;
  GetOperatedIndicesSmart(indices);
  CMyComPtr<IArchiveFolder> archiveFolder;
  _folder.QueryInterface(IID_IArchiveFolder, &archiveFolder);
  if (archiveFolder)
  {
    CCopyToOptions options;
    options.streamMode = true;
    options.showErrorMessages = true;
    options.testMode = true;

    UStringVector messages;
    HRESULT res = CopyTo(options, indices, &messages);
    if (res != S_OK)
    {
      if (res != E_ABORT)
        MessageBox_Error_HRESULT(res);
    }
    return;

    /*
    {
    CThreadTest extracter;

    extracter.ArchiveFolder = archiveFolder;
    extracter.ExtractCallbackSpec = new CExtractCallbackImp;
    extracter.ExtractCallback = extracter.ExtractCallbackSpec;
    extracter.ExtractCallbackSpec->ProgressDialog = &extracter.ProgressDialog;
    if (!_parentFolders.IsEmpty())
    {
      const CFolderLink &fl = _parentFolders.Back();
      extracter.ExtractCallbackSpec->PasswordIsDefined = fl.UsePassword;
      extracter.ExtractCallbackSpec->Password = fl.Password;
    }

    if (indices.IsEmpty())
      return;

    extracter.Indices = indices;

    UString title = LangString(IDS_PROGRESS_TESTING);

    extracter.ProgressDialog.CompressingMode = false;
    extracter.ProgressDialog.MainWindow = GetParent();
    extracter.ProgressDialog.MainTitle = "xZip"; // LangString(IDS_APP_TITLE);
    extracter.ProgressDialog.MainAddTitle = title + L' ';

    extracter.ExtractCallbackSpec->OverwriteMode = NExtract::NOverwriteMode::kAskBefore;
    extracter.ExtractCallbackSpec->Init();

    if (extracter.Create(title, GetParent()) != S_OK)
      return;

    }
    RefreshTitleAlways();
    return;
    */
  }

  if (!IsFSFolder())
  {
    MessageBox_Error_UnsupportOperation();
    return;
  }
  UStringVector paths;
  GetFilePaths(indices, paths, true);
  if (paths.IsEmpty())
    return;
  ::TestArchives(paths);
}
