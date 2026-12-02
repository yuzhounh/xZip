// Windows/Control/StatusBar.h

#ifndef __WINDOWS_CONTROL_STATUSBAR_H
#define __WINDOWS_CONTROL_STATUSBAR_H

#include "../Window.h"

namespace NWindows {
namespace NControl {

class CStatusBar: public NWindows::CWindow
{
public:
  bool Create(LONG style, LPCWSTR text, HWND hwndParent, UINT id)
  {
    _window = ::CreateWindowExW(0, STATUSCLASSNAMEW, text,
        (DWORD)style, 0, 0, 0, 0, hwndParent, (HMENU)(UINT_PTR)id,
        (HINSTANCE)::GetWindowLongPtrW(hwndParent, GWLP_HINSTANCE), NULL);
    if (_window)
      ::SendMessageW(_window, CCM_SETUNICODEFORMAT, TRUE, 0);
    return (_window != NULL);
  }

  bool SetText(LPCWSTR text)
    { return CWindow::SetText(text); }
  bool SetText(unsigned index, LPCWSTR text, UINT type)
    { return _window ? LRESULTToBool(::SendMessageW(_window, SB_SETTEXTW, (WPARAM)(index | type), (LPARAM)(text ? text : L""))) : false; }
  bool SetText(unsigned index, LPCWSTR text)
    { return SetText(index, text, 0); }

  bool SetParts(unsigned numParts, const int *edgePostions)
    { return _window ? LRESULTToBool(::SendMessageW(_window, SB_SETPARTS, (WPARAM)numParts, (LPARAM)edgePostions)) : false; }
  void Simple(bool simple)
    { if (_window) ::SendMessageW(_window, SB_SIMPLE, BoolToBOOL(simple), 0); }
};

}}

#endif
