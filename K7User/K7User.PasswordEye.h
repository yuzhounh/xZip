// **************** NanaZip Modification Start ****************
#pragma once
#include <Windows.h>
#include <CommCtrl.h>
#include <gdiplus.h>
#include "K7User.DialogTextLayout.h"
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdiplus.lib")

namespace NanaZipPasswordEye
{
static const int kPasswordEyeButtonId = 0x4E5F;

inline void DrawEyeInRect(HDC Dc, const RECT &Rc, bool Slashed, UINT Dpi = 96)
{
  struct Runtime
  {
    ULONG_PTR Token = 0;
    Runtime() { Gdiplus::GdiplusStartupInput input; Gdiplus::GdiplusStartup(&Token, &input, nullptr); }
    ~Runtime() { if (Token) Gdiplus::GdiplusShutdown(Token); }
  };
  static Runtime runtime;
  if (!runtime.Token) return;
  using namespace Gdiplus;
  const REAL width = (REAL)(Rc.right - Rc.left);
  const REAL height = (REAL)(Rc.bottom - Rc.top);
  const REAL available = width < height ? width : height;
  const REAL desired = (REAL)::MulDiv(14, Dpi, 96);
  const REAL size = desired < available ? desired : available;
  if (size <= 0) return;
  const COLORREF background = ::GetBkColor(Dc);
  const bool dark = GetRValue(background) + GetGValue(background) + GetBValue(background) < 384;
  const Color ink = dark ? Color(255, 218, 218, 218) : Color(255, 75, 75, 75);
  Graphics graphics(Dc);
  graphics.SetSmoothingMode(SmoothingModeAntiAlias);
  graphics.TranslateTransform((REAL)Rc.left + (width - size) / 2,
      (REAL)Rc.top + (height - size) / 2);
  graphics.ScaleTransform(size / 24.0f, size / 24.0f);
  Pen pen(ink, 1.8f);
  pen.SetStartCap(LineCapRound);
  pen.SetEndCap(LineCapRound);
  pen.SetLineJoin(LineJoinRound);
  GraphicsPath outline;
  outline.AddBezier(2.0f, 12.0f, 4.4f, 7.5f, 8.0f, 5.0f, 12.0f, 5.0f);
  outline.AddBezier(12.0f, 5.0f, 16.0f, 5.0f, 19.6f, 7.5f, 22.0f, 12.0f);
  outline.AddBezier(22.0f, 12.0f, 19.6f, 16.5f, 16.0f, 19.0f, 12.0f, 19.0f);
  outline.AddBezier(12.0f, 19.0f, 8.0f, 19.0f, 4.4f, 16.5f, 2.0f, 12.0f);
  outline.CloseFigure();
  graphics.DrawPath(&pen, &outline);
  graphics.DrawEllipse(&pen, 8.5f, 8.5f, 7.0f, 7.0f);
  if (Slashed)
  {
    // A wider background-coloured stroke creates separation at intersections.
    Pen clearing(Color(255, GetRValue(background), GetGValue(background), GetBValue(background)), 5.0f);
    clearing.SetStartCap(LineCapRound);
    clearing.SetEndCap(LineCapRound);
    graphics.DrawLine(&clearing, 3.0f, 3.0f, 21.0f, 21.0f);
    graphics.DrawLine(&pen, 3.0f, 3.0f, 21.0f, 21.0f);
  }
}

inline RECT EyeRect(HWND Edit)
{
  RECT client;
  ::GetClientRect(Edit, &client);
  const UINT dpi = NanaZipDialogLayout::DpiForWindow(Edit);
  const int inset = ::MulDiv(2, dpi, 96);
  const int slot = ::MulDiv(24, dpi, 96);
  RECT eye = client;
  eye.right -= inset;
  eye.left = eye.right - slot;
  if (eye.left < client.left) eye.left = client.left;
  return eye;
}

inline void UpdateMargins(HWND Edit)
{
  RECT client;
  ::GetClientRect(Edit, &client);
  const RECT eye = EyeRect(Edit);
  ::SendMessageW(Edit, EM_SETMARGINS, EC_RIGHTMARGIN,
      MAKELPARAM(0, client.right - eye.left +
          ::MulDiv(2, NanaZipDialogLayout::DpiForWindow(Edit), 96)));
}

inline bool IsSlashed(HWND Edit, int CheckBoxId)
{
  HWND Dialog = ::GetParent(Edit);
  if (!Dialog)
    return false;
  HWND Cb = ::GetDlgItem(Dialog, CheckBoxId);
  return Cb && ::SendMessageW(Cb, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

inline HWND EyeButton(HWND Edit)
{
  return reinterpret_cast<HWND>(::GetPropW(Edit, L"xZip.PasswordEye"));
}

inline void UpdateButton(HWND Edit, int CheckBoxId)
{
  HWND button = EyeButton(Edit);
  if (!button) return;
  RECT eye = EyeRect(Edit);
  ::MapWindowPoints(Edit, ::GetParent(Edit), reinterpret_cast<POINT *>(&eye), 2);
  // Keep the native tab stop immediately after the edit. The existing edit
  // painter renders its face, so the approved inline appearance stays intact.
  ::SetWindowPos(button, Edit, eye.left, eye.top, eye.right - eye.left,
      eye.bottom - eye.top, SWP_NOACTIVATE);
  ::EnableWindow(button, ::IsWindowEnabled(Edit));
  ::ShowWindow(button, (::GetWindowLongPtrW(Edit, GWL_STYLE) & WS_VISIBLE) ? SW_SHOWNA : SW_HIDE);
  wchar_t caption[128] = {};
  ::GetWindowTextW(::GetDlgItem(::GetParent(Edit), CheckBoxId), caption, 128);
  const bool chinese = NanaZipDialogLayout::HasChineseText(caption);
  ::SetWindowTextW(button, IsSlashed(Edit, CheckBoxId) ?
      (chinese ? L"隐藏密码" : L"Hide password") :
      (chinese ? L"显示密码" : L"Show password"));
  ::InvalidateRect(Edit, nullptr, FALSE);
}

inline LRESULT CALLBACK ButtonProcedure(HWND Button, UINT Message, WPARAM WParam,
    LPARAM LParam, UINT_PTR Id, DWORD_PTR EditHandle)
{
  HWND edit = reinterpret_cast<HWND>(EditHandle);
  if (Message == WM_PAINT)
  {
    // The edit paints the eye and focus rectangle over this native tab stop.
    PAINTSTRUCT paint;
    ::BeginPaint(Button, &paint);
    ::EndPaint(Button, &paint);
    return 0;
  }
  if (Message == WM_PRINTCLIENT || Message == WM_ERASEBKGND) return 1;
  if (Message == WM_GETDLGCODE)
  {
    const MSG *key = reinterpret_cast<const MSG *>(LParam);
    if (key && key->wParam == VK_RETURN) return DLGC_WANTMESSAGE;
  }
  if (Message == WM_KEYDOWN && WParam == VK_RETURN)
  {
    if (!(LParam & (1L << 30))) ::SendMessageW(Button, BM_CLICK, 0, 0);
    return 0;
  }
  if (Message == WM_CHAR && WParam == VK_RETURN) return 0;
  if (Message == WM_NCDESTROY)
  {
    if (EyeButton(edit) == Button) ::RemovePropW(edit, L"xZip.PasswordEye");
    ::RemoveWindowSubclass(Button, ButtonProcedure, Id);
  }
  const LRESULT result = ::DefSubclassProc(Button, Message, WParam, LParam);
  if (Message == WM_SETFOCUS || Message == WM_KILLFOCUS || Message == BM_SETSTATE ||
      Message == WM_UPDATEUISTATE)
    ::InvalidateRect(edit, nullptr, FALSE);
  return result;
}

inline LRESULT CALLBACK Procedure(HWND Wnd, UINT Msg, WPARAM WParam, LPARAM LParam,
    UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
{
  const int CheckBoxId = static_cast<int>(dwRefData);
  switch (Msg)
  {
    case WM_PAINT:
    case WM_PRINTCLIENT:
    {
      LRESULT Res = ::DefSubclassProc(Wnd, Msg, WParam, LParam);
      const RECT EyeRc = EyeRect(Wnd);
      HDC Dc = Msg == WM_PRINTCLIENT ? (HDC)WParam : ::GetDC(Wnd);
      const int saved = ::SaveDC(Dc);
      HBRUSH brush = (HBRUSH)::SendMessageW(::GetParent(Wnd), WM_CTLCOLOREDIT,
          reinterpret_cast<WPARAM>(Dc), reinterpret_cast<LPARAM>(Wnd));
      if (!brush) brush = ::GetSysColorBrush(COLOR_WINDOW);
      ::FillRect(Dc, &EyeRc, brush);
      DrawEyeInRect(Dc, EyeRc, IsSlashed(Wnd, CheckBoxId), NanaZipDialogLayout::DpiForWindow(Wnd));
      if (::GetFocus() == EyeButton(Wnd) &&
          !(::SendMessageW(EyeButton(Wnd), WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS))
      {
        RECT focus = EyeRc;
        const int inset = ::MulDiv(2, NanaZipDialogLayout::DpiForWindow(Wnd), 96);
        ::InflateRect(&focus, -inset, -inset);
        ::DrawFocusRect(Dc, &focus);
      }
      ::RestoreDC(Dc, saved);
      if (Msg != WM_PRINTCLIENT) ::ReleaseDC(Wnd, Dc);
      return Res;
    }
    case WM_SETCURSOR:
    {
      POINT pt;
      ::GetCursorPos(&pt);
      ::ScreenToClient(Wnd, &pt);
      const RECT eye = EyeRect(Wnd);
      if (pt.x >= eye.left)
      {
        ::SetCursor(::LoadCursor(NULL, IDC_ARROW));
        return TRUE;
      }
      break;
    }
    case WM_LBUTTONDOWN:
    {
      const RECT eye = EyeRect(Wnd);
      const int X = static_cast<int>(static_cast<short>(LOWORD(LParam)));
      if (X >= eye.left)
      {
        HWND Dialog = ::GetParent(Wnd);
        if (Dialog)
          ::SendMessageW(Dialog, WM_COMMAND,
              MAKEWPARAM(kPasswordEyeButtonId, BN_CLICKED),
              reinterpret_cast<LPARAM>(Wnd));
        return 0;
      }
      break;
    }
    case WM_NCDESTROY:
      if (HWND button = EyeButton(Wnd))
      {
        ::RemovePropW(Wnd, L"xZip.PasswordEye");
        ::DestroyWindow(button);
      }
      ::RemoveWindowSubclass(Wnd, Procedure, uIdSubclass);
      break;
    case WM_SIZE:
    case WM_SETFONT:
    case WM_WINDOWPOSCHANGED:
    case WM_ENABLE:
    case WM_SHOWWINDOW:
    case EM_SETPASSWORDCHAR:
    {
      const LRESULT result = ::DefSubclassProc(Wnd, Msg, WParam, LParam);
      UpdateMargins(Wnd);
      UpdateButton(Wnd, CheckBoxId);
      return result;
    }
  }
  return ::DefSubclassProc(Wnd, Msg, WParam, LParam);
}

inline void Install(HWND Edit, int CheckBoxId)
{
  if (Edit)
  {
    ::SetWindowSubclass(Edit, Procedure, 1, static_cast<DWORD_PTR>(CheckBoxId));
    if (!EyeButton(Edit))
    {
      HWND button = ::CreateWindowExW(0, L"Button", L"Show password",
          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
          0, 0, 0, 0, ::GetParent(Edit),
          reinterpret_cast<HMENU>(static_cast<INT_PTR>(kPasswordEyeButtonId)),
          ::GetModuleHandleW(nullptr), nullptr);
      if (button)
      {
        ::SetPropW(Edit, L"xZip.PasswordEye", button);
        ::SetPropW(button, L"xZip.InlineButton", reinterpret_cast<HANDLE>(1));
        ::SetWindowSubclass(button, ButtonProcedure, 1, reinterpret_cast<DWORD_PTR>(Edit));
        UpdateButton(Edit, CheckBoxId);
      }
    }
    UpdateMargins(Edit);
  }
}
}
// **************** NanaZip Modification End ****************
