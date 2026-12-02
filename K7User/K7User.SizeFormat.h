// **************** NanaZip Modification Start ****************
#pragma once
#include <cstddef>
#include <cstdint>
#include <cwchar>

namespace NanaZipSizeFormat
{
// One display policy for file lists, totals and rates. Keep byte counters as
// integers; only presentation is scaled. Archive input syntax is unchanged.
inline void FormatBytes(std::uint64_t bytes, wchar_t *text, std::size_t capacity,
    bool perSecond = false)
{
  static const wchar_t *const units[] = { L"B", L"KB", L"MB", L"GB", L"TB", L"PB", L"EB" };
  unsigned unit = perSecond ? 1 : 0;
  std::uint64_t divisor = perSecond ? 1024 : 1;
  while (unit < 6 && bytes / divisor >= 1024)
  {
    divisor *= 1024;
    ++unit;
  }
  if (unit == 0)
  {
    ::swprintf_s(text, capacity, L"%llu B", static_cast<unsigned long long>(bytes));
    return;
  }
  if (perSecond && bytes != 0 && bytes / divisor == 0 && (bytes % divisor) * 10 < divisor)
  {
    ::swprintf_s(text, capacity, L"<0.1 %ls/s", units[unit]);
    return;
  }
  std::uint64_t whole = bytes / divisor;
  unsigned tenth = static_cast<unsigned>(((bytes % divisor) * 10 + divisor / 2) / divisor);
  if (tenth == 10)
  {
    tenth = 0;
    ++whole;
    if (whole == 1024 && unit < 6)
    {
      ++unit;
      whole = 1;
    }
  }
  ::swprintf_s(text, capacity, L"%llu.%u %ls%ls",
      static_cast<unsigned long long>(whole), tenth, units[unit], perSecond ? L"/s" : L"");
}
}
// **************** NanaZip Modification End ****************
