#pragma once

// **************** NanaZip Modification Start ****************
// Include after FileDir.h and FileName.h in the native Windows hosts.
namespace XZipFileCommit
{
inline HRESULT LastErrorResult()
{
  const DWORD error = ::GetLastError();
  return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
}

struct CFileSnapshot
{
  BY_HANDLE_FILE_INFORMATION Info = {};
  Int64 ChangeTime = 0;
};

inline HRESULT CaptureTarget(CFSTR path, CFileSnapshot &snapshot)
{
  NWindows::NFile::NIO::CInFile file;
  if (!file.Open_for_ReadAttributes(path, false) || !file.GetFileInformation(&snapshot.Info))
    return LastErrorResult();

  // Universal builds with SDK declarations for older Windows targets.
  struct CBasicInfo
  {
    LARGE_INTEGER CreationTime;
    LARGE_INTEGER LastAccessTime;
    LARGE_INTEGER LastWriteTime;
    LARGE_INTEGER ChangeTime;
    DWORD FileAttributes;
  } basic;
  using QueryFileInfo = BOOL (WINAPI *)(HANDLE, int, LPVOID, DWORD);
  static const auto query = reinterpret_cast<QueryFileInfo>(
      ::GetProcAddress(::GetModuleHandleW(L"kernel32.dll"), "GetFileInformationByHandleEx"));
  constexpr int kFileBasicInfo = 0;
  snapshot.ChangeTime = query && query(file.GetHandle(), kFileBasicInfo, &basic, sizeof(basic))
      ? basic.ChangeTime.QuadPart : 0;
  return S_OK;
}

inline const HRESULT kTargetChanged = HRESULT_FROM_WIN32(ERROR_REVISION_MISMATCH);

inline HRESULT CheckTarget(CFSTR path, const CFileSnapshot &expected)
{
  CFileSnapshot current;
  const HRESULT captured = CaptureTarget(path, current);
  if (captured == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ||
      captured == HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND))
    return kTargetChanged;
  if (captured != S_OK)
    return captured;
  const auto &a = expected.Info;
  const auto &b = current.Info;
  if (a.dwVolumeSerialNumber != b.dwVolumeSerialNumber ||
      a.nFileIndexHigh != b.nFileIndexHigh || a.nFileIndexLow != b.nFileIndexLow ||
      a.nFileSizeHigh != b.nFileSizeHigh || a.nFileSizeLow != b.nFileSizeLow ||
      a.dwFileAttributes != b.dwFileAttributes || expected.ChangeTime != current.ChangeTime ||
      ::CompareFileTime(&a.ftCreationTime, &b.ftCreationTime) != 0 ||
      ::CompareFileTime(&a.ftLastWriteTime, &b.ftLastWriteTime) != 0)
    return kTargetChanged;
  return S_OK;
}

inline FString SiblingPrefix(CFSTR destination)
{
  FString prefix;
  NWindows::NFile::NDir::GetOnlyDirPrefix(destination, prefix);
  prefix += FTEXT("xZip-");
  return prefix;
}

inline HRESULT ReserveSiblingFile(NWindows::NFile::NDir::CTempFile &stage, CFSTR destination)
{
  NWindows::NFile::NIO::COutFile file;
  if (!stage.Create(SiblingPrefix(destination), &file))
    return LastErrorResult();
  return file.Close() ? S_OK : LastErrorResult();
}

inline HRESULT Publish(CFSTR prepared, CFSTR destination, bool replace,
    const CFileSnapshot *expected = NULL)
{
  if (expected)
  {
    const HRESULT checked = CheckTarget(destination, *expected);
    if (checked != S_OK)
      return checked;
  }

  const DWORD flags = MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0);
  if (::MoveFileExW(fs2us(prepared), fs2us(destination), flags))
    return S_OK;
  const HRESULT result = LastErrorResult();
  #if defined(WIN_LONG_PATH) || defined(Z7_LONG_PATH)
  UString from, to;
  if (NWindows::NFile::NName::GetSuperPaths(prepared, destination, from, to, true))
  {
    if (expected)
    {
      const HRESULT checked = CheckTarget(destination, *expected);
      if (checked != S_OK)
        return checked;
    }
    return ::MoveFileExW(from, to, flags) ? S_OK : LastErrorResult();
  }
  #endif
  return result;
}

inline HRESULT PublishChecked(CFSTR prepared, CFSTR destination, const CFileSnapshot &expected)
{
  return Publish(prepared, destination, true, &expected);
}

inline HRESULT CopyIntoStage(CFSTR source, CFSTR stage,
    LPPROGRESS_ROUTINE progress = NULL, void *context = NULL)
{
  if (::CopyFileExW(fs2us(source), fs2us(stage), progress, context, NULL, 0))
    return S_OK;
  const HRESULT result = LastErrorResult();
  #if defined(WIN_LONG_PATH) || defined(Z7_LONG_PATH)
  UString from, to;
  if (result != HRESULT_FROM_WIN32(ERROR_REQUEST_ABORTED) &&
      NWindows::NFile::NName::GetSuperPaths(source, stage, from, to, true))
    return ::CopyFileExW(from, to, progress, context, NULL, 0) ? S_OK : LastErrorResult();
  #endif
  return result;
}

inline HRESULT ReplaceFrom(CFSTR prepared, CFSTR destination,
    LPPROGRESS_ROUTINE progress = NULL, void *context = NULL,
    const CFileSnapshot *expected = NULL)
{
  const HRESULT result = Publish(prepared, destination, true, expected);
  if (result != HRESULT_FROM_WIN32(ERROR_NOT_SAME_DEVICE))
    return result;

  // Keep both the old archive and the completed source until the local replacement.
  NWindows::NFile::NDir::CTempFile stage;
  const HRESULT reserved = ReserveSiblingFile(stage, destination);
  if (reserved != S_OK)
    return reserved;
  const HRESULT copied = CopyIntoStage(prepared, stage.GetPath(), progress, context);
  if (copied != S_OK)
    return copied;
  const HRESULT published = Publish(stage.GetPath(), destination, true, expected);
  if (published == S_OK)
  {
    stage.DisableDeleting();
    NWindows::NFile::NDir::DeleteFileAlways(prepared);
  }
  return published;
}
}
// **************** NanaZip Modification End ****************
