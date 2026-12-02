// EditDialog.h

#ifndef __EDIT_DIALOG_H
#define __EDIT_DIALOG_H

#include "../../../Windows/Control/Dialog.h"
#include "../../../Windows/Control/Edit.h"

#include "EditDialogRes.h"

class CEditDialog: public NWindows::NControl::CModalDialog
{
  // **************** NanaZip Modification Start ****************
  NWindows::CWindow _rows;
  virtual bool OnMessage(UINT message, WPARAM wParam, LPARAM lParam);
  // **************** NanaZip Modification End ****************
  virtual bool OnInit();
  virtual bool OnSize(WPARAM wParam, int xSize, int ySize);
public:
  UString Title;
  UString Text;

  // **************** NanaZip Modification Start ****************
  bool FitWidth = false;
  INT_PTR Create(HWND wndParent = 0) { return CModalDialog::Create(IDD_EDIT_DLG, wndParent); }
  // **************** NanaZip Modification End ****************

  CEditDialog() {}
};

#endif
