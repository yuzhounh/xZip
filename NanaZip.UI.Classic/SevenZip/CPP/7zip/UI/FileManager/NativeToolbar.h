// **************** NanaZip Modification Start ****************
#ifndef XZIP_NATIVE_TOOLBAR_H
#define XZIP_NATIVE_TOOLBAR_H

#include <commctrl.h>
#include <gdiplus.h>
#include <vector>
#pragma comment(lib, "gdiplus.lib")

namespace NXZipNative
{
inline int Scale(HWND window, int value)
{
  UINT dpi = ::GetDpiForWindow(window);
  return ::MulDiv(value, dpi ? dpi : USER_DEFAULT_SCREEN_DPI,
      USER_DEFAULT_SCREEN_DPI);
}

struct CColors
{
  bool Dark;
  COLORREF Background, Face, Border, Hot, Pressed, Text;

  CColors(): Dark(false)
  {
    HKEY key;
    if (::RegOpenKeyExW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        0, KEY_READ, &key) == ERROR_SUCCESS)
    {
      DWORD light = 1, size = sizeof(light);
      if (::RegQueryValueExW(key, L"AppsUseLightTheme", NULL, NULL,
          (LPBYTE)&light, &size) == ERROR_SUCCESS)
        Dark = light == 0;
      ::RegCloseKey(key);
    }
    Background = Dark ? RGB(32, 32, 32) : RGB(243, 243, 243);
    Face = Dark ? RGB(45, 45, 45) : RGB(255, 255, 255);
    Border = Dark ? RGB(70, 70, 70) : RGB(210, 210, 210);
    Hot = Dark ? RGB(58, 58, 58) : RGB(232, 232, 232);
    Pressed = Dark ? RGB(68, 68, 68) : RGB(218, 218, 218);
    Text = Dark ? RGB(225, 225, 225) : RGB(36, 36, 36);
  }
};

inline void Fill(HDC dc, const RECT &rect, COLORREF color)
{
  HBRUSH brush = ::CreateSolidBrush(color);
  ::FillRect(dc, &rect, brush);
  ::DeleteObject(brush);
}

// Match the header surface while leaving the list's single-pixel frame visible.
inline LRESULT CALLBACK StatusBarProcedure(HWND window, UINT message,
    WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
  if (message == WM_NCDESTROY)
    ::RemoveWindowSubclass(window, StatusBarProcedure, id);
  if (message == WM_PAINT || message == WM_PRINTCLIENT || message == WM_ERASEBKGND)
  {
    HIGHCONTRASTW contrast = {};
    contrast.cbSize = sizeof(contrast);
    ::SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0);
    if (!(contrast.dwFlags & HCF_HIGHCONTRASTON))
    {
      PAINTSTRUCT paint = {};
      HDC dc = message == WM_PAINT ? ::BeginPaint(window, &paint) : (HDC)wParam;
      if (dc)
      {
        const int saved = ::SaveDC(dc);
        RECT bounds;
        ::GetClientRect(window, &bounds);
        const CColors colors;
        Fill(dc, bounds, colors.Background);
        if (message != WM_ERASEBKGND)
        {
          const LRESULT length = ::SendMessageW(window, SB_GETTEXTLENGTHW, 0, 0);
          std::vector<wchar_t> text(LOWORD(length) + 1, L'\0');
          ::SendMessageW(window, SB_GETTEXTW, 0, (LPARAM)text.data());
          HFONT font = (HFONT)::SendMessageW(window, WM_GETFONT, 0, 0);
          if (font) ::SelectObject(dc, font);
          ::SetBkMode(dc, TRANSPARENT);
          ::SetTextColor(dc, colors.Text);
          bounds.left += Scale(window, 2);
          ::DrawTextW(dc, text.data(), -1, &bounds,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
        if (saved) ::RestoreDC(dc, saved);
      }
      if (message == WM_PAINT) ::EndPaint(window, &paint);
      return message == WM_ERASEBKGND ? 1 : 0;
    }
  }
  return ::DefSubclassProc(window, message, wParam, lParam);
}

// A transparent image reserves the actual file-icon width in the name header.
// Native header rendering still owns text, hover feedback and column dragging.
inline LRESULT CALLBACK NameHeaderProcedure(HWND window, UINT message,
    WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
{
  if (message == WM_NCDESTROY)
  {
    HIMAGELIST images = (HIMAGELIST)::RemovePropW(window, L"xZip.NameHeaderSpacer");
    if (images) Header_SetImageList(window, NULL);
    ::RemoveWindowSubclass(window, NameHeaderProcedure, id);
    const LRESULT result = ::DefSubclassProc(window, message, wParam, lParam);
    if (images) ImageList_Destroy(images);
    return result;
  }
  return ::DefSubclassProc(window, message, wParam, lParam);
}

inline void AlignNameHeader(HWND list, int column)
{
  HWND header = ListView_GetHeader(list);
  if (!header) return;
  int width = Scale(list, 16), height = Scale(list, 16);
  HIMAGELIST listImages = ListView_GetImageList(list, LVSIL_SMALL);
  if (listImages) ImageList_GetIconSize(listImages, &width, &height);
  HIMAGELIST images = (HIMAGELIST)::GetPropW(header, L"xZip.NameHeaderSpacer");
  int previousWidth = 0, previousHeight = 0;
  if (images) ImageList_GetIconSize(images, &previousWidth, &previousHeight);
  if (!images || previousWidth != width || previousHeight != height)
  {
    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void *pixels = NULL;
    HBITMAP bitmap = ::CreateDIBSection(NULL, &info, DIB_RGB_COLORS, &pixels, NULL, 0);
    if (!bitmap || !pixels) { if (bitmap) ::DeleteObject(bitmap); return; }
    ::ZeroMemory(pixels, width * height * sizeof(DWORD));
    // An explicit all-transparent mask also works when the header ignores alpha.
    std::vector<BYTE> maskBits(((width + 15) / 16) * 2 * height, 0xff);
    HBITMAP mask = ::CreateBitmap(width, height, 1, 1, maskBits.data());
    HIMAGELIST replacement = ImageList_Create(width, height, ILC_COLOR32 | ILC_MASK, 1, 0);
    const bool added = replacement && mask && ImageList_Add(replacement, bitmap, mask) >= 0;
    if (mask) ::DeleteObject(mask);
    ::DeleteObject(bitmap);
    if (!added || !::SetWindowSubclass(header, NameHeaderProcedure, 0x585A4844, 0))
    { if (replacement) ImageList_Destroy(replacement); return; }
    if (!::SetPropW(header, L"xZip.NameHeaderSpacer", replacement))
    { ImageList_Destroy(replacement); return; }
    Header_SetImageList(header, replacement);
    if (images) ImageList_Destroy(images);
  }
  Header_SetBitmapMargin(header, 0);
  HDITEMW item = {};
  item.mask = HDI_FORMAT | HDI_IMAGE;
  if (Header_GetItem(header, column, &item))
  {
    item.fmt = (item.fmt | HDF_IMAGE) & ~HDF_BITMAP_ON_RIGHT;
    item.iImage = 0;
    Header_SetItem(header, column, &item);
  }
}

inline void DrawCard(HWND window, HDC dc, const RECT &rect,
    COLORREF face, COLORREF border, int contentInset = 0)
{
  // Keep GDI+ alive across paints, independently of the short-lived glyph
  // rendering sessions used when image lists are created.
  struct CRuntime
  {
    ULONG_PTR Token;
    CRuntime(): Token(0)
    {
      Gdiplus::GdiplusStartupInput input;
      Gdiplus::GdiplusStartup(&Token, &input, NULL);
    }
    ~CRuntime() { if (Token) Gdiplus::GdiplusShutdown(Token); }
  };
  static CRuntime runtime;
  if (!runtime.Token || rect.right <= rect.left || rect.bottom <= rect.top)
    return;

  using namespace Gdiplus;
  const REAL left = (REAL)rect.left + 0.5f;
  const REAL top = (REAL)rect.top + 0.5f;
  const REAL width = (REAL)(rect.right - rect.left - 1);
  const REAL height = (REAL)(rect.bottom - rect.top - 1);
  REAL diameter = (REAL)Scale(window, 8); // 4-DIP corner radius.
  if (diameter > width) diameter = width;
  if (diameter > height) diameter = height;
  if (diameter <= 0) return;
  GraphicsPath path;
  path.AddArc(left, top, diameter, diameter, 180, 90);
  path.AddArc(left + width - diameter, top, diameter, diameter, 270, 90);
  path.AddArc(left + width - diameter, top + height - diameter,
      diameter, diameter, 0, 90);
  path.AddArc(left, top + height - diameter, diameter, diameter, 90, 90);
  path.CloseFigure();
  Graphics graphics(dc);
  graphics.SetSmoothingMode(SmoothingModeAntiAlias);
  if (contentInset > 0)
    graphics.SetClip(Rect(rect.left + contentInset, rect.top + contentInset,
        rect.right - rect.left - contentInset * 2,
        rect.bottom - rect.top - contentInset * 2), CombineModeExclude);
  SolidBrush brush(Color(255, GetRValue(face), GetGValue(face), GetBValue(face)));
  Pen pen(Color(255, GetRValue(border), GetGValue(border), GetBValue(border)), 1.0f);
  graphics.FillPath(&brush, &path);
  graphics.DrawPath(&pen, &path);
}

// Paint the complete item so native text padding and pressed offsets cannot
// move the image away from the centre of an icon-only button.
inline LRESULT DrawToolbar(LPNMCUSTOMDRAW draw, bool alwaysCard, bool labels)
{
  HWND window = draw->hdr.hwndFrom;
  if (draw->dwDrawStage == CDDS_PREPAINT)
  {
    const CColors colors;
    Fill(draw->hdc, draw->rc, colors.Background);
    return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
  }
  if (draw->dwDrawStage == CDDS_POSTPAINT)
  {
    const CColors colors;
    const int count = (int)::SendMessageW(window, TB_BUTTONCOUNT, 0, 0);
    for (int i = 0; i < count; i++)
    {
      TBBUTTON button = {};
      RECT rect;
      if (::SendMessageW(window, TB_GETBUTTON, i, (LPARAM)&button) &&
          (button.fsStyle & BTNS_SEP) &&
          ::SendMessageW(window, TB_GETITEMRECT, i, (LPARAM)&rect))
      {
        Fill(draw->hdc, rect, colors.Background);
      }
    }
    return CDRF_DODEFAULT;
  }
  if (draw->dwDrawStage != CDDS_ITEMPREPAINT)
    return CDRF_DODEFAULT;

  const int index = (int)::SendMessageW(window, TB_COMMANDTOINDEX,
      draw->dwItemSpec, 0);
  TBBUTTON button = {};
  if (index < 0 || !::SendMessageW(window, TB_GETBUTTON, index, (LPARAM)&button))
    return CDRF_DODEFAULT;
  if (button.fsStyle & BTNS_SEP)
    return CDRF_SKIPDEFAULT;

  const CColors colors;
  RECT rect = draw->rc;
  Fill(draw->hdc, rect, colors.Background);
  const bool enabled = (button.fsState & TBSTATE_ENABLED) != 0;
  const bool pressed = enabled && ((draw->uItemState & CDIS_SELECTED) ||
      (button.fsState & (TBSTATE_PRESSED | TBSTATE_CHECKED)));
  const bool hot = enabled && (draw->uItemState & CDIS_HOT);
  if (alwaysCard || hot || pressed)
    DrawCard(window, draw->hdc, rect,
        pressed ? colors.Pressed : hot ? colors.Hot : colors.Face, colors.Border);

  const int savedDC = ::SaveDC(draw->hdc);
  HFONT font = (HFONT)::SendMessageW(window, WM_GETFONT, 0, 0);
  if (font)
    ::SelectObject(draw->hdc, font);
  TEXTMETRICW metrics = {};
  ::GetTextMetricsW(draw->hdc, &metrics);
  const int labelHeight = labels ? metrics.tmHeight + Scale(window, 2) : 0;
  HIMAGELIST images = (HIMAGELIST)::SendMessageW(window, TB_GETIMAGELIST, 0, 0);
  int width = 0, height = 0;
  if (images && button.iBitmap >= 0 && ::ImageList_GetIconSize(images, &width, &height))
  {
    if (alwaysCard)
      width = height = Scale(window, 24);
    IMAGELISTDRAWPARAMS params = {};
    params.cbSize = sizeof(params);
    params.himl = images;
    params.i = button.iBitmap;
    params.hdcDst = draw->hdc;
    params.x = rect.left + (rect.right - rect.left - width) / 2;
    params.y = rect.top + (rect.bottom - rect.top - labelHeight - height) / 2;
    params.cx = width;
    params.cy = height;
    params.fStyle = ILD_TRANSPARENT | ILD_SCALE;
    params.fState = enabled ? ILS_NORMAL : ILS_SATURATE;
    ::ImageList_DrawIndirect(&params);
  }
  if (labels)
  {
    // The toolbar owns this string and keeps it valid during custom drawing.
    TBBUTTONINFOW info = {};
    wchar_t text[128] = {};
    info.cbSize = sizeof(info);
    info.dwMask = TBIF_TEXT;
    info.pszText = text;
    info.cchText = (int)(sizeof(text) / sizeof(text[0]));
    ::SendMessageW(window, TB_GETBUTTONINFOW, button.idCommand, (LPARAM)&info);
    RECT textRect = rect;
    textRect.top = rect.bottom - labelHeight;
    ::SetBkMode(draw->hdc, TRANSPARENT);
    ::SetTextColor(draw->hdc, enabled ? colors.Text : ::GetSysColor(COLOR_GRAYTEXT));
    ::DrawTextW(draw->hdc, text, -1, &textRect,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
  }
  if ((draw->uItemState & CDIS_FOCUS) &&
      !(::SendMessageW(window, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS))
  {
    ::InflateRect(&rect, -Scale(window, 3), -Scale(window, 3));
    ::DrawFocusRect(draw->hdc, &rect);
  }
  ::RestoreDC(draw->hdc, savedDC);
  return CDRF_SKIPDEFAULT;
}
}

#endif
// **************** NanaZip Modification End ****************
