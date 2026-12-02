// **************** NanaZip Modification Start ****************
#pragma once
#include <Windows.h>
#pragma comment(lib, "advapi32.lib")

namespace XZipLanguage
{
enum Choice { System, Chinese, English };

inline Choice ReadChoice()
{
  HKEY key;
  if (::RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\NanaZip", 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
    return System;
  DWORD value = System, type = 0, size = sizeof(value);
  const LONG status = ::RegQueryValueExW(key, L"XZipUiLanguage", nullptr, &type,
      reinterpret_cast<BYTE *>(&value), &size);
  ::RegCloseKey(key);
  return status == ERROR_SUCCESS && type == REG_DWORD && size == sizeof(value) && value <= English
      ? static_cast<Choice>(value) : System;
}

inline bool UseChineseNow()
{
  const Choice choice = ReadChoice();
  return choice == Chinese || (choice == System &&
      PRIMARYLANGID(::GetUserDefaultUILanguage()) == LANG_CHINESE);
}

inline bool IsChinese()
{
  static const bool chinese = UseChineseNow();
  return chinese;
}

inline const wchar_t *Text(const wchar_t *chinese, const wchar_t *english)
{
  return IsChinese() ? chinese : english;
}

inline LONG SaveChoice(Choice choice)
{
  HKEY key;
  LONG status = ::RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\NanaZip", 0, nullptr, 0,
      KEY_SET_VALUE, nullptr, &key, nullptr);
  if (status == ERROR_SUCCESS)
  {
    const DWORD value = choice;
    status = ::RegSetValueExW(key, L"XZipUiLanguage", 0, REG_DWORD,
        reinterpret_cast<const BYTE *>(&value), sizeof(value));
    ::RegCloseKey(key);
  }
  return status;
}
}
// **************** NanaZip Modification End ****************
