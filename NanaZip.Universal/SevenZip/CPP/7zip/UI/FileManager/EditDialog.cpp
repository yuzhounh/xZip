// EditDialog.cpp

#include "StdAfx.h"

#include "EditDialog.h"
// **************** NanaZip Modification Start ****************
#include <K7User.ReadOnlyText.h>
#include "../../../Windows/Clipboard.h"
// **************** NanaZip Modification End ****************

#ifdef Z7_LANG
#include "LangUtils.h"
#endif

// **************** NanaZip Modification Start ****************
bool CEditDialog::OnMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  if (message == NanaZipReadOnlyText::kCopySelectionMessage)
  {
    NWindows::ClipboardSetText(*this, UString(reinterpret_cast<const wchar_t *>(lParam)));
    return true;
  }
  return CModalDialog::OnMessage(message, wParam, lParam);
}
// **************** NanaZip Modification End ****************

bool CEditDialog::OnInit()
{
  #ifdef Z7_LANG
  LangSetDlgItems(*this, NULL, 0);
  #endif
  // **************** NanaZip Modification Start ****************
  _rows.Attach(GetItem(IDE_EDIT));
  // **************** NanaZip Modification End ****************

  SetText(Title);
  // **************** NanaZip Modification Start ****************
  NanaZipReadOnlyText::SetItems(*this, _rows, Text.Ptr());
  NanaZipReadOnlyText::FitContent(*this, _rows, IDCLOSE, FitWidth);
  // **************** NanaZip Modification End ****************

  NormalizeSize();
  return CModalDialog::OnInit();
}

// #define MY_CLOSE_BUTTON_ID IDCANCEL
#define MY_CLOSE_BUTTON_ID IDCLOSE
 
bool CEditDialog::OnSize(WPARAM /* wParam */, int xSize, int ySize)
{
  int mx, my;
  GetMargins(8, mx, my);
  int bx1, by;
  GetItemSizes(MY_CLOSE_BUTTON_ID, bx1, by);

  // int bx2;
  // GetItemSizes(IDOK, bx2, by);

  const int y = ySize - my - by;
  const int x = xSize - mx - bx1;

  /*
  RECT rect;
  GetClientRect(&rect);
  rect.top = y - my;
  InvalidateRect(&rect);
  */
  InvalidateRect(NULL);

  MoveItem(MY_CLOSE_BUTTON_ID, x, y, bx1, by);
  // MoveItem(IDOK, x - mx - bx2, y, bx2, by);
  /*
  if (wParam == SIZE_MAXSHOW || wParam == SIZE_MAXIMIZED || wParam == SIZE_MAXHIDE)
    mx = 0;
  */
  // **************** NanaZip Modification Start ****************
  _rows.Move(mx, my, xSize - mx * 2, y - my * 2);
  // **************** NanaZip Modification End ****************
  return false;
}
