// App.cpp

#include "StdAfx.h"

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

#include <NanaZip.Modern.h>
#include <winrt/Windows.UI.Xaml.Hosting.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Media.h>
// **************** NanaZip Modification Start ****************
#include <winrt/Windows.UI.Xaml.Automation.h>
// **************** NanaZip Modification End ****************
#include <vector>
// Note: All HWND should belong to the same main window thread.
std::vector<HWND> g_K7ControlList;

using namespace NWindows;
using namespace NFile;
using namespace NDir;
using namespace NFind;
using namespace NName;

extern DWORD g_ComCtl32Version;
extern HINSTANCE g_hInstance;

// **************** NanaZip Modification Start ****************
extern HMENU g_MoreMenu;
// **************** NanaZip Modification End ****************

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

  // TODO: Implement address bar focus.

  // _app->Panels[newPanelIndex]._headerComboBox.SetFocus();
  // _app->Panels[newPanelIndex]._headerComboBox.ShowDropDown();
}


void CPanelCallbackImp::OnCopy(bool move, bool copyToSame) { _app->OnCopy(move, copyToSame, _index); }
// **************** NanaZip Modification Start ****************
bool CPanelCallbackImp::OnCopyOrExtract() {
    bool wantExtractAll = false;
    this->_app->OnCopy(false, false, this->_index, true, &wantExtractAll);
    return !wantExtractAll;
}
// **************** NanaZip Modification End ****************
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

// **************** NanaZip Modification Start ****************
static winrt::Windows::UI::Xaml::FrameworkElement g_ToolBarContent = nullptr;

// Applies the "menu bar" and "tool bar" view options. Both rows are independent:
// menu bar + tool bar, tool bar only, menu bar only, or neither.
void CApp::ApplyViewBars()
{
  CFmSettings st;
  st.Load();

  ShowMenuBar = st.ShowMenuBar;
  ShowToolBar = st.ShowToolBar;

  if (_window != 0)
  {
    HMENU Menu = ShowMenuBar ? g_MoreMenu : nullptr;
    if (::GetMenu(_window) != Menu)
    {
      ::SetMenu(_window, Menu);
      ::SetWindowPos(_window, nullptr, 0, 0, 0, 0,
          SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
          SWP_FRAMECHANGED);
      ::DrawMenuBar(_window);
    }
  }

  if (m_ToolBar)
  {
    // Move focus before hiding the island: hiding it can already clear focus.
    HWND FocusWindow = ::GetFocus();
    if (!ShowToolBar && (FocusWindow == m_ToolBar ||
        (FocusWindow && ::IsChild(m_ToolBar, FocusWindow))))
      SetFocusToLastItem();

    // The XAML address/status bars use this list for Tab navigation. A hidden
    // toolbar must not remain a focus stop (including Shift+Tab).
    for (auto Item = g_K7ControlList.begin(); Item != g_K7ControlList.end();)
    {
      if (*Item == m_ToolBar)
        Item = g_K7ControlList.erase(Item);
      else
        ++Item;
    }
    if (ShowToolBar)
      g_K7ControlList.insert(g_K7ControlList.begin(), m_ToolBar);

    ::ShowWindow(m_ToolBar, ShowToolBar ? SW_SHOW : SW_HIDE);
    // A hidden XAML island still composites its (transparent) surface, which
    // washes out the top of the panel. Collapse the content as well.
    if (g_ToolBarContent)
    {
      g_ToolBarContent.Visibility(ShowToolBar
          ? winrt::Windows::UI::Xaml::Visibility::Visible
          : winrt::Windows::UI::Xaml::Visibility::Collapsed);
      if (ShowToolBar)
      {
        // A toolbar hidden at startup realizes its command containers only when
        // shown later, after the startup retry timer has already expired.
        g_ToolBarContent.UpdateLayout();
        ::NanaZipCollapseToolBarMore();
      }
    }
  }

  MoveSubWindows();

  // Moving a panel between layouts does not repaint the list header reliably,
  // so refresh the panel contents after the bars changed.
  for (unsigned Index = 0; Index < kNumPanelsMax; ++Index)
  {
    if (Panels[Index].PanelCreated)
      ::RedrawWindow(Panels[Index], nullptr, nullptr,
          RDW_INVALIDATE | RDW_ALLCHILDREN);
  }
}
// **************** NanaZip Modification End ****************

#ifndef ILC_COLOR32
#define ILC_COLOR32 0x0020
#endif

// **************** NanaZip Modification Start ****************
// This customization consumes NanaZip.Modern as a prebuilt runtime, so the "..."
// (More) command bar item and its separator are removed through the XAML object
// tree instead of the XAML source. The full menu is exposed as the menu bar or
// not at all, so the popup entry is never needed.
static bool g_MoreItemHidden = false;

static void CollapseMoreInVisualTree(
    winrt::Windows::UI::Xaml::DependencyObject const& Node)
{
    using winrt::Windows::UI::Xaml::Controls::AppBarButton;
    using winrt::Windows::UI::Xaml::Controls::AppBarSeparator;
    using winrt::Windows::UI::Xaml::Controls::Symbol;
    using winrt::Windows::UI::Xaml::Controls::SymbolIcon;
    using winrt::Windows::UI::Xaml::Media::VisualTreeHelper;
    using winrt::Windows::UI::Xaml::Visibility;

    int Count = VisualTreeHelper::GetChildrenCount(Node);
    for (int Index = 0; Index < Count; ++Index)
    {
        auto Child = VisualTreeHelper::GetChild(Node, Index);
        auto Button = Child.try_as<AppBarButton>();
        if (Button)
        {
            auto Icon = Button.Icon().try_as<SymbolIcon>();
            if (Icon && Icon.Symbol() == Symbol::More)
            {
                Button.Visibility(Visibility::Collapsed);
                g_MoreItemHidden = true;
                auto Parent = VisualTreeHelper::GetParent(Child);
                if (Parent)
                {
                    int Siblings = VisualTreeHelper::GetChildrenCount(Parent);
                    for (int Sibling = 1; Sibling < Siblings; ++Sibling)
                    {
                        if (VisualTreeHelper::GetChild(Parent, Sibling) == Child)
                        {
                            auto Previous = VisualTreeHelper::GetChild(Parent, Sibling - 1);
                            if (auto Separator = Previous.try_as<AppBarSeparator>())
                            {
                                Separator.Visibility(Visibility::Collapsed);
                            }
                            break;
                        }
                    }
                }
                return;
            }
        }
        ::CollapseMoreInVisualTree(Child);
        if (g_MoreItemHidden)
        {
            return;
        }
    }
}

bool NanaZipCollapseToolBarMore()
{
    if (g_MoreItemHidden || !g_ToolBarContent)
    {
        return true;
    }
    ::CollapseMoreInVisualTree(g_ToolBarContent);
    return g_MoreItemHidden;
}

static winrt::Windows::UI::Xaml::Controls::CommandBar FindMainToolBarCommandBar(
    winrt::Windows::UI::Xaml::DependencyObject const& Node)
{
    using winrt::Windows::UI::Xaml::Controls::CommandBar;
    using winrt::Windows::UI::Xaml::Controls::ContentControl;
    using winrt::Windows::UI::Xaml::Controls::Panel;

    if (!Node)
    {
        return nullptr;
    }
    if (auto Bar = Node.try_as<CommandBar>())
    {
        return Bar;
    }
    if (auto Element = Node.try_as<Panel>())
    {
        for (auto const& Child : Element.Children())
        {
            CommandBar Bar = ::FindMainToolBarCommandBar(Child);
            if (Bar)
            {
                return Bar;
            }
        }
    }
    if (auto Element = Node.try_as<ContentControl>())
    {
        if (auto Inner = Element.Content())
        {
            return ::FindMainToolBarCommandBar(
                Inner.try_as<winrt::Windows::UI::Xaml::DependencyObject>());
        }
    }
    return nullptr;
}

static void HideMainToolBarMoreItems(
    winrt::Windows::UI::Xaml::FrameworkElement const& ToolBarContent)
{
    using winrt::Windows::UI::Xaml::Controls::AppBarButton;
    using winrt::Windows::UI::Xaml::Controls::AppBarSeparator;
    using winrt::Windows::UI::Xaml::Controls::CommandBar;
    using winrt::Windows::UI::Xaml::Controls::Symbol;
    using winrt::Windows::UI::Xaml::Controls::SymbolIcon;
    using winrt::Windows::UI::Xaml::Visibility;

    try
    {
        CommandBar Bar = ::FindMainToolBarCommandBar(ToolBarContent);
        if (!Bar)
        {
            return;
        }

        auto Items = Bar.PrimaryCommands();
        for (UINT32 Index = Items.Size(); Index > 0; --Index)
        {
            auto Button = Items.GetAt(Index - 1).try_as<AppBarButton>();
            if (!Button)
            {
                continue;
            }
            auto Icon = Button.Icon().try_as<SymbolIcon>();
            if (!Icon || Icon.Symbol() != Symbol::More)
            {
                continue;
            }
            Button.Visibility(Visibility::Collapsed);
            g_MoreItemHidden = true;
            if (Index >= 2)
            {
                auto Separator = Items.GetAt(Index - 2).try_as<AppBarSeparator>();
                if (Separator)
                {
                    Separator.Visibility(Visibility::Collapsed);
                }
            }
            break;
        }
    }
    catch (...)
    {
        // The command bar may not be realized yet; the retry timer tries again.
    }
}

// One step of the delayed view-bar setup, driven by the retry timer started in
// CApp::Create(): the window menu can only be attached and the command bar item
// containers can only be reached after the window exists. Returns false when
// the timer is no longer needed.
static unsigned g_ViewBarsRetries = 0;

bool NanaZipTickViewBars(HWND Window)
{
    if (g_ViewBarsRetries == 0)
    {
        g_App.ApplyViewBars();
    }
    const bool ToolBarDone = ::NanaZipCollapseToolBarMore();
    const bool MenuDone = ((::GetMenu(Window) != nullptr) == g_App.ShowMenuBar);
    if (ToolBarDone && MenuDone)
    {
        return false;
    }
    return ++g_ViewBarsRetries <= 40;
}
// **************** NanaZip Modification End ****************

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

  UINT DpiValue = ::GetDpiForWindow(hwnd);
  int ToolBarControlHeight = ::MulDiv(48, DpiValue, USER_DEFAULT_SCREEN_DPI);

  RECT ClientRect = {};
  ::GetClientRect(hwnd, &ClientRect);

  this->m_ToolBar = ::CreateWindowExW(
      WS_EX_NOREDIRECTIONBITMAP,
      L"Mile.Xaml.ContentWindow",
      nullptr,
      WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
      0,
      0,
      ClientRect.right - ClientRect.left,
      ToolBarControlHeight,
      hwnd,
      nullptr,
      nullptr,
      ::K7ModernCreateMainWindowToolBarPage(hwnd, g_MoreMenu));

  g_K7ControlList.insert(g_K7ControlList.begin(), this->m_ToolBar);

  {
      using winrt::Windows::UI::Xaml::Hosting::DesktopWindowXamlSource;
      using winrt::Windows::UI::Xaml::Hosting::DesktopWindowXamlSourceTakeFocusRequestedEventArgs;
      using winrt::Windows::UI::Xaml::Hosting::XamlSourceFocusNavigationReason;
      using winrt::Windows::UI::Xaml::Input::KeyboardNavigationMode;

      DesktopWindowXamlSource XamlSource = nullptr;
      winrt::copy_from_abi(
          XamlSource,
          ::GetPropW(this->m_ToolBar, L"XamlWindowSource"));

      XamlSource.Content().TabFocusNavigation(KeyboardNavigationMode::Local);

      // Hide the sponsorship action in this personal customization.
      auto ToolBarContent = XamlSource.Content().try_as<winrt::Windows::UI::Xaml::FrameworkElement>();
      if (ToolBarContent)
      {
          auto SponsorButton = ToolBarContent.FindName(L"SponsorButton")
              .try_as<winrt::Windows::UI::Xaml::FrameworkElement>();
          if (SponsorButton)
              SponsorButton.Visibility(winrt::Windows::UI::Xaml::Visibility::Collapsed);

          // **************** NanaZip Modification Start ****************
          const wchar_t *HiddenButtons[] = {
              L"TestButton", L"InfoButton", L"BenchmarkButton", L"AboutButton" };
          for (const wchar_t *Name : HiddenButtons)
          {
              auto Button = ToolBarContent.FindName(Name)
                  .try_as<winrt::Windows::UI::Xaml::FrameworkElement>();
              if (Button)
                  Button.Visibility(winrt::Windows::UI::Xaml::Visibility::Collapsed);
          }

          auto SetButtonLabel = [](auto const& Button, const wchar_t *Label)
          {
              Button.Label(Label);
              winrt::Windows::UI::Xaml::Automation::AutomationProperties::SetName(
                  Button, Label);
              winrt::Windows::UI::Xaml::Controls::ToolTipService::SetToolTip(
                  Button, winrt::box_value(winrt::hstring(Label)));
          };
          if (auto Settings = ToolBarContent.FindName(L"OptionsButton")
              .try_as<winrt::Windows::UI::Xaml::Controls::AppBarButton>())
              SetButtonLabel(Settings, L"设置");

          // All six commands use the same system icon font and 20-DIP size.
          // Extract uses a down/tray arrow; Move uses a target-folder arrow.
          const wchar_t *IconButtons[] = {
              L"AddButton", L"ExtractButton", L"CopyButton",
              L"MoveButton", L"DeleteButton", L"OptionsButton" };
          const wchar_t *IconGlyphs[] = {
              L"\xE710", L"\xE896", L"\xE8C8", L"\xE8DE", L"\xE74D", L"\xE713" };
          const wchar_t *IconFont = L"Segoe MDL2 Assets";
          wchar_t FontPath[MAX_PATH] = {};
          const UINT FontPathLength = ::GetWindowsDirectoryW(FontPath, ARRAY_SIZE(FontPath));
          if (FontPathLength && FontPathLength + 23 < ARRAY_SIZE(FontPath))
          {
              wcscat_s(FontPath, L"\\Fonts\\SegoeIcons.ttf");
              if (::GetFileAttributesW(FontPath) != INVALID_FILE_ATTRIBUTES)
                  IconFont = L"Segoe Fluent Icons";
          }
          for (unsigned Index = 0; Index < ARRAY_SIZE(IconButtons); ++Index)
          {
              auto Button = ToolBarContent.FindName(IconButtons[Index])
                  .try_as<winrt::Windows::UI::Xaml::Controls::AppBarButton>();
              if (!Button)
                  continue;
              winrt::Windows::UI::Xaml::Controls::FontIcon Icon;
              Icon.FontFamily(winrt::Windows::UI::Xaml::Media::FontFamily(IconFont));
              Icon.FontSize(20);
              Icon.Glyph(IconGlyphs[Index]);
              Button.Content(nullptr);
              Button.Icon(Icon);
              // The SunValley template otherwise insets its background by
              // 2,6,2,6 DIPs and offsets the icon toward the bottom. Override
              // only these resources so the native states and focus visuals stay.
              auto Resources = Button.Resources();
              const auto NoMargin = winrt::box_value(
                  winrt::Windows::UI::Xaml::Thickness{0, 0, 0, 0});
              const auto IconMargin = winrt::box_value(
                  winrt::Windows::UI::Xaml::Thickness{0, 10, 0, 10});
              Resources.Insert(winrt::box_value(L"AppBarButtonInnerBorderMargin"), NoMargin);
              Resources.Insert(winrt::box_value(L"AppBarButtonInnerBorderCompactMargin"), NoMargin);
              Resources.Insert(winrt::box_value(L"AppBarButtonContentViewboxCollapsedMargin"), IconMargin);
              Resources.Insert(winrt::box_value(L"AppBarButtonContentViewboxCompactMargin"), IconMargin);
              Resources.Insert(winrt::box_value(L"AppBarThemeCompactHeight"), winrt::box_value(40.0));
              Resources.Insert(winrt::box_value(L"AppBarButtonContentHeight"), winrt::box_value(20.0));
              // Square background and hit area in the existing 48-DIP slot.
              Button.MinWidth(0);
              Button.MinHeight(0);
              Button.Width(40);
              Button.Height(40);
              Button.Margin({4, 4, 4, 4});
              Button.VerticalAlignment(winrt::Windows::UI::Xaml::VerticalAlignment::Center);
              Button.CornerRadius({4, 4, 4, 4});
              // The island can already have realized the template. Recreate it
              // once so its theme resources resolve against the local overrides.
              auto Template = Button.Template();
              Button.Template(nullptr);
              Button.Template(Template);
              Button.ApplyTemplate();
              Button.IsEnabled(Index == 5); // Selection state is applied when the panel is ready.
              if (Index == 3)
                  SetButtonLabel(Button, L"移动到…");
          }

          // The popup menu entry is superseded by the optional menu bar.
          ::g_ToolBarContent = ToolBarContent;
          ::HideMainToolBarMoreItems(ToolBarContent);
          if (!::g_MoreItemHidden)
          {
              ToolBarContent.UpdateLayout();
              ::CollapseMoreInVisualTree(ToolBarContent);
          }
          // **************** NanaZip Modification End ****************
      }

      XamlSource.TakeFocusRequested(
          [this](
              DesktopWindowXamlSource const& sender,
              DesktopWindowXamlSourceTakeFocusRequestedEventArgs const& e)
      {
          UNREFERENCED_PARAMETER(sender);
          XamlSourceFocusNavigationReason Reason = e.Request().Reason();
          switch (Reason)
          {
          case XamlSourceFocusNavigationReason::First:
          case XamlSourceFocusNavigationReason::Last:
          {
              std::size_t Count = g_K7ControlList.size();
              std::size_t Index = static_cast<std::size_t>(-1);
              for (size_t i = 0; i < Count; ++i)
              {
                  if (this->m_ToolBar == g_K7ControlList[i])
                  {
                      Index = i;
                      break;
                  }
              }
              if (static_cast<std::size_t>(-1) != Index)
              {
                  std::size_t NextIndex = (XamlSourceFocusNavigationReason::Last == Reason)
                      ? ((Index == 0) ? (Count - 1) : (Index - 1))
                      : ((Index + 1) % Count);
                  ::SetFocus(g_K7ControlList[NextIndex]);
              }
              break;
          }
          default:
              break;
          }
      });
  }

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

  ApplyViewBars();

  // **************** NanaZip Modification Start ****************
  // The command bar realizes its item containers and the window menu becomes
  // attachable only after this window has been created, so retry briefly.
  g_ViewBarsRetries = 0;
  ::SetTimer(hwnd, 0x4E5A, 100, nullptr);
  // **************** NanaZip Modification End ****************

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
extern UString ConvertSizeToStringWithUnit(UInt64 value);

static void AddSizeValue(UString &s, UInt64 size)
{
  s += ConvertSizeToStringWithUnit(size);
}
// **************** NanaZip Modification End ****************

void AddValuePair2(UString &s, UINT resourceID, UInt64 num, UInt64 size);
void AddValuePair2(UString &s, UINT resourceID, UInt64 num, UInt64 size)
{
  if (num == 0)
    return;
  AddLangString(s, resourceID);
  s += ": ";
  s += ConvertSizeToString(num);

  if (size != (UInt64)(Int64)-1)
  {
    s += "    ( ";
    AddSizeValue(s, size);
    s += " )";
  }
  s.Add_LF();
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

  // **************** NanaZip Modification Start ****************
  // Count and size are shown on separate, aligned rows; the path block gets a
  // label of its own.
  AddValuePair2(info, IDS_PROP_FOLDERS, numDirs, foldersSize);
  {
    UString countText;
    countText += ConvertSizeToString(numFiles);
    AddLangString(info, IDS_PROP_FILES);
    info += ": ";
    info += countText;
    info.Add_LF();
    if (filesSize != (UInt64)(Int64)-1)
    {
      info += (PRIMARYLANGID(::GetUserDefaultUILanguage()) == LANG_CHINESE)
          ? L"\u6587\u4EF6\u5927\u5C0F" : L"File size";
      info += ": ";
      AddSizeValue(info, filesSize);
      info.Add_LF();
    }
  }
  info.Add_LF();
  info += (PRIMARYLANGID(::GetUserDefaultUILanguage()) == LANG_CHINESE)
      ? L"\u6E90\u6587\u4EF6" : L"Source";
  info += ": ";
  info += _currentFolderPrefix;
  // **************** NanaZip Modification End ****************

  for (i = 0; i < indices.Size() && (int)i < (int)kCopyDialog_NumInfoLines - 6; i++)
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

// **************** NanaZip Modification Start ****************
//void CApp::OnCopy(bool move, bool copyToSame, int srcPanelIndex)
void CApp::OnCopy(
    bool move,
    bool copyToSame,
    int srcPanelIndex,
    bool showExtractAll,
    bool *wantExtractAll)
// **************** NanaZip Modification End ****************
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

    // **************** NanaZip Modification Start ****************
    if (showExtractAll)
    {
        copyDialog.m_ShowExtractAll = true;
    }
    // **************** NanaZip Modification End ****************
    copyDialog.Strings = copyFolders;
    copyDialog.Value = destPath;
    LangString(move ? IDS_MOVE : IDS_COPY, copyDialog.Title);
    LangString(move ? IDS_MOVE_TO : IDS_COPY_TO, copyDialog.Static);
    copyDialog.Info = srcPanel.GetItemsInfoString(indices);

    // **************** NanaZip Modification Start ****************
    // if (copyDialog.Create(srcPanel.GetParent()) != IDOK)
    // return;
    INT_PTR result = copyDialog.Create(srcPanel.GetParent());
    if (result != IDOK)
    {
        if (wantExtractAll)
        {
            *wantExtractAll = result == IDRETRY;
        }
        return;
    }
    // **************** NanaZip Modification End ****************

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

void CApp::OnNotify(int /* ctrlID */, LPNMHDR /*pnmh*/)
{

}

void CApp::RefreshTitle(bool always)
{
  // **************** NanaZip Modification Start ****************
  UpdateToolBarState();
  const UString path = L"xZip";
  // **************** NanaZip Modification End ****************
  if (!always && path == PrevTitle)
    return;
  PrevTitle = path;
  NWindows::MySetWindowText(_window, path);
}

void CApp::RefreshTitlePanel(unsigned panelIndex, bool always)
{
  if (panelIndex != GetFocusedPanelIndex())
    return;
  RefreshTitle(always);
}

// **************** NanaZip Modification Start ****************
void CApp::UpdateToolBarState(const CRecordVector<UInt32> *selectedIndices)
{
  if (!g_ToolBarContent)
    return;

  bool canAdd = false;
  bool canExtract = false;
  bool canCopy = false;
  bool canUpdateSelection = false;
  CPanel &panel = GetFocusedPanel();
  if (panel.PanelCreated && panel._folder)
  {
    CRecordVector<UInt32> selection;
    if (!selectedIndices)
    {
      panel.GetOperatedItemIndices(selection);
      selectedIndices = &selection;
    }
    // A folder switch can refresh the title before the old list selection has
    // been replaced. Never query properties through those stale item indices.
    UInt32 itemCount = 0;
    bool hasSelection = !selectedIndices->IsEmpty() &&
        panel._folder->GetNumberOfItems(&itemCount) == S_OK;
    FOR_VECTOR (i, *selectedIndices)
      if ((*selectedIndices)[i] >= itemCount)
        hasSelection = false;
    const bool supportsOperations = panel.DoesItSupportOperations();
    const bool writable = supportsOperations && !panel.IsThereReadOnlyFolder();
    const bool insideArchive = !panel._parentFolders.IsEmpty();

    // Explicit selection prevents Copy/Move from falling back to the whole list.
    canCopy = hasSelection && supportsOperations;
    canUpdateSelection = hasSelection && writable;
    canAdd = (panel.Is_IO_FS_Folder() && hasSelection) ||
        (panel.IsArcFolder() && panel._parentFolders.Size() == 1 && writable);
    if (insideArchive && supportsOperations)
    {
      UInt32 itemCount = 0;
      canExtract = hasSelection ||
          (panel._folder->GetNumberOfItems(&itemCount) == S_OK && itemCount != 0);
    }
    else if (!insideArchive && hasSelection)
      canExtract = panel.CanTestArchives(*selectedIndices);
  }

  const wchar_t *names[] = {
      L"AddButton", L"ExtractButton", L"CopyButton",
      L"MoveButton", L"DeleteButton", L"OptionsButton" };
  const bool enabled[] = {
      canAdd, canExtract, canCopy, canUpdateSelection, canUpdateSelection, true };
  for (unsigned i = 0; i < ARRAY_SIZE(names); ++i)
  {
    auto button = g_ToolBarContent.FindName(names[i])
        .try_as<winrt::Windows::UI::Xaml::Controls::AppBarButton>();
    if (button && button.IsEnabled() != enabled[i])
      button.IsEnabled(enabled[i]);
  }
}
// **************** NanaZip Modification End ****************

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
