// PasswordDialog.cpp

#include "StdAfx.h"
#include <K7User.XZipLanguage.h>

#include "PasswordDialog.h"
// **************** NanaZip Modification Start ****************
#include <K7User.PasswordEye.h>
#include <Mile.Helpers.h>
// **************** NanaZip Modification End ****************

#ifdef Z7_LANG
#include "LangUtils.h"
#endif

#ifdef Z7_LANG
static const UInt32 kLangIDs[] =
{
  IDT_PASSWORD_ENTER,
  IDX_PASSWORD_SHOW
};
#endif

void CPasswordDialog::ReadControls()
{
  _passwordEdit.GetText(Password);
  ShowPassword = IsButtonCheckedBool(IDX_PASSWORD_SHOW);
}

void CPasswordDialog::SetTextSpec()
{
  _passwordEdit.SetPasswordChar(ShowPassword ? 0: TEXT('*'));
  _passwordEdit.SetText(Password);
}

bool CPasswordDialog::OnInit()
{
  #ifdef Z7_LANG
  LangSetWindowText(*this, IDD_PASSWORD);
  LangSetDlgItems(*this, kLangIDs, Z7_ARRAY_SIZE(kLangIDs));
  #endif
  // **************** NanaZip Modification Start ****************
  SetIcon(ICON_SMALL, NULL);
  SetIcon(ICON_BIG, NULL);
  ::MileSetWindowCaptionColorAttribute(*this, ::GetSysColor(COLOR_BTNFACE));
  UString title = XZipLanguage::Text(L"输入密码", L"Enter password");
  if (!BatchArchiveName.IsEmpty())
  {
    title += L" | ";
    const int separator = BatchArchiveName.ReverseFind_PathSepar();
    title += BatchArchiveName.Ptr(separator + 1);
    SetItemText(IDCANCEL, XZipLanguage::Text(L"跳过此包(&S)", L"&Skip archive"));
  }
  SetText(title);
  SetItemText(IDT_PASSWORD_ENTER, XZipLanguage::Text(L"输入密码(&P):", L"Enter &password:")); // "输入密码(&P):"
  // **************** NanaZip Modification End ****************

  _passwordEdit.Attach(GetItem(IDE_PASSWORD_PASSWORD));
  CheckButton(IDX_PASSWORD_SHOW, ShowPassword);
  SetTextSpec();

  // **************** NanaZip Modification Start ****************
  NanaZipPasswordEye::Install(GetItem(IDE_PASSWORD_PASSWORD), IDX_PASSWORD_SHOW);
  ::ShowWindow(GetItem(IDX_PASSWORD_SHOW), SW_HIDE);
  // **************** NanaZip Modification End ****************
  return CModalDialog::OnInit();
}

bool CPasswordDialog::OnButtonClicked(unsigned buttonID, HWND buttonHWND)
{
  if (buttonID == IDX_PASSWORD_SHOW)
  {
    ReadControls();
    SetTextSpec();
    return true;
  }
  // **************** NanaZip Modification Start ****************
  if (buttonID == NanaZipPasswordEye::kPasswordEyeButtonId)
  {
    ShowPassword = !ShowPassword;
    CheckButton(IDX_PASSWORD_SHOW, ShowPassword);
    SetTextSpec();
    ::InvalidateRect(GetItem(IDE_PASSWORD_PASSWORD), NULL, TRUE);
    return true;
  }
  // **************** NanaZip Modification End ****************
  return CDialog::OnButtonClicked(buttonID, buttonHWND);
}

void CPasswordDialog::OnOK()
{
  ReadControls();
  CModalDialog::OnOK();
}
