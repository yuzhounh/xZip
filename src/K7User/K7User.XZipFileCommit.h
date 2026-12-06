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

inline HRESULT Publish(CFSTR prepared, CFSTR destination, bool replace)
{
  const DWORD flags = MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0);
  if (::MoveFileExW(fs2us(prepared), fs2us(destination), flags))
    return S_OK;
  const HRESULT result = LastErrorResult();
  #if defined(WIN_LONG_PATH) || defined(Z7_LONG_PATH)
  UString from, to;
  if (NWindows::NFile::NName::GetSuperPaths(prepared, destination, from, to, true))
    return ::MoveFileExW(from, to, flags) ? S_OK : LastErrorResult();
  #endif
  return result;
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
    LPPROGRESS_ROUTINE progress = NULL, void *context = NULL)
{
  const HRESULT result = Publish(prepared, destination, true);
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
  const HRESULT published = Publish(stage.GetPath(), destination, true);
  if (published == S_OK)
  {
    stage.DisableDeleting();
    NWindows::NFile::NDir::DeleteFileAlways(prepared);
  }
  return published;
}
}
// **************** NanaZip Modification End ****************
