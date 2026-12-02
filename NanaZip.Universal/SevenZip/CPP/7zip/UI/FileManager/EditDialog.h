// EditDialog.h

#ifndef ZIP7_INC_EDIT_DIALOG_H
#define ZIP7_INC_EDIT_DIALOG_H

#include "../../../Windows/Control/Dialog.h"
#include "../../../Windows/Control/Edit.h"

#include "EditDialogRes.h"

class CEditDialog: public NWindows::NControl::CModalDialog
{
  // **************** NanaZip Modification Start ****************
  NWindows::CWindow _rows;
  bool OnMessage(UINT message, WPARAM wParam, LPARAM lParam) Z7_override;
  // **************** NanaZip Modification End ****************
  virtual bool OnInit() Z7_override;
  virtual bool OnSize(WPARAM wParam, int xSize, int ySize) Z7_override;
public:
  UString Title;
  UString Text;

  // **************** NanaZip Modification Start ****************
  bool FitWidth = false;
  INT_PTR Create(HWND wndParent = NULL) { return CModalDialog::Create(IDD_EDIT_DLG, wndParent); }
  // **************** NanaZip Modification End ****************

  CEditDialog() {}
};

#endif
