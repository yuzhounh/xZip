// App.cpp

#include "StdAfx.h"
#include <K7User.XZipLanguage.h>
// **************** NanaZip Modification Start ****************
#include <K7User.SizeFormat.h>
#include <K7User.DialogTextLayout.h>
// **************** NanaZip Modification End ****************
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

#include "resource.h"
#include "OverwriteDialogRes.h"

#include "../../../Windows/FileName.h"
#include "../../../Windows/PropVariantConv.h"

/*
#include "Windows/COM.h"
#include "Windows/Error.h"
#include "Windows/FileDir.h"

#include "Windows/PropVariant.h"
#include "Windows/Thread.h"
*/

#include "App.h"
#include "CopyDialog.h"
#include "ExtractCallback.h"
#include "FormatUtils.h"
#include "IFolder.h"
#include "LangUtils.h"
#include "MyLoadMenu.h"
#include "RegistryUtils.h"
#include "ViewSettings.h"

#include "PropertyNameRes.h"

using namespace NWindows;
using namespace NFile;
using namespace NDir;
using namespace NFind;
using namespace NName;

extern DWORD g_ComCtl32Version;
extern HINSTANCE g_hInstance;

#define kTempDirPrefix FTEXT("7zE")

void CPanelCallbackImp::OnTab()
{
  if (g_App.NumPanels != 1)
    _app->Panels[1 - _index].SetFocusToList();
  _app->RefreshTitle();
}

void CPanelCallbackImp::SetFocusToPath(unsigned index)
{
  int newPanelIndex = index;
  if (g_App.NumPanels == 1)
    newPanelIndex = g_App.LastFocusedPanel;
  _app->RefreshTitle();
  _app->Panels[newPanelIndex]._headerComboBox.SetFocus();
  _app->Panels[newPanelIndex]._headerComboBox.ShowDropDown();
}


void CPanelCallbackImp::OnCopy(bool move, bool copyToSame) { _app->OnCopy(move, copyToSame, _index); }
void CPanelCallbackImp::OnSetSameFolder() { _app->OnSetSameFolder(_index); }
void CPanelCallbackImp::OnSetSubFolder()  { _app->OnSetSubFolder(_index); }
void CPanelCallbackImp::PanelWasFocused() { _app->SetFocusedPanel(_index); _app->RefreshTitlePanel(_index); }
void CPanelCallbackImp::DragBegin() { _app->DragBegin(_index); }
void CPanelCallbackImp::DragEnd() { _app->DragEnd(); }
void CPanelCallbackImp::RefreshTitle(bool always) { _app->RefreshTitlePanel(_index, always); }

void CApp::ReloadLang()
{
  LangString(IDS_N_SELECTED_ITEMS, LangString_N_SELECTED_ITEMS);
}

void CApp::SetListSettings()
{
  CFmSettings st;
  st.Load();

  ShowSystemMenu = st.ShowSystemMenu;

  DWORD extendedStyle = LVS_EX_HEADERDRAGDROP;
  if (st.FullRow)
    extendedStyle |= LVS_EX_FULLROWSELECT;
  if (st.ShowGrid)
    extendedStyle |= LVS_EX_GRIDLINES;

  if (st.SingleClick)
  {
    extendedStyle |= LVS_EX_ONECLICKACTIVATE | LVS_EX_TRACKSELECT;
    /*
    if (ReadUnderline())
      extendedStyle |= LVS_EX_UNDERLINEHOT;
    */
  }

  // fix black artifacts and flicker
  extendedStyle |= LVS_EX_DOUBLEBUFFER;

  for (unsigned i = 0; i < kNumPanelsMax; i++)
  {
    CPanel &panel = Panels[i];
    panel._mySelectMode = st.AlternativeSelection;
    panel._showDots = st.ShowDots;
    panel._showRealFileIcons = st.ShowRealFileIcons;
    panel._exStyle = extendedStyle;

    DWORD style = (DWORD)panel._listView.GetStyle();
    if (st.AlternativeSelection)
      style |= LVS_SINGLESEL;
    else
      style &= ~LVS_SINGLESEL;
    panel._listView.SetStyle(style);
    panel.SetExtendedStyle();
  }
}

#ifndef ILC_COLOR32
#define ILC_COLOR32 0x0020
#endif

HRESULT CApp::CreateOnePanel(int panelIndex, const UString &mainPath, const UString &arcFormat,
    bool needOpenArc,
    COpenResult &openRes)
{
  if (Panels[panelIndex].PanelCreated)
    return S_OK;

  m_PanelCallbackImp[panelIndex].Init(this, panelIndex);

  UString path;
  if (mainPath.IsEmpty())
  {
    if (!::ReadPanelPath(panelIndex, path))
      path.Empty();
  }
  else
    path = mainPath;

  int id = 1000 + 100 * panelIndex;

  return Panels[panelIndex].Create(_window, _window,
      id, path, arcFormat, &m_PanelCallbackImp[panelIndex], &AppState,
      needOpenArc,
      openRes);
}


// **************** NanaZip Modification Start ****************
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
    // **************** NanaZip Modification Start ****************
    if (glyph == 0xE8DE)
    {
        // Keep Move as a folder with a light outline badge, matching the other
        // toolbar glyphs. Transparent knockout also works over hover colors.
        const wchar_t folderGlyph = 0xE8B7;
        g.DrawString(&folderGlyph, 1, &font, layoutRect, &format, &brush);
        const REAL radius = iconSize * 0.25f;
        const REAL centerX = slotSize * 0.5f + iconSize * 0.23f;
        const REAL centerY = slotSize * 0.5f + iconSize * 0.20f;
        const REAL stroke = iconSize / 18.0f;
        SolidBrush clear(Color(0, 0, 0, 0));
        g.SetCompositingMode(CompositingModeSourceCopy);
        g.FillEllipse(&clear, centerX - radius, centerY - radius, radius * 2, radius * 2);
        g.SetCompositingMode(CompositingModeSourceOver);
        Pen pen(Color(255, GetRValue(color), GetGValue(color), GetBValue(color)), stroke);
        pen.SetStartCap(LineCapRound);
        pen.SetEndCap(LineCapRound);
        g.DrawEllipse(&pen, centerX - radius, centerY - radius, radius * 2, radius * 2);
        const REAL arrow = radius * 0.48f;
        g.DrawLine(&pen, centerX - arrow, centerY, centerX + arrow, centerY);
        g.DrawLine(&pen, centerX + arrow, centerY, centerX, centerY - arrow);
        g.DrawLine(&pen, centerX + arrow, centerY, centerX, centerY + arrow);
    }
    else
        g.DrawString(&glyph, 1, &font, layoutRect, &format, &brush);
    // **************** NanaZip Modification End ****************

    HICON hIcon = NULL;
    if (bitmap.GetHICON(&hIcon) == Ok && hIcon)
    {
        ImageList_AddIcon(hImageList, hIcon);
        DestroyIcon(hIcon);
        return true;
    }
    return false;
}

static void CreateToolbar(HWND parent,
    NControl::CImageList &imageList,
    NControl::CToolBar &toolBar,
    bool largeButtons, bool showLabels)
{
  // **************** NanaZip Modification Start ****************
  toolBar.Attach(::CreateWindowExW(WS_EX_COMPOSITED, TOOLBARCLASSNAMEW, NULL, 0
      | WS_CHILD
      | WS_VISIBLE
      | TBSTYLE_FLAT
      | TBSTYLE_TRANSPARENT
      | TBSTYLE_TOOLTIPS
      | CCS_NODIVIDER
      | CCS_NOPARENTALIGN
      ,0,0,0,0, parent, NULL, g_hInstance, NULL));
  // **************** NanaZip Modification End ****************

  toolBar.ButtonStructSize();

  int dpi = ::GetDpiForWindow(toolBar);
  if (dpi == 0) dpi = USER_DEFAULT_SCREEN_DPI;
  int slotSize = ::MulDiv(largeButtons ? 32 : 24, dpi, USER_DEFAULT_SCREEN_DPI);
  int iconSize = ::MulDiv(largeButtons ? 20 : 16, dpi, USER_DEFAULT_SCREEN_DPI);

  imageList.Create(slotSize, slotSize, ILC_COLOR32, 6, 0);

  Gdiplus::GdiplusStartupInput gdiInput;
  ULONG_PTR gdiToken = 0;
  Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, NULL);

  COLORREF iconColor = RGB(36, 36, 36);
  HKEY hKey;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
  {
      DWORD light = 1, size = sizeof(light);
      if (RegQueryValueExW(hKey, L"AppsUseLightTheme", NULL, NULL, (LPBYTE)&light, &size) == ERROR_SUCCESS && light == 0)
          iconColor = RGB(225, 225, 225);
      RegCloseKey(hKey);
  }

  // 0: Add (0xE710)
  RenderFluentGlyphToImageList(imageList, slotSize, iconSize, 0xE710, iconColor);
  // 1: Extract (0xE896)
  RenderFluentGlyphToImageList(imageList, slotSize, iconSize, 0xE896, iconColor);
  // 2: Copy (0xE8C8)
  RenderFluentGlyphToImageList(imageList, slotSize, iconSize, 0xE8C8, iconColor);
  // 3: Move (0xE8DE)
  RenderFluentGlyphToImageList(imageList, slotSize, iconSize, 0xE8DE, iconColor);
  // 4: Delete (0xE74D)
  RenderFluentGlyphToImageList(imageList, slotSize, iconSize, 0xE74D, iconColor);
  // 5: Settings (0xE713)
  RenderFluentGlyphToImageList(imageList, slotSize, iconSize, 0xE713, iconColor);

  Gdiplus::GdiplusShutdown(gdiToken);

  toolBar.SetImageList(0, imageList);

  int btnWidth = ::MulDiv(34, dpi, USER_DEFAULT_SCREEN_DPI);
  int btnHeight = btnWidth;
  if (showLabels)
  {
    HDC dc = ::GetDC(toolBar);
    HFONT font = (HFONT)::SendMessageW(toolBar, WM_GETFONT, 0, 0);
    HGDIOBJ oldFont = font ? ::SelectObject(dc, font) : NULL;
    TEXTMETRICW metrics = {};
    ::GetTextMetricsW(dc, &metrics);
    btnHeight += metrics.tmHeight + ::MulDiv(2, dpi, USER_DEFAULT_SCREEN_DPI);
    if (oldFont) ::SelectObject(dc, oldFont);
    ::ReleaseDC(toolBar, dc);
  }
  ::SendMessageW(toolBar, TB_SETPADDING, 0, 0);
  ::SendMessageW(toolBar, TB_SETBUTTONSIZE, 0, MAKELPARAM(btnWidth, btnHeight));

  TBMETRICS tbMetrics = {};
  tbMetrics.cbSize = sizeof(tbMetrics);
  tbMetrics.dwMask = TBMF_BUTTONSPACING;
  tbMetrics.cxButtonSpacing = ::MulDiv(10, dpi, USER_DEFAULT_SCREEN_DPI);
  ::SendMessageW(toolBar, TB_SETMETRICS, 0, (LPARAM)&tbMetrics);
  // **************** NanaZip Modification Start ****************
  // Match the panel up button's leading margin, including its hover card.
  ::SendMessageW(toolBar, TB_SETINDENT,
      ::MulDiv(8, dpi, USER_DEFAULT_SCREEN_DPI), 0);
  // **************** NanaZip Modification End ****************
  ::SendMessageW(toolBar, TB_SETUNICODEFORMAT, TRUE, 0);
  HWND hToolTips = (HWND)::SendMessageW(toolBar, TB_GETTOOLTIPS, 0, 0);
  if (hToolTips)
  {
    ::SendMessageW(hToolTips, CCM_SETUNICODEFORMAT, TRUE, 0);
  }
}

static void SetButtonText(int commandID, UString &s)
{
  switch (commandID)
  {
    case kMenuCmdID_Toolbar_Add: s = XZipLanguage::Text(L"添加", L"Add"); break;
    case kMenuCmdID_Toolbar_Extract: s = XZipLanguage::Text(L"解压", L"Extract"); break;
    case IDM_COPY_TO: s = XZipLanguage::Text(L"复制", L"Copy"); break;
    case IDM_MOVE_TO: s = XZipLanguage::Text(L"移动到…", L"Move to…"); break;
    case IDM_DELETE: s = XZipLanguage::Text(L"删除", L"Delete"); break;
    case IDM_OPTIONS: s = XZipLanguage::Text(L"设置", L"Settings"); break;
    default: break;
  }
}

void CApp::ReloadToolbars()
{
  _buttonsImageList.Destroy();
  _toolBar.Destroy();

  if (ShowArchiveToolbar || ShowStandardToolbar)
  {
    CreateToolbar(_window, _buttonsImageList, _toolBar, LargeButtons, ShowButtonsLables);

    // **************** NanaZip Modification Start ****************
    TBBUTTON buttons[] = {
      { 0, kMenuCmdID_Toolbar_Add, TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, (INT_PTR)(ShowButtonsLables ? XZipLanguage::Text(L"添加", L"Add") : nullptr) },
      { 1, kMenuCmdID_Toolbar_Extract, TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, (INT_PTR)(ShowButtonsLables ? XZipLanguage::Text(L"解压", L"Extract") : nullptr) },
      { 2, IDM_COPY_TO, TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, (INT_PTR)(ShowButtonsLables ? XZipLanguage::Text(L"复制", L"Copy") : nullptr) },
      { 3, IDM_MOVE_TO, TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, (INT_PTR)(ShowButtonsLables ? XZipLanguage::Text(L"移动到…", L"Move to…") : nullptr) },
      { 4, IDM_DELETE, TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, (INT_PTR)(ShowButtonsLables ? XZipLanguage::Text(L"删除", L"Delete") : nullptr) },
      { 5, IDM_OPTIONS, TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, (INT_PTR)(ShowButtonsLables ? XZipLanguage::Text(L"设置", L"Settings") : nullptr) }
    };
    // **************** NanaZip Modification End ****************

    _toolBar.AddButton(ARRAY_SIZE(buttons), buttons);
    // Labels remain available as an optional second row. Measure their width
    // so enabling that setting does not clip the longer Move label.
    if (ShowButtonsLables)
    {
      HDC dc = ::GetDC(_toolBar);
      HFONT font = (HFONT)::SendMessageW(_toolBar, WM_GETFONT, 0, 0);
      HGDIOBJ oldFont = font ? ::SelectObject(dc, font) : NULL;
      int dpi = ::GetDpiForWindow(_toolBar);
      if (!dpi) dpi = USER_DEFAULT_SCREEN_DPI;
      for (unsigned i = 0; i < ARRAY_SIZE(buttons); i++)
      {
        LPCWSTR text = (LPCWSTR)buttons[i].iString;
        SIZE size = {};
        ::GetTextExtentPoint32W(dc, text, (int)wcslen(text), &size);
        TBBUTTONINFOW info = {};
        info.cbSize = sizeof(info);
        info.dwMask = TBIF_SIZE;
        info.cx = (WORD)MyMax(::MulDiv(34, dpi, USER_DEFAULT_SCREEN_DPI),
            (int)size.cx + ::MulDiv(12, dpi, USER_DEFAULT_SCREEN_DPI));
        ::SendMessageW(_toolBar, TB_SETBUTTONINFOW, buttons[i].idCommand, (LPARAM)&info);
      }
      if (oldFont) ::SelectObject(dc, oldFont);
      ::ReleaseDC(_toolBar, dc);
    }
    _toolBar.AutoSize();
  }
}

void CApp::SaveToolbarChanges()
{
  SaveToolbar();
  ReloadToolbars();
  MoveSubWindows();
}
// **************** NanaZip Modification End ****************

HRESULT CApp::Create(HWND hwnd, const UString &mainPath, const UString &arcFormat, int xSizes[2], bool needOpenArc, COpenResult &openRes)
{
  _window.Attach(hwnd);

  #ifdef UNDER_CE
  _commandBar.Create(g_hInstance, hwnd, 1);
  #endif

  MyLoadMenu();

  #ifdef UNDER_CE
  _commandBar.AutoSize();
  #endif

  ReadToolbar();
  ReloadToolbars();

  unsigned i;
  for (i = 0; i < kNumPanelsMax; i++)
    Panels[i].PanelCreated = false;

  AppState.Read();

  SetListSettings();

  if (LastFocusedPanel >= kNumPanelsMax)
    LastFocusedPanel = 0;
  // ShowDeletedFiles = Read_ShowDeleted();

  CListMode listMode;
  listMode.Read();

  for (i = 0; i < kNumPanelsMax; i++)
  {
    CPanel &panel = Panels[i];
    panel._ListViewMode = listMode.Panels[i];
    panel._xSize = xSizes[i];
    panel._flatModeForArc = ReadFlatView(i);
  }

  for (i = 0; i < kNumPanelsMax; i++)
  {
    unsigned panelIndex = i;
    if (needOpenArc && LastFocusedPanel == 1)
      panelIndex = 1 - i;

    bool isMainPanel = (panelIndex == LastFocusedPanel);

    if (NumPanels > 1 || isMainPanel)
    {
      if (NumPanels == 1)
        Panels[panelIndex]._xSize = xSizes[0] + xSizes[1];

      COpenResult openRes2;
      UString path;
      if (isMainPanel)
        path = mainPath;

      RINOK(CreateOnePanel(panelIndex, path, arcFormat,
          isMainPanel && needOpenArc,
          *(isMainPanel ? &openRes : &openRes2)));

      if (isMainPanel)
      {
        if (needOpenArc && !openRes.ArchiveIsOpened)
          return S_OK;
      }
    }
  }

  SetFocusedPanel(LastFocusedPanel);
  Panels[LastFocusedPanel].SetFocusToList();
  return S_OK;
}


HRESULT CApp::SwitchOnOffOnePanel()
{
  if (NumPanels == 1)
  {
    NumPanels++;
    COpenResult openRes;
    RINOK(CreateOnePanel(1 - LastFocusedPanel, UString(), UString(),
        false, // needOpenArc
        openRes));
    Panels[1 - LastFocusedPanel].Enable(true);
    Panels[1 - LastFocusedPanel].Show(SW_SHOWNORMAL);
  }
  else
  {
    NumPanels--;
    Panels[1 - LastFocusedPanel].Enable(false);
    Panels[1 - LastFocusedPanel].Show(SW_HIDE);
  }
  MoveSubWindows();
  return S_OK;
}

void CApp::Save()
{
  // **************** NanaZip Modification Start ****************
  for (unsigned i = 0; i < kNumPanelsMax; i++)
    Panels[i].SaveListViewInfo();
  // **************** NanaZip Modification End ****************

  AppState.Save();
  CListMode listMode;

  for (unsigned i = 0; i < kNumPanelsMax; i++)
  {
    const CPanel &panel = Panels[i];
    UString path;
    if (panel._parentFolders.IsEmpty())
      path = panel._currentFolderPrefix;
    else
      path = panel._parentFolders[0].ParentFolderPath;
      // GetFolderPath(panel._parentFolders[0].ParentFolder);
    SavePanelPath(i, path);
    listMode.Panels[i] = panel.GetListViewMode();
    SaveFlatView(i, panel._flatModeForArc);
  }

  listMode.Save();
  // Save_ShowDeleted(ShowDeletedFiles);
}

void CApp::Release()
{
  // It's for unloading COM dll's: don't change it.
  for (unsigned i = 0; i < kNumPanelsMax; i++)
    Panels[i].Release();
}

// reduces path to part that exists on disk (or root prefix of path)
// output path is normalized (with WCHAR_PATH_SEPARATOR)
static void Reduce_Path_To_RealFileSystemPath(UString &path)
{
  unsigned prefixSize = GetRootPrefixSize(path);

  while (!path.IsEmpty())
  {
    if (NFind::DoesDirExist_FollowLink(us2fs(path)))
    {
      NName::NormalizeDirPathPrefix(path);
      break;
    }
    int pos = path.ReverseFind_PathSepar();
    if (pos < 0)
    {
      path.Empty();
      break;
    }
    path.DeleteFrom((unsigned)(pos + 1));
    if ((unsigned)pos + 1 == prefixSize)
      break;
    path.DeleteFrom((unsigned)pos);
  }
}

// returns: true, if such dir exists or is root
/*
static bool CheckFolderPath(const UString &path)
{
  UString pathReduced = path;
  Reduce_Path_To_RealFileSystemPath(pathReduced);
  return (pathReduced == path);
}
*/

extern UString ConvertSizeToString(UInt64 value);
// **************** NanaZip Modification Start ****************
static void AddSizeValue(UString &s, UInt64 size)
{
  wchar_t text[64];
  NanaZipSizeFormat::FormatBytes(size, text, ARRAY_SIZE(text));
  s += text;
}
// **************** NanaZip Modification End ****************

static void AddValuePair1(UString &s, UINT resourceID, UInt64 size)
{
  // **************** NanaZip Modification Start ****************
  UString label = LangString(resourceID);
  if (resourceID == IDS_PROP_SIZE)
    label = NanaZipDialogLayout::HasChineseText(label.Ptr()) ? L"总大小" : L"Total size";
  s += label;
  s += NanaZipDialogLayout::LabelColon(label.Ptr());
  s.Add_Space();
  // **************** NanaZip Modification End ****************
  AddSizeValue(s, size);
  s.Add_LF();
}

void AddValuePair2(UString &s, UINT resourceID, UInt64 num, UInt64 size);
void AddValuePair2(UString &s, UINT resourceID, UInt64 num, UInt64 size)
{
  if (num == 0)
    return;
  // **************** NanaZip Modification Start ****************
  const UString label = LangString(resourceID);
  s += label;
  s += NanaZipDialogLayout::LabelColon(label.Ptr());
  s.Add_Space();
  // **************** NanaZip Modification End ****************
  s += ConvertSizeToString(num);
  // **************** NanaZip Modification Start ****************
  s.Add_LF();

  {
    const bool chinese = NanaZipDialogLayout::HasChineseText(label.Ptr());
    const wchar_t *sizeLabel = resourceID == IDS_PROP_FILES ?
        (chinese ? L"文件大小" : L"File size") :
        (chinese ? L"文件夹大小" : L"Folder size");
    s += sizeLabel;
    s += NanaZipDialogLayout::LabelColon(sizeLabel);
    s.Add_Space();
    if (size != (UInt64)(Int64)-1)
      AddSizeValue(s, size);
    else
      s += chinese ? L"未计算" : L"Not calculated";
    s.Add_LF();
  }
  // **************** NanaZip Modification End ****************
}

static void AddPropValueToSum(IFolderFolder *folder, int index, PROPID propID, UInt64 &sum)
{
  if (sum == (UInt64)(Int64)-1)
    return;
  NCOM::CPropVariant prop;
  folder->GetProperty(index, propID, &prop);
  UInt64 val = 0;
  if (ConvertPropVariantToUInt64(prop, val))
    sum += val;
  else
    sum = (UInt64)(Int64)-1;
}

UString CPanel::GetItemsInfoString(const CRecordVector<UInt32> &indices)
{
  UString info;
  UInt64 numDirs, numFiles, filesSize, foldersSize;
  numDirs = numFiles = filesSize = foldersSize = 0;

  unsigned i;
  for (i = 0; i < indices.Size(); i++)
  {
    int index = indices[i];
    if (IsItem_Folder(index))
    {
      AddPropValueToSum(_folder, index, kpidSize, foldersSize);
      numDirs++;
    }
    else
    {
      AddPropValueToSum(_folder, index, kpidSize, filesSize);
      numFiles++;
    }
  }

  AddValuePair2(info, IDS_PROP_FOLDERS, numDirs, foldersSize);
  AddValuePair2(info, IDS_PROP_FILES, numFiles, filesSize);
  int numDefined = ((foldersSize != (UInt64)(Int64)-1) && foldersSize != 0) ? 1: 0;
  numDefined += ((filesSize != (UInt64)(Int64)-1) && filesSize != 0) ? 1: 0;
  if (numDefined == 2)
    AddValuePair1(info, IDS_PROP_SIZE, filesSize + foldersSize);

  info.Add_LF();
  // **************** NanaZip Modification Start ****************
  info += XZipLanguage::Text(L"原文件： ", L"Source: ");
  // **************** NanaZip Modification End ****************
  info += _currentFolderPrefix;

  // **************** NanaZip Modification Start ****************
  const unsigned previewCount = CopyInfoPreviewCount(indices.Size());
  for (i = 0; i < previewCount; i++)
  // **************** NanaZip Modification End ****************
  {
    info.Add_LF();
    info += "  ";
    int index = indices[i];
    info += GetItemRelPath(index);
    if (IsItem_Folder(index))
      info.Add_PathSepar();
  }
  if (i != indices.Size())
  {
    info.Add_LF();
    info += "  ...";
  }
  return info;
}

bool IsCorrectFsName(const UString &name);



/* Returns true, if path is path that can be used as path for File System functions
*/

/*
static bool IsFsPath(const FString &path)
{
  if (!IsAbsolutePath(path))
    return false;
  unsigned prefixSize = GetRootPrefixSize(path);
}
*/

void CApp::OnCopy(bool move, bool copyToSame, int srcPanelIndex)
{
  unsigned destPanelIndex = (NumPanels <= 1) ? srcPanelIndex : (1 - srcPanelIndex);
  CPanel &srcPanel = Panels[srcPanelIndex];
  CPanel &destPanel = Panels[destPanelIndex];

  CPanel::CDisableTimerProcessing disableTimerProcessing1(destPanel);
  CPanel::CDisableTimerProcessing disableTimerProcessing2(srcPanel);

  if (move)
  {
    if (!srcPanel.CheckBeforeUpdate(IDS_MOVE))
      return;
  }
  else if (!srcPanel.DoesItSupportOperations())
  {
    srcPanel.MessageBox_Error_UnsupportOperation();
    return;
  }

  CRecordVector<UInt32> indices;
  UString destPath;
  bool useDestPanel = false;

  {
    if (copyToSame)
    {
      int focusedItem = srcPanel._listView.GetFocusedItem();
      if (focusedItem < 0)
        return;
      int realIndex = srcPanel.GetRealItemIndex(focusedItem);
      if (realIndex == kParentIndex)
        return;
      indices.Add(realIndex);
      destPath = srcPanel.GetItemName(realIndex);
    }
    else
    {
      srcPanel.GetOperatedIndicesSmart(indices);
      if (indices.Size() == 0)
        return;
      destPath = destPanel.GetFsPath();
      if (NumPanels == 1)
        Reduce_Path_To_RealFileSystemPath(destPath);
    }
  }

  UStringVector copyFolders;
  ReadCopyHistory(copyFolders);

  bool useFullItemPaths = srcPanel.Is_IO_FS_Folder(); // maybe we need flat also here ??

  {
    CCopyDialog copyDialog;

    copyDialog.Strings = copyFolders;
    copyDialog.Value = destPath;
    LangString(move ? IDS_MOVE : IDS_COPY, copyDialog.Title);
    LangString(move ? IDS_MOVE_TO : IDS_COPY_TO, copyDialog.Static);
    copyDialog.Info = srcPanel.GetItemsInfoString(indices);

    if (copyDialog.Create(srcPanel.GetParent()) != IDOK)
      return;

    destPath = copyDialog.Value;
  }

  {
    if (destPath.IsEmpty())
    {
      srcPanel.MessageBox_Error_UnsupportOperation();
      return;
    }

    UString correctName;
    if (!srcPanel.CorrectFsPath(destPath, correctName))
    {
      srcPanel.MessageBox_Error_HRESULT(E_INVALIDARG);
      return;
    }

    if (IsAbsolutePath(destPath))
      destPath.Empty();
    else
      destPath = srcPanel.GetFsPath();
    destPath += correctName;

    #if defined(_WIN32) && !defined(UNDER_CE)
    if (destPath.Len() > 0 && destPath[0] == '\\')
      if (destPath.Len() == 1 || destPath[1] != '\\')
      {
        srcPanel.MessageBox_Error_UnsupportOperation();
        return;
      }
    #endif

    bool possibleToUseDestPanel = false;

    if (CompareFileNames(destPath, destPanel.GetFsPath()) == 0)
    {
      if (NumPanels == 1 || CompareFileNames(destPath, srcPanel.GetFsPath()) == 0)
      {
        srcPanel.MessageBox_Error(L"Cannot copy files onto itself");
        return;
      }

      if (destPanel.DoesItSupportOperations())
        possibleToUseDestPanel = true;
    }

    bool destIsFsPath = false;

    if (possibleToUseDestPanel)
    {
      if (destPanel.IsFSFolder() || destPanel.IsAltStreamsFolder())
        destIsFsPath = true;
      else if (destPanel.IsFSDrivesFolder() || destPanel.IsRootFolder())
      {
        srcPanel.MessageBox_Error_UnsupportOperation();
        return;
      }
    }
    else
    {
      if (IsAltPathPrefix(us2fs(destPath)))
      {
        // we allow alt streams dest only to alt stream folder in second panel
        srcPanel.MessageBox_Error_UnsupportOperation();
        return;
        /*
        FString basePath = us2fs(destPath);
        basePath.DeleteBack();
        if (!DoesFileOrDirExist(basePath))
        {
          srcPanel.MessageBoxError2Lines(basePath, ERROR_FILE_NOT_FOUND); // GetLastError()
          return;
        }
        destIsFsPath = true;
        */
      }
      else
      {
        if (indices.Size() == 1 &&
          !destPath.IsEmpty() && !IS_PATH_SEPAR(destPath.Back()))
        {
          int pos = destPath.ReverseFind_PathSepar();
          if (pos < 0)
          {
            srcPanel.MessageBox_Error_UnsupportOperation();
            return;
          }
          {
            /*
            #ifdef _WIN32
            UString name = destPath.Ptr(pos + 1);
            if (name.Find(L':') >= 0)
            {
              srcPanel.MessageBox_Error_UnsupportOperation();
              return;
            }
            #endif
            */
            UString prefix = destPath.Left(pos + 1);
            if (!CreateComplexDir(us2fs(prefix)))
            {
              DWORD lastError = ::GetLastError();
              srcPanel.MessageBox_Error_2Lines_Message_HRESULT(prefix, lastError);
              return;
            }
          }
          // bool isFolder = srcPanael.IsItem_Folder(indices[0]);
        }
        else
        {
          NName::NormalizeDirPathPrefix(destPath);
          if (!CreateComplexDir(us2fs(destPath)))
          {
            DWORD lastError = ::GetLastError();
            srcPanel.MessageBox_Error_2Lines_Message_HRESULT(destPath, lastError);
            return;
          }
        }
        destIsFsPath = true;
      }
    }

    if (!destIsFsPath)
      useDestPanel = true;

    AddUniqueStringToHeadOfList(copyFolders, destPath);
    while (copyFolders.Size() > 20)
      copyFolders.DeleteBack();
    SaveCopyHistory(copyFolders);
  }

  bool useSrcPanel = !useDestPanel || !srcPanel.Is_IO_FS_Folder();

  bool useTemp = useSrcPanel && useDestPanel;
  if (useTemp && NumPanels == 1)
  {
    srcPanel.MessageBox_Error_UnsupportOperation();
    return;
  }

  CTempDir tempDirectory;
  FString tempDirPrefix;
  if (useTemp)
  {
    tempDirectory.Create(kTempDirPrefix);
    tempDirPrefix = tempDirectory.GetPath();
    NFile::NName::NormalizeDirPathPrefix(tempDirPrefix);
  }

  CSelectedState srcSelState;
  CSelectedState destSelState;
  srcPanel.SaveSelectedState(srcSelState);
  destPanel.SaveSelectedState(destSelState);

  CPanel::CDisableNotify disableNotify1(destPanel);
  CPanel::CDisableNotify disableNotify2(srcPanel);

  HRESULT result = S_OK;

  if (useSrcPanel)
  {
    CCopyToOptions options;
    options.folder = useTemp ? fs2us(tempDirPrefix) : destPath;
    options.moveMode = move;
    options.includeAltStreams = true;
    options.replaceAltStreamChars = false;
    options.showErrorMessages = true;

    result = srcPanel.CopyTo(options, indices, NULL);
  }

  if (result == S_OK && useDestPanel)
  {
    UStringVector filePaths;
    UString folderPrefix;

    if (useTemp)
      folderPrefix = fs2us(tempDirPrefix);
    else
      folderPrefix = srcPanel.GetFsPath();

    filePaths.ClearAndReserve(indices.Size());

    FOR_VECTOR (i, indices)
    {
      UInt32 index = indices[i];
      UString s;
      if (useFullItemPaths)
        s = srcPanel.GetItemRelPath2(index);
      else
        s = srcPanel.GetItemName_for_Copy(index);
      filePaths.AddInReserved(s);
    }

    result = destPanel.CopyFrom(move, folderPrefix, filePaths, true, 0);
  }

  if (result != S_OK)
  {
    // disableNotify1.Restore();
    // disableNotify2.Restore();
    // For Password:
    // srcPanel.SetFocusToList();
    // srcPanel.InvalidateList(NULL, true);

    if (result != E_ABORT)
      srcPanel.MessageBox_Error_HRESULT(result);
    // return;
  }

  RefreshTitleAlways();

  if (copyToSame || move)
  {
    srcPanel.RefreshListCtrl(srcSelState);
  }

  if (!copyToSame)
  {
    destPanel.RefreshListCtrl(destSelState);
    srcPanel.KillSelection();
  }

  disableNotify1.Restore();
  disableNotify2.Restore();
  srcPanel.SetFocusToList();
}

void CApp::OnSetSameFolder(int srcPanelIndex)
{
  if (NumPanels <= 1)
    return;
  const CPanel &srcPanel = Panels[srcPanelIndex];
  CPanel &destPanel = Panels[1 - srcPanelIndex];
  destPanel.BindToPathAndRefresh(srcPanel._currentFolderPrefix);
}

void CApp::OnSetSubFolder(int srcPanelIndex)
{
  if (NumPanels <= 1)
    return;
  const CPanel &srcPanel = Panels[srcPanelIndex];
  CPanel &destPanel = Panels[1 - srcPanelIndex];

  int focusedItem = srcPanel._listView.GetFocusedItem();
  if (focusedItem < 0)
    return;
  int realIndex = srcPanel.GetRealItemIndex(focusedItem);
  if (!srcPanel.IsItem_Folder(realIndex))
    return;

  // destPanel.BindToFolder(srcPanel._currentFolderPrefix + srcPanel.GetItemName(realIndex) + WCHAR_PATH_SEPARATOR);

  CMyComPtr<IFolderFolder> newFolder;
  if (realIndex == kParentIndex)
  {
    if (srcPanel._folder->BindToParentFolder(&newFolder) != S_OK)
      return;
    if (!newFolder)
    {
      {
        const UString parentPrefix = srcPanel.GetParentDirPrefix();
        COpenResult openRes;
        destPanel.BindToPath(parentPrefix, UString(), openRes);
      }
      destPanel.RefreshListCtrl();
      return;
    }
  }
  else
  {
    if (srcPanel._folder->BindToFolder(realIndex, &newFolder) != S_OK)
      return;
  }

  if (!newFolder)
    return;

  destPanel.CloseOpenFolders();
  destPanel.SetNewFolder(newFolder);
  destPanel.RefreshListCtrl();
}

/*
int CApp::GetFocusedPanelIndex() const
{
  return LastFocusedPanel;
  HWND hwnd = ::GetFocus();
  for (;;)
  {
    if (hwnd == 0)
      return 0;
    for (unsigned i = 0; i < kNumPanelsMax; i++)
    {
      if (PanelsCreated[i] &&
          ((HWND)Panels[i] == hwnd || Panels[i]._listView == hwnd))
        return i;
    }
    hwnd = GetParent(hwnd);
  }
}
*/

static UString g_ToolTipBuffer;
static CSysString g_ToolTipBufferSys;

void CApp::OnNotify(int /* ctrlID */, LPNMHDR pnmh)
{
  if (pnmh->code == TTN_GETDISPINFOW)
  {
    LPNMTTDISPINFOW info = (LPNMTTDISPINFOW)pnmh;
    info->hinst = NULL;
    g_ToolTipBuffer.Empty();
    SetButtonText((int)info->hdr.idFrom, g_ToolTipBuffer);
    if (!g_ToolTipBuffer.IsEmpty())
    {
      wcsncpy_s(info->szText, g_ToolTipBuffer.Ptr(), _countof(info->szText) - 1);
      info->lpszText = info->szText;
    }
    return;
  }
  if (pnmh->code == TTN_GETDISPINFOA)
  {
    LPNMTTDISPINFOA info = (LPNMTTDISPINFOA)pnmh;
    info->hinst = NULL;
    g_ToolTipBuffer.Empty();
    SetButtonText((int)info->hdr.idFrom, g_ToolTipBuffer);
    if (!g_ToolTipBuffer.IsEmpty())
    {
      int len = ::WideCharToMultiByte(CP_ACP, 0, g_ToolTipBuffer.Ptr(), -1, info->szText, (int)_countof(info->szText) - 1, NULL, NULL);
      if (len > 0)
        info->szText[len] = '\0';
      info->lpszText = info->szText;
    }
    return;
  }
}

// **************** NanaZip Modification Start ****************
void CApp::RefreshTitle(bool always)
{
  const UString title = L"xZip";
  if (!always && title == PrevTitle)
    return;
  PrevTitle = title;
  NWindows::MySetWindowText(_window, title);
}
// **************** NanaZip Modification End ****************

void CApp::RefreshTitlePanel(unsigned panelIndex, bool always)
{
  if (panelIndex != GetFocusedPanelIndex())
    return;
  RefreshTitle(always);
}

static void AddUniqueStringToHead(UStringVector &list, const UString &s)
{
  for (unsigned i = 0; i < list.Size();)
    if (s.IsEqualTo_NoCase(list[i]))
      list.Delete(i);
    else
      i++;
  list.Insert(0, s);
}


void CFolderHistory::Normalize()
{
  const unsigned kMaxSize = 100;
  if (Strings.Size() > kMaxSize)
    Strings.DeleteFrom(kMaxSize);
}

void CFolderHistory::AddString(const UString &s)
{
  NSynchronization::CCriticalSectionLock lock(_criticalSection);
  AddUniqueStringToHead(Strings, s);
  Normalize();
}
