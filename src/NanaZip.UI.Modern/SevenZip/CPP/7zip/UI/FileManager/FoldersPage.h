// FoldersPage.h

#ifndef __FOLDERS_PAGE_H
#define __FOLDERS_PAGE_H

#include "../../../Windows/Control/PropertyPage.h"

#include "../Common/ZipRegistry.h"

class CFoldersPage : public NWindows::NControl::CPropertyPage
{
  NWorkDir::CInfo m_WorkDirInfo;
  NWindows::NControl::CDialogChildControl m_WorkPath;

  // **************** NanaZip Modification Start ****************
  HWND m_PathShade;
  HWND m_BrowseShade;
  // **************** NanaZip Modification End ****************

  bool _needSave;
  bool _initMode;

public:
  // **************** NanaZip Modification Start ****************
  CFoldersPage(): m_PathShade(NULL), m_BrowseShade(NULL) {}
  // **************** NanaZip Modification End ****************

private:
  void MyEnableControls();
  void ModifiedEvent();

  void OnFoldersWorkButtonPath();
  int GetWorkMode() const;
  void GetWorkDir(NWorkDir::CInfo &workDirInfo);
  // bool WasChanged();
  virtual bool OnInit();
  virtual bool OnCommand(int code, int itemID, LPARAM lParam);
  virtual LONG OnApply();
  virtual bool OnButtonClicked(int buttonID, HWND buttonHWND);
  virtual bool OnMessage(UINT message, WPARAM wParam, LPARAM lParam);
};

#endif
