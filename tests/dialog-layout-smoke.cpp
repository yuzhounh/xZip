// **************** NanaZip Modification Start ****************
#include "../src/K7User/K7User.DialogTextLayout.h"
#include <cstdlib>
#include <iostream>
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

static unsigned DrawCount = 0;
static bool Passed = true;

static LRESULT CALLBACK ParentProcedure(HWND Window, UINT Message, WPARAM WParam, LPARAM LParam)
{
  if (Message == WM_DRAWITEM && NanaZipDialogLayout::DrawComboItem(
      reinterpret_cast<const DRAWITEMSTRUCT *>(LParam)))
  {
    ++DrawCount;
    return TRUE;
  }
  return ::DefWindowProcW(Window, Message, WParam, LParam);
}

static void Expect(bool Result, const char *Description)
{
  if (!Result)
  {
    std::cout << "FAIL: " << Description << '\n';
    Passed = false;
  }
}

static void CheckEdit(HWND Edit)
{
  RECT Bounds = {}, Client = {};
  ::GetWindowRect(Edit, &Bounds);
  ::GetClientRect(Edit, &Client);
  POINT Origin = {};
  ::ClientToScreen(Edit, &Origin);
  const int Top = Origin.y - Bounds.top;
  const int Bottom = Bounds.bottom - Origin.y - Client.bottom;
  Expect(std::abs(Top - Bottom) <= 1, "edit has symmetric vertical padding");
  Expect(Client.bottom == NanaZipDialogLayout::TextHeight(Edit), "edit client fits one native text line");
  Expect(!(::GetWindowLongPtrW(Edit, GWL_STYLE) & ES_MULTILINE), "single-line behavior is preserved");
  wchar_t Text[64] = {};
  ::GetWindowTextW(Edit, Text, 64);
  Expect(wcscmp(Text, L"sample") == 0, "edit contents are preserved");
}

int wmain()
{
  ::SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  INITCOMMONCONTROLSEX Controls = { sizeof(Controls), ICC_STANDARD_CLASSES };
  ::InitCommonControlsEx(&Controls);
  WNDCLASSW Class = {};
  Class.hInstance = ::GetModuleHandleW(nullptr);
  Class.lpfnWndProc = ParentProcedure;
  Class.lpszClassName = L"NanaZip.DialogLayoutSmoke";
  ::RegisterClassW(&Class);
  HWND Parent = ::CreateWindowW(Class.lpszClassName, L"", WS_OVERLAPPEDWINDOW,
      0, 0, 600, 400, nullptr, nullptr, Class.hInstance, nullptr);
  HFONT Small = ::CreateFontW(-18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
      DEFAULT_PITCH, L"Segoe UI");
  HFONT Large = ::CreateFontW(-26, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
      DEFAULT_PITCH, L"Segoe UI");
  const DWORD ExtraStyles[] = { 0, ES_PASSWORD, ES_READONLY, WS_DISABLED };
  for (DWORD Extra : ExtraStyles)
  {
    HWND Edit = ::CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"sample",
        WS_CHILD | ES_AUTOHSCROLL | Extra, 10, 10, 250, 52, Parent, nullptr, Class.hInstance, nullptr);
    ::SendMessageW(Edit, WM_SETFONT, reinterpret_cast<WPARAM>(Small), FALSE);
    const LRESULT PasswordChar = ::SendMessageW(Edit, EM_GETPASSWORDCHAR, 0, 0);
    NanaZipDialogLayout::CenterEdit(Edit);
    CheckEdit(Edit);
    ::SendMessageW(Edit, WM_SETFONT, reinterpret_cast<WPARAM>(Large), FALSE);
    CheckEdit(Edit);
    Expect(::SendMessageW(Edit, EM_GETPASSWORDCHAR, 0, 0) == PasswordChar,
        "password masking is preserved");
    ::SetWindowPos(Edit, nullptr, 0, 0, 300, 64, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    CheckEdit(Edit);
    ::DestroyWindow(Edit);
  }
  HWND Multiline = ::CreateWindowW(L"EDIT", L"sample", WS_CHILD | ES_MULTILINE,
      10, 10, 250, 80, Parent, nullptr, Class.hInstance, nullptr);
  RECT Before = {}, After = {};
  ::GetClientRect(Multiline, &Before);
  NanaZipDialogLayout::CenterEdit(Multiline);
  ::GetClientRect(Multiline, &After);
  Expect(::EqualRect(&Before, &After) != FALSE, "multiline fields keep their layout");

  HWND Combo = ::CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWN,
      10, 100, 250, 200, Parent, reinterpret_cast<HMENU>(101), Class.hInstance, nullptr);
  ::SendMessageW(Combo, WM_SETFONT, reinterpret_cast<WPARAM>(Small), FALSE);
  ::SendMessageW(Combo, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), 42);
  NanaZipDialogLayout::CenterCombo(Combo);
  COMBOBOXINFO Info = {};
  Info.cbSize = sizeof(Info);
  ::GetComboBoxInfo(Combo, &Info);
  ::SetWindowTextW(Info.hwndItem, L"sample");
  CheckEdit(Info.hwndItem);

  HWND List = ::CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE |
      CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS,
      10, 200, 250, 200, Parent, reinterpret_cast<HMENU>(102), Class.hInstance, nullptr);
  ::SendMessageW(List, WM_SETFONT, reinterpret_cast<WPARAM>(Small), FALSE);
  ::SendMessageW(List, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"first"));
  ::SendMessageW(List, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"HH"));
  ::SendMessageW(List, CB_SETITEMDATA, 1, 42);
  ::SendMessageW(List, CB_SETCURSEL, 1, 0);
  ::SendMessageW(List, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), 42);
  NanaZipDialogLayout::CenterCombo(List);
  const LRESULT SmallRow = ::SendMessageW(List, CB_GETITEMHEIGHT, 0, 0);
  ::SendMessageW(List, WM_SETFONT, reinterpret_cast<WPARAM>(Large), FALSE);
  const LRESULT LargeRow = ::SendMessageW(List, CB_GETITEMHEIGHT, 0, 0);
  Expect(LargeRow > SmallRow && LargeRow >= NanaZipDialogLayout::TextHeight(List),
      "combo popup rows grow after a larger font is applied");
  Expect(::SendMessageW(List, CB_GETITEMHEIGHT, static_cast<WPARAM>(-1), 0) >= LargeRow,
      "combo selection field remains at least as tall as popup rows");
  ::SendMessageW(List, WM_SETFONT, reinterpret_cast<WPARAM>(Small), FALSE);
  Expect(::SendMessageW(List, CB_GETITEMHEIGHT, 0, 0) == SmallRow,
      "combo popup rows shrink when the smaller font is restored");
  ::SendMessageW(List, CB_SETITEMHEIGHT, 0, 1);
  ::SendMessageW(List, NanaZipDialogLayout::kDpiChangedAfterParent, 0, 0);
  Expect(::SendMessageW(List, CB_GETITEMHEIGHT, 0, 0) == SmallRow,
      "DPI notification remeasures combo popup rows");
  ::SendMessageW(List, CB_SETITEMHEIGHT, 0, 1);
  ::SendMessageW(List, WM_THEMECHANGED, 0, 0);
  Expect(::SendMessageW(List, CB_GETITEMHEIGHT, 0, 0) == SmallRow,
      "theme notification remeasures combo popup rows");
  HDC Screen = ::GetDC(List);
  HDC Memory = ::CreateCompatibleDC(Screen);
  HBITMAP Bitmap = ::CreateCompatibleBitmap(Screen, 300, 80);
  HGDIOBJ Previous = ::SelectObject(Memory, Bitmap);
  // Hidden combo boxes do not emit owner-draw callbacks for WM_PRINT. Exercise
  // the real WM_DRAWITEM path using the native selected-field rectangle instead.
  COMBOBOXINFO ListInfo = {};
  ListInfo.cbSize = sizeof(ListInfo);
  ::GetComboBoxInfo(List, &ListInfo);
  DRAWITEMSTRUCT Item = {};
  Item.CtlType = ODT_COMBOBOX;
  Item.CtlID = 102;
  Item.itemID = 1;
  Item.itemAction = ODA_DRAWENTIRE;
  Item.itemState = ODS_COMBOBOXEDIT;
  Item.hwndItem = List;
  Item.hDC = Memory;
  Item.rcItem = ListInfo.rcItem;
  ::SendMessageW(Parent, WM_DRAWITEM, 102, reinterpret_cast<LPARAM>(&Item));
  int InkTop = Item.rcItem.bottom, InkBottom = Item.rcItem.top - 1;
  for (int Y = Item.rcItem.top; Y < Item.rcItem.bottom; ++Y)
    for (int X = Item.rcItem.left; X < Item.rcItem.right; ++X)
    {
      const COLORREF Pixel = ::GetPixel(Memory, X, Y);
      if (Pixel != CLR_INVALID && GetRValue(Pixel) < 128 &&
          GetGValue(Pixel) < 128 && GetBValue(Pixel) < 128)
      {
        if (Y < InkTop) InkTop = Y;
        if (Y > InkBottom) InkBottom = Y;
      }
    }
  Expect(DrawCount > 0 && InkBottom >= InkTop, "owner-draw renders the selected native combo string");
  Expect(std::abs(InkTop + InkBottom + 1 - Item.rcItem.top - Item.rcItem.bottom) <= 8,
      "rendered combo glyphs are vertically centred rather than top aligned");
  Expect(::SendMessageW(List, CB_GETCURSEL, 0, 0) == 1, "combo selection is preserved");
  Expect(::SendMessageW(List, CB_GETITEMDATA, 1, 0) == 42, "combo item data is preserved");
  ::SelectObject(Memory, Previous);
  ::DeleteObject(Bitmap);
  ::DeleteDC(Memory);
  ::ReleaseDC(List, Screen);
  ::DestroyWindow(Parent);
  ::DeleteObject(Small);
  ::DeleteObject(Large);
  std::cout << (Passed ? "Native dialog layout checks passed\n" : "Native dialog layout checks failed\n");
  return Passed ? 0 : 1;
}
// **************** NanaZip Modification End ****************
