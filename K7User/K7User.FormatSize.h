// **************** NanaZip Modification Start ****************
#pragma once
#include <string>
#include "K7User.SizeFormat.h"

namespace NanaZipDisplay
{
// Keep the existing string interface while sharing the same formatting policy
// as operation dialogs, status summaries and rates.
inline std::wstring Size(unsigned long long value)
{
  wchar_t text[64];
  NanaZipSizeFormat::FormatBytes(value, text, sizeof(text) / sizeof(text[0]));
  return text;
}
}
// **************** NanaZip Modification End ****************
