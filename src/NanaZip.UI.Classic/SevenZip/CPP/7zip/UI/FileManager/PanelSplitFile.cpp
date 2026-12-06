// PanelSplitFile.cpp

#include "StdAfx.h"
#include "../../../Common/MyWindows.h"
#include <K7User.XZipLanguage.h>

// **************** NanaZip Modification Start ****************
#include <cstring>
#include <K7User.XZipSha256.h>
#include "../../../../C/CpuArch.h"
#include "../../../Common/StringToInt.h"
// **************** NanaZip Modification End ****************

#include "../../../Common/IntToString.h"

#include "../../../Windows/ErrorMsg.h"
#include "../../../Windows/FileName.h"

#include "../GUI/ExtractRes.h"

#include "resource.h"

#include "App.h"
#include "CopyDialog.h"
#include "FormatUtils.h"
#include "LangUtils.h"
#include "SplitDialog.h"
#include "SplitUtils.h"

#include "PropertyNameRes.h"

using namespace NWindows;
using namespace NFile;
using namespace NDir;

static const char * const g_Message_FileWriteError = "File write error";

struct CVolSeqName
{
  UString UnchangedPart;
  UString ChangedPart;
  CVolSeqName(): ChangedPart("000") {};

  void SetNumDigits(UInt64 numVolumes)
  {
    ChangedPart = "000";
    while (numVolumes > 999)
    {
      numVolumes /= 10;
      ChangedPart += '0';
    }
  }

  bool ParseName(const UString &name)
  {
    if (name.Len() < 2)
      return false;
    if (name.Back() != L'1' || name[name.Len() - 2] != L'0')
      return false;

    unsigned pos = name.Len() - 2;
    for (; pos > 0 && name[pos - 1] == '0'; pos--);
    UnchangedPart.SetFrom(name, pos);
    ChangedPart = name.Ptr(pos);
    return true;
  }

  UString GetNextName();
};


UString CVolSeqName::GetNextName()
{
  for (int i = (int)ChangedPart.Len() - 1; i >= 0; i--)
  {
    wchar_t c = ChangedPart[i];
    if (c != L'9')
    {
      ChangedPart.ReplaceOneCharAtPos(i, (wchar_t)(c + 1));
      break;
    }
    ChangedPart.ReplaceOneCharAtPos(i, L'0');
    if (i == 0)
      ChangedPart.InsertAtFront(L'1');
  }
  return UnchangedPart + ChangedPart;
}

class CThreadSplit: public CProgressThreadVirt
{
  HRESULT ProcessVirt();
public:
  FString FilePath;
  FString VolBasePath;
  UInt64 NumVolumes;
  CRecordVector<UInt64> VolumeSizes;
};


// **************** NanaZip Modification Start ****************
static const UInt32 kBufSize = (1 << 20);
static const wchar_t kSplitInfoSuffix[] = L".xzip-split";
static const wchar_t kSplitPartialSuffix[] = L".partial";
static const unsigned kMaxSplitPartialAttempt = 999;
// All versions start with the signature, part count and total byte count.
// Version 3 adds a byte count and SHA-256 for each part before the completion byte.
static const Byte kSplitVersionWithDigests = 3;
static const Byte kSplitInfoSignature[] = { 'x', 'Z', 'i', 'p', 'S', 'P', 'L', kSplitVersionWithDigests };
static const unsigned kSplitInfoSize = sizeof(kSplitInfoSignature) + 2 * sizeof(UInt64);
static const unsigned kSplitVolumeSize = sizeof(UInt64) + CXZipSha256::kSize;

struct CSplitInfo
{
  UInt64 NumVolumes;
  UInt64 TotalSize;
  bool Complete;
  bool HasDigests;
};

struct CSplitVolumeInfo
{
  UInt64 Size;
  Byte Digest[CXZipSha256::kSize];
};

static HRESULT ReadSplitBytes(NIO::CInFile &file, void *data, UInt32 size)
{
  UInt32 readSize;
  if (!file.Read(data, size, readSize))
    return GetLastError_noZero_HRESULT();
  return readSize == size ? S_OK : HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
}

static HRESULT ReadSplitInfo(NIO::CInFile &file, const FString &path, CSplitInfo &info)
{
  if (!file.Open(path))
  {
    const DWORD error = GetLastError();
    if (error == ERROR_FILE_NOT_FOUND)
      return S_FALSE;
    return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
  }

  alignas(UInt64) Byte data[kSplitInfoSize];
  RINOK(ReadSplitBytes(file, data, sizeof(data)))
  if (std::memcmp(data, kSplitInfoSignature, sizeof(kSplitInfoSignature) - 1) != 0)
    return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);

  info.NumVolumes = GetUi64(data + sizeof(kSplitInfoSignature));
  info.TotalSize = GetUi64(data + sizeof(kSplitInfoSignature) + sizeof(UInt64));
  if (info.NumVolumes < 2 || info.TotalSize < info.NumVolumes)
    return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);

  UInt64 length;
  if (!file.GetLength(length))
    return GetLastError_noZero_HRESULT();

  const Byte version = data[sizeof(kSplitInfoSignature) - 1];
  info.Complete = false;
  info.HasDigests = version == kSplitVersionWithDigests;
  if (version == 1 && length == kSplitInfoSize)
  {
    info.Complete = true;
    return S_OK;
  }

  UInt64 completeLength = kSplitInfoSize + 1;
  if (info.HasDigests)
  {
    const UInt64 maxFileSize = ((UInt64)1 << 63) - 1;
    if (info.NumVolumes > (maxFileSize - completeLength) / kSplitVolumeSize)
      return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
    completeLength += info.NumVolumes * kSplitVolumeSize;
  }
  else if (version != 2)
    return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);

  if (length < kSplitInfoSize || length > completeLength)
    return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
  if (length != completeLength)
    return S_OK;

  UInt64 position;
  if (!file.Seek(completeLength - 1, position))
    return GetLastError_noZero_HRESULT();
  Byte complete;
  RINOK(ReadSplitBytes(file, &complete, 1))
  if (complete != 1)
    return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
  if (info.HasDigests && !file.Seek(kSplitInfoSize, position))
    return GetLastError_noZero_HRESULT();
  info.Complete = true;
  return S_OK;
}

static HRESULT WriteSplitVolumeInfo(NIO::COutFile &file, const CSplitVolumeInfo &volume)
{
  alignas(UInt64) Byte data[kSplitVolumeSize];
  SetUi64(data, volume.Size);
  std::memcpy(data + sizeof(UInt64), volume.Digest, sizeof(volume.Digest));
  return file.WriteFull(data, sizeof(data)) ? S_OK : GetLastError_noZero_HRESULT();
}

static HRESULT ReadSplitVolumeInfo(NIO::CInFile &file, CSplitVolumeInfo &volume)
{
  alignas(UInt64) Byte data[kSplitVolumeSize];
  RINOK(ReadSplitBytes(file, data, sizeof(data)))
  volume.Size = GetUi64(data);
  std::memcpy(volume.Digest, data + sizeof(UInt64), sizeof(volume.Digest));
  return S_OK;
}

static HRESULT WriteSplitInfo(NIO::COutFile &file, UInt64 numVolumes, UInt64 totalSize)
{
  alignas(UInt64) Byte data[kSplitInfoSize];
  std::memcpy(data, kSplitInfoSignature, sizeof(kSplitInfoSignature));
  SetUi64(data + sizeof(kSplitInfoSignature), numVolumes);
  SetUi64(data + sizeof(kSplitInfoSignature) + sizeof(UInt64), totalSize);
  return file.WriteFull(data, sizeof(data)) ? S_OK : GetLastError_noZero_HRESULT();
}

static HRESULT FindExistingSplitPart(const FString &basePath, FString &conflict)
{
  const UString fullPath = fs2us(basePath);
  const unsigned leafOffset = (unsigned)(fullPath.ReverseFind_PathSepar() + 1);
  UString prefix = fullPath.Ptr(leafOffset);
  prefix += L'.';
  const FString directory = us2fs(fullPath.Left(leafOffset));
  NFind::CEnumerator enumerator;
  enumerator.SetDirPrefix(directory);
  for (;;)
  {
    NFind::CFileInfo part;
    bool found;
    if (!enumerator.Next(part, found))
      return GetLastError_noZero_HRESULT();
    if (!found)
      return S_OK;

    const UString name = fs2us(part.Name);
    if (!name.IsPrefixedBy_NoCase(prefix) || name.Len() - prefix.Len() < 2)
      continue;
    const wchar_t *suffix = name.Ptr(prefix.Len());
    while (*suffix >= L'0' && *suffix <= L'9')
      ++suffix;
    if (*suffix == 0)
    {
      conflict = directory + part.Name;
      return HRESULT_FROM_WIN32(ERROR_FILE_EXISTS);
    }
  }
}

HRESULT CThreadSplit::ProcessVirt()
{
  NIO::CInFile inFile;
  if (!inFile.Open(FilePath))
    return GetLastError_noZero_HRESULT();
  UInt64 length;
  if (!inFile.GetLength(length))
    return GetLastError_noZero_HRESULT();
  if (GetNumberOfVolumes(length, VolumeSizes) != NumVolumes)
  {
    AddErrorPath(FilePath);
    return HRESULT_FROM_WIN32(ERROR_FILE_INVALID);
  }

  CMyBuffer buffer;
  if (!buffer.Allocate(kBufSize))
    return E_OUTOFMEMORY;

  CVolSeqName seqName;
  seqName.SetNumDigits(NumVolumes);
  Sync.Set_NumBytesTotal(length);
  UInt64 pos = 0;
  UInt64 lastUpdate = 0;
  UInt64 numFiles = 0;
  unsigned volIndex = 0;
  CXZipSha256 hash;

  // Own the record before publishing any volume. Only this writer can complete it.
  FString conflictPath;
  const HRESULT preflight = FindExistingSplitPart(VolBasePath, conflictPath);
  if (preflight != S_OK)
  {
    AddErrorPath(conflictPath.IsEmpty() ? VolBasePath : conflictPath);
    return preflight;
  }
  RINOK(Sync.CheckStop());
  const FString infoPath = VolBasePath + us2fs(kSplitInfoSuffix);
  NIO::COutFile infoFile;
  if (!infoFile.Open(infoPath, 0, CREATE_NEW, FILE_ATTRIBUTE_NORMAL))
  {
    const HRESULT result = GetLastError_noZero_HRESULT();
    AddErrorPath(infoPath);
    return result;
  }
  struct CSplitRecordGuard
  {
    NIO::COutFile &File;
    const FString &Path;
    const UInt64 &Published;
    ~CSplitRecordGuard()
    {
      if (File.Close() && Published == 0)
        DeleteFileAlways(Path);
    }
  } record = { infoFile, infoPath, numFiles };
  const HRESULT initialRecord = WriteSplitInfo(infoFile, NumVolumes, length);
  if (initialRecord != S_OK || !::FlushFileBuffers(infoFile.GetHandle()))
  {
    const HRESULT result = initialRecord != S_OK ? initialRecord : GetLastError_noZero_HRESULT();
    AddErrorPath(infoPath);
    return result;
  }

  while (pos < length)
  {
    RINOK(Sync.CheckStop());
    const UInt64 volSize = VolumeSizes[volIndex];
    const UInt64 expectedSize = MyMin(volSize, length - pos);
    FString finalPath = VolBasePath;
    finalPath += '.';
    finalPath += us2fs(seqName.GetNextName());
    Sync.Set_FilePath(fs2us(finalPath));
    if (NFind::GetFileAttrib(finalPath) != INVALID_FILE_ATTRIBUTES)
    {
      AddErrorPath(finalPath);
      return HRESULT_FROM_WIN32(ERROR_FILE_EXISTS);
    }

    FString partialPath;
    NIO::COutFile out;
    for (unsigned attempt = 0;; ++attempt)
    {
      partialPath = finalPath;
      if (attempt)
      {
        UString suffix(L".");
        suffix.Add_UInt32(attempt);
        partialPath += us2fs(suffix);
      }
      partialPath += us2fs(kSplitPartialSuffix);
      if (out.Create(partialPath, false)) break;
      const DWORD error = GetLastError();
      if ((error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS) || attempt == kMaxSplitPartialAttempt)
      {
        AddErrorPath(partialPath);
        return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
      }
    }

    // Keep each file at its written length if reading, writing or cancellation interrupts it.
    struct CPartialReport
    {
      CThreadSplit &owner;
      const FString &path;
      bool finished = false;
      ~CPartialReport()
      {
        if (!finished)
          try { owner.AddErrorPath(path); } catch (...) {}
      }
    } partial = { *this, partialPath };

    if (!hash.Begin())
    {
      AddErrorPath(partialPath);
      return E_FAIL;
    }
    UInt64 written = 0;
    while (written < expectedSize)
    {
      RINOK(Sync.CheckStop());
      const UInt32 requested = (UInt32)MyMin((UInt64)kBufSize, expectedSize - written);
      UInt32 readSize;
      if (!inFile.Read(buffer, requested, readSize))
        return GetLastError_noZero_HRESULT();
      if (readSize == 0)
        return HRESULT_FROM_WIN32(ERROR_HANDLE_EOF);
      UInt32 writeSize;
      if (!out.Write(buffer, readSize, writeSize))
        return GetLastError_noZero_HRESULT();
      if (writeSize != readSize)
        return HRESULT_FROM_WIN32(ERROR_WRITE_FAULT);
      if (!hash.Update((Byte *)(void *)buffer, writeSize))
        return E_FAIL;
      written += writeSize;
      pos += writeSize;
      if (pos - lastUpdate >= ((UInt32)1 << 22))
      {
        RINOK(Sync.Set_NumBytesCur(pos));
        lastUpdate = pos;
      }
    }

    if (!out.Close())
      return GetLastError_noZero_HRESULT();
    RINOK(Sync.CheckStop());
    CSplitVolumeInfo volume = {};
    volume.Size = written;
    if (!hash.Finish(volume.Digest))
      return E_FAIL;
    const HRESULT recorded = WriteSplitVolumeInfo(infoFile, volume);
    if (recorded != S_OK)
    {
      AddErrorPath(infoPath);
      return recorded;
    }
    if (!MyMoveFile(partialPath, finalPath))
    {
      const HRESULT result = GetLastError_noZero_HRESULT();
      AddErrorPath(finalPath);
      return result;
    }
    partial.finished = true;
    Sync.Set_NumFilesCur(++numFiles);
    RINOK(Sync.Set_NumBytesCur(pos));
    lastUpdate = pos;
    if (volIndex + 1 < VolumeSizes.Size()) ++volIndex;
  }
  const Byte complete = 1;
  if (!infoFile.WriteFull(&complete, 1) || !::FlushFileBuffers(infoFile.GetHandle()) || !infoFile.Close())
  {
    const HRESULT result = GetLastError_noZero_HRESULT();
    AddErrorPath(infoPath);
    return result;
  }
  return S_OK;
}
// **************** NanaZip Modification End ****************

void CApp::Split()
{
  int srcPanelIndex = GetFocusedPanelIndex();
  CPanel &srcPanel = Panels[srcPanelIndex];
  if (!srcPanel.Is_IO_FS_Folder())
  {
    srcPanel.MessageBox_Error_UnsupportOperation();
    return;
  }
  CRecordVector<UInt32> indices;
  srcPanel.GetOperatedItemIndices(indices);
  if (indices.IsEmpty())
    return;
  if (indices.Size() != 1)
  {
    srcPanel.MessageBox_Error_LangID(IDS_SELECT_ONE_FILE);
    return;
  }
  int index = indices[0];
  if (srcPanel.IsItem_Folder(index))
  {
    srcPanel.MessageBox_Error_LangID(IDS_SELECT_ONE_FILE);
    return;
  }
  const UString itemName = srcPanel.GetItemName(index);

  UString srcPath = srcPanel.GetFsPath() + srcPanel.GetItemPrefix(index);
  UString path = srcPath;
  unsigned destPanelIndex = (NumPanels <= 1) ? srcPanelIndex : (1 - srcPanelIndex);
  CPanel &destPanel = Panels[destPanelIndex];
  if (NumPanels > 1)
    if (destPanel.IsFSFolder())
      path = destPanel.GetFsPath();
  CSplitDialog splitDialog;
  splitDialog.Path = path;
  if (splitDialog.Create(srcPanel.GetParent()) != IDOK)
    return;

  NFind::CFileInfo fileInfo;
  if (!fileInfo.Find(us2fs(srcPath + itemName)))
  {
    srcPanel.MessageBox_Error(L"Cannot find file");
    return;
  }
  if (fileInfo.Size <= splitDialog.VolumeSizes.Front())
  {
    srcPanel.MessageBox_Error_LangID(IDS_SPLIT_VOL_MUST_BE_SMALLER);
    return;
  }
  const UInt64 numVolumes = GetNumberOfVolumes(fileInfo.Size, splitDialog.VolumeSizes);
  if (numVolumes >= 100)
  {
    wchar_t s[32];
    ConvertUInt64ToString(numVolumes, s);
    if (::MessageBoxW(srcPanel, MyFormatNew(IDS_SPLIT_CONFIRM_MESSAGE, s),
        LangString(IDS_SPLIT_CONFIRM_TITLE),
        MB_YESNOCANCEL | MB_ICONQUESTION) != IDYES)
      return;
  }

  path = splitDialog.Path;
  NName::NormalizeDirPathPrefix(path);
  if (!CreateComplexDir(us2fs(path)))
  {
    DWORD lastError = ::GetLastError();
    srcPanel.MessageBox_Error_2Lines_Message_HRESULT(MyFormatNew(IDS_CANNOT_CREATE_FOLDER, path), lastError);
    return;
  }

  {
  CThreadSplit spliter;
  spliter.NumVolumes = numVolumes;

  CProgressDialog &progressDialog = spliter;

  UString progressWindowTitle ("xZip"); // LangString(IDS_APP_TITLE, 0x03000000);
  UString title = LangString(IDS_SPLITTING);

  progressDialog.ShowCompressionInfo = false;

  progressDialog.MainWindow = _window;
  progressDialog.MainTitle = progressWindowTitle;
  progressDialog.MainAddTitle = title;
  progressDialog.MainAddTitle.Add_Space();
  progressDialog.Sync.Set_TitleFileName(itemName);


  spliter.FilePath = us2fs(srcPath + itemName);
  spliter.VolBasePath = us2fs(path + srcPanel.GetItemName_for_Copy(index));
  spliter.VolumeSizes = splitDialog.VolumeSizes;

  // if (splitDialog.VolumeSizes.Size() == 0) return;

  // CPanel::CDisableTimerProcessing disableTimerProcessing1(srcPanel);
  // CPanel::CDisableTimerProcessing disableTimerProcessing2(destPanel);

  if (spliter.Create(title, _window) != 0)
    return;
  }
  RefreshTitleAlways();


  // disableNotify.Restore();
  // disableNotify.Restore();
  // srcPanel.SetFocusToList();
  // srcPanel.RefreshListCtrlSaveFocused();
}


class CThreadCombine: public CProgressThreadVirt
{
  HRESULT ProcessVirt();
public:
  FString InputDirPrefix;
  FStringVector Names;
  FString OutputPath;
  UInt64 TotalSize;
  // **************** NanaZip Modification Start ****************
  NIO::CInFile SplitRecord;
  FString SplitRecordPath;
  bool VerifyDigests = false;
  // **************** NanaZip Modification End ****************
};

HRESULT CThreadCombine::ProcessVirt()
{
  // **************** NanaZip Modification Start ****************
  CMyBuffer bufferObject;
  if (!bufferObject.Allocate(kBufSize))
    return E_OUTOFMEMORY;
  FString partialPath;
  NIO::COutFile outFile;
  // CREATE_NEW preserves both an existing final file and earlier partial runs.
  for (UInt32 attempt = 0;; ++attempt)
  {
    partialPath = OutputPath;
    if (attempt != 0)
    {
      UString suffix;
      suffix += L'.';
      suffix.Add_UInt32(attempt);
      partialPath += us2fs(suffix);
    }
    partialPath += FTEXT(".partial");
    if (outFile.Create(partialPath, false)) break;
    const DWORD error = GetLastError();
    if ((error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS) || attempt == 999)
    {
      AddErrorPath(partialPath);
      return HRESULT_FROM_WIN32(error);
    }
  }
  struct CPartialReport
  {
    CThreadCombine *Owner;
    const FString &Path;
    bool Committed;
    ~CPartialReport()
    {
      if (!Committed)
        try { Owner->AddErrorPath(Path); } catch (...) {}
    }
  } partialReport = { this, partialPath, false };
  // **************** NanaZip Modification End ****************

  CProgressSync &sync = Sync;
  sync.Set_NumBytesTotal(TotalSize);

  Byte *buffer = (Byte *)(void *)bufferObject;
  UInt64 pos = 0;
  CXZipSha256 hash;
  FOR_VECTOR (i, Names)
  {
    NIO::CInFile inFile;
    const FString nextName = InputDirPrefix + Names[i];
    if (!inFile.Open(nextName))
    {
      // **************** NanaZip Modification Start ****************
      const HRESULT res = HRESULT_FROM_WIN32(GetLastError());
      // **************** NanaZip Modification End ****************
      AddErrorPath(nextName);
      return res;
    }
    sync.Set_FilePath(fs2us(nextName));
    // **************** NanaZip Modification Start ****************
    UInt64 volumeSize = 0;
    CSplitVolumeInfo expected = {};
    if (VerifyDigests)
    {
      const HRESULT read = ReadSplitVolumeInfo(SplitRecord, expected);
      if (read != S_OK || expected.Size == 0 || expected.Size > TotalSize - pos)
      {
        AddErrorPath(SplitRecordPath);
        return read != S_OK ? read : HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
      }
      if (!hash.Begin())
      {
        AddErrorPath(nextName);
        return E_FAIL;
      }
    }
    // **************** NanaZip Modification End ****************
    for (;;)
    {
      UInt32 processedSize;
      if (!inFile.Read(buffer, kBufSize, processedSize))
      {
        // **************** NanaZip Modification Start ****************
        const HRESULT res = HRESULT_FROM_WIN32(GetLastError());
        // **************** NanaZip Modification End ****************
        AddErrorPath(nextName);
        return res;
      }
      if (processedSize == 0)
        break;
      // **************** NanaZip Modification Start ****************
      if (processedSize > TotalSize - pos || (VerifyDigests && processedSize > expected.Size - volumeSize))
      {
        AddErrorPath(nextName);
        return HRESULT_FROM_WIN32(ERROR_FILE_INVALID);
      }
      if (VerifyDigests && !hash.Update(buffer, processedSize))
      {
        AddErrorPath(nextName);
        return E_FAIL;
      }
      volumeSize += processedSize;
      // **************** NanaZip Modification End ****************
      UInt32 needSize = processedSize;
      if (!outFile.Write(buffer, needSize, processedSize))
      {
        // **************** NanaZip Modification Start ****************
        const HRESULT res = HRESULT_FROM_WIN32(GetLastError());
        // The scope report appends the retained partial output path.
        // **************** NanaZip Modification End ****************
        return res;
      }
      if (needSize != processedSize)
        throw g_Message_FileWriteError;
      pos += processedSize;
      RINOK(sync.Set_NumBytesCur(pos));
    }
    // **************** NanaZip Modification Start ****************
    if (VerifyDigests)
    {
      Byte digest[CXZipSha256::kSize];
      if (volumeSize != expected.Size || !hash.Finish(digest) ||
          std::memcmp(digest, expected.Digest, sizeof(digest)) != 0)
      {
        AddErrorPath(nextName);
        return HRESULT_FROM_WIN32(ERROR_CRC);
      }
    }
    // **************** NanaZip Modification End ****************
  }
  // **************** NanaZip Modification Start ****************
  if (pos != TotalSize)
    return HRESULT_FROM_WIN32(ERROR_FILE_INVALID);
  if (!outFile.Close()) return HRESULT_FROM_WIN32(GetLastError());
  RINOK(sync.CheckStop());
  // Same-directory rename never replaces a destination created during the run.
  if (!MyMoveFile(partialPath, OutputPath))
  {
    const DWORD error = GetLastError();
    AddErrorPath(OutputPath);
    return HRESULT_FROM_WIN32(error);
  }
  partialReport.Committed = true;
  // **************** NanaZip Modification End ****************
  return S_OK;
}

extern void AddValuePair2(UString &s, UINT resourceID, UInt64 num, UInt64 size);

static void AddInfoFileName(UString &dest, const UString &name)
{
  dest += "\n  ";
  dest += name;
}

// **************** NanaZip Modification Start ****************
struct CCombinePart
{
  UString Name;
  UString Base;
  UInt64 Number;
  UInt64 Size;
  unsigned NumDigits;
  bool IsDirectory;

  bool Parse(const UString &name)
  {
    unsigned pos = name.Len();
    while (pos != 0 && name[pos - 1] >= L'0' && name[pos - 1] <= L'9')
      --pos;
    NumDigits = name.Len() - pos;
    if (pos == 0 || NumDigits < 2)
      return false;
    Number = 0;
    for (unsigned i = pos; i < name.Len(); ++i)
    {
      const unsigned digit = name[i] - L'0';
      if (Number > ((UInt64)-1 - digit) / 10)
        return false;
      Number = Number * 10 + digit;
    }
    if (Number == 0)
      return false;
    Name = name;
    Base = name.Left(pos);
    Size = 0;
    IsDirectory = false;
    return true;
  }

  int Compare(const CCombinePart &other) const
  {
    return Number < other.Number ? -1 : (Number > other.Number ? 1 : 0);
  }
};

static UString CombinePartName(const UString &base, UInt64 number, unsigned numDigits)
{
  UString digits;
  digits.Add_UInt64(number);
  while (digits.Len() < numDigits)
    digits.InsertAtFront(L'0');
  return base + digits;
}

static bool IsUnfinishedCombinePart(const UString &name, const UString &base,
    unsigned numDigits, UInt64 finishedVolumes, UInt64 expectedVolumes)
{
  if (!name.IsPrefixedBy_NoCase(base))
    return false;

  const wchar_t *end;
  const UInt64 number = ConvertStringToUInt64(name.Ptr(base.Len()), &end);
  if (number <= finishedVolumes || number > expectedVolumes)
    return false;

  const UString volumeName = CombinePartName(base, number, numDigits);
  if (volumeName.Len() != (unsigned)(end - name.Ptr()) || !name.IsPrefixedBy_NoCase(volumeName))
    return false;

  if (StringsAreEqualNoCase(end, kSplitPartialSuffix))
    return true;
  if (*end != L'.' || end[1] < L'1' || end[1] > L'9')
    return false;

  // A second attempt can leave name.003.1.partial beside name.003.partial.
  const UInt64 attempt = ConvertStringToUInt64(end + 1, &end);
  return attempt >= 1 && attempt <= kMaxSplitPartialAttempt && StringsAreEqualNoCase(end, kSplitPartialSuffix);
}
// **************** NanaZip Modification End ****************

void CApp::Combine()
{
  int srcPanelIndex = GetFocusedPanelIndex();
  CPanel &srcPanel = Panels[srcPanelIndex];
  if (!srcPanel.IsFSFolder())
  {
    srcPanel.MessageBox_Error_LangID(IDS_OPERATION_IS_NOT_SUPPORTED);
    return;
  }
  CRecordVector<UInt32> indices;
  srcPanel.GetOperatedItemIndices(indices);
  // **************** NanaZip Modification Start ****************
  const bool autoDetect = indices.IsEmpty();
  UString srcPath = srcPanel.GetFsPath();
  UString base;
  if (!autoDetect)
    srcPath += srcPanel.GetItemPrefix(indices[0]);
  CObjectVector<CCombinePart> selectedParts;
  FOR_VECTOR (i, indices)
  {
    const UInt32 index = indices[i];
    if (srcPanel.IsItem_Folder(index))
    {
      srcPanel.MessageBox_Error_LangID(IDS_COMBINE_SELECT_ONE_FILE);
      return;
    }
    const UString name = srcPanel.GetItemName(index);
    const unsigned infoSuffixLen = ARRAY_SIZE(kSplitInfoSuffix) - 1;
    UString selectedBase;
    CCombinePart part;
    if (name.Len() > infoSuffixLen && StringsAreEqualNoCase(name.RightPtr(infoSuffixLen), kSplitInfoSuffix))
      selectedBase = name.Left(name.Len() - infoSuffixLen + 1); // Keep the dot before the part number.
    else if (part.Parse(name))
    {
      selectedBase = part.Base;
      selectedParts.Add(part);
    }
    else
    {
      srcPanel.MessageBox_Error(MyFormatNew(IDS_COMBINE_INVALID_PART, name));
      return;
    }
    if (!srcPath.IsEqualTo_NoCase(srcPanel.GetFsPath() + srcPanel.GetItemPrefix(index)) ||
        (!base.IsEmpty() && !selectedBase.IsEqualTo_NoCase(base)))
    {
      srcPanel.MessageBox_Error_LangID(IDS_COMBINE_MIXED_PARTS);
      return;
    }
    if (base.IsEmpty())
      base = selectedBase;
  }
  selectedParts.Sort();
  // **************** NanaZip Modification End ****************
  UString path = srcPath;
  unsigned destPanelIndex = (NumPanels <= 1) ? srcPanelIndex : (1 - srcPanelIndex);
  CPanel &destPanel = Panels[destPanelIndex];
  if (NumPanels > 1)
    if (destPanel.IsFSFolder())
      path = destPanel.GetFsPath();

  {
  CThreadCombine combiner;

  // **************** NanaZip Modification Start ****************
  // Scan the whole group instead of silently stopping at the first gap.
  CObjectVector<CCombinePart> parts;
  UStringVector partialNames;
  NFind::CEnumerator enumerator;
  enumerator.SetDirPrefix(us2fs(srcPath));
  for (;;)
  {
    NFind::CFileInfo fileInfo;
    bool found;
    if (!enumerator.Next(fileInfo, found))
    {
      const DWORD error = ::GetLastError();
      srcPanel.MessageBox_Error_2Lines_Message_HRESULT(
          MyFormatNew(IDS_COMBINE_CANT_READ_FOLDER, srcPath), error);
      return;
    }
    if (!found)
      break;
    const UString name = fs2us(fileInfo.Name);
    const unsigned partialSuffixLen = ARRAY_SIZE(kSplitPartialSuffix) - 1;
    if (!fileInfo.IsDir() && name.Len() > partialSuffixLen &&
        StringsAreEqualNoCase(name.RightPtr(partialSuffixLen), kSplitPartialSuffix))
    {
      partialNames.Add(name);
      continue;
    }
    CCombinePart part;
    if (!part.Parse(name))
      continue;
    if (autoDetect)
    {
      // Automatic discovery is limited to numbered extensions (.001, .002),
      // so ordinary names ending in a date are not treated as split groups.
      if (fileInfo.IsDir() || part.Base.Back() != L'.')
        continue;
      if (base.IsEmpty())
        base = part.Base;
      else if (!part.Base.IsEqualTo_NoCase(base))
      {
        srcPanel.MessageBox_Error_LangID(IDS_COMBINE_CHOOSE_GROUP);
        return;
      }
    }
    else if (!part.Base.IsEqualTo_NoCase(base))
      continue;
    part.Size = fileInfo.Size;
    part.IsDirectory = fileInfo.IsDir();
    parts.Add(part);
  }
  parts.Sort();
  if (autoDetect && parts.IsEmpty())
  {
    srcPanel.MessageBox_Error_LangID(IDS_COMBINE_NO_PARTS);
    return;
  }
  CSplitInfo splitInfo = {};
  FString infoPath;
  bool hasSplitInfo = false;
  unsigned numDigits = 3;
  if (!parts.IsEmpty() && (selectedParts.IsEmpty() || parts[0].Number <= selectedParts[0].Number))
    numDigits = parts[0].NumDigits;
  else if (!selectedParts.IsEmpty())
    numDigits = selectedParts[0].NumDigits;

  if (base.Back() == L'.')
  {
    infoPath = us2fs(srcPath + base.Left(base.Len() - 1) + kSplitInfoSuffix);
    const HRESULT result = ReadSplitInfo(combiner.SplitRecord, infoPath, splitInfo);
    if (FAILED(result))
    {
      UString message = XZipLanguage::Text(L"无法读取分卷记录。", L"Cannot read the split record.");
      message.Add_LF();
      message += fs2us(infoPath);
      srcPanel.MessageBox_Error_2Lines_Message_HRESULT(message, result);
      return;
    }
    if (result == S_OK)
    {
      hasSplitInfo = true;
      combiner.VerifyDigests = splitInfo.HasDigests;
      combiner.SplitRecordPath = infoPath;
      if (!combiner.VerifyDigests)
        combiner.SplitRecord.Close();
      CVolSeqName sequence;
      sequence.SetNumDigits(splitInfo.NumVolumes);
      numDigits = sequence.ChangedPart.Len();
    }
  }

  const UString firstName = CombinePartName(base, 1, numDigits);
  if (parts.IsEmpty())
  {
    srcPanel.MessageBox_Error(MyFormatNew(IDS_COMBINE_MISSING_PART, firstName));
    return;
  }
  combiner.TotalSize = 0;
  FOR_VECTOR (i, parts)
  {
    const CCombinePart &part = parts[i];
    if ((i != 0 && part.Number == parts[i - 1].Number) ||
        !part.Name.IsEqualTo_NoCase(CombinePartName(base, part.Number, numDigits)))
    {
      srcPanel.MessageBox_Error(MyFormatNew(IDS_COMBINE_INCONSISTENT_NUMBERS, part.Name));
      return;
    }
    const UString expectedName = CombinePartName(base, (UInt64)i + 1, numDigits);
    if (part.Number != (UInt64)i + 1 || part.IsDirectory)
    {
      srcPanel.MessageBox_Error(MyFormatNew(IDS_COMBINE_MISSING_PART, expectedName));
      return;
    }
    combiner.Names.Add(us2fs(part.Name));
    combiner.TotalSize += part.Size;
  }
  FOR_VECTOR (i, selectedParts)
  {
    const CCombinePart &part = selectedParts[i];
    if (!part.Name.IsEqualTo_NoCase(CombinePartName(base, part.Number, numDigits)))
    {
      srcPanel.MessageBox_Error(MyFormatNew(IDS_COMBINE_INCONSISTENT_NUMBERS, part.Name));
      return;
    }
    // Also catch a selected last part removed since the panel was loaded.
    if (parts.FindInSorted(part) < 0)
    {
      srcPanel.MessageBox_Error(MyFormatNew(IDS_COMBINE_MISSING_PART, part.Name));
      return;
    }
  }
  const UInt64 expectedVolumes = hasSplitInfo ? splitInfo.NumVolumes : (UInt64)-1;
  FOR_VECTOR (i, partialNames)
  {
    const UString &name = partialNames[i];
    if (IsUnfinishedCombinePart(name, base, numDigits, parts.Size(), expectedVolumes))
    {
      UString message = XZipLanguage::Text(L"分卷尚未完成，无法合并。", L"An unfinished part prevents combining this group.");
      message.Add_LF();
      message += name;
      srcPanel.MessageBox_Error(message);
      return;
    }
  }
  if (hasSplitInfo)
  {
    if (parts.Size() < splitInfo.NumVolumes)
    {
      const UString missingName = CombinePartName(base, (UInt64)parts.Size() + 1, numDigits);
      srcPanel.MessageBox_Error(MyFormatNew(IDS_COMBINE_MISSING_PART, missingName));
      return;
    }
    if (!splitInfo.Complete)
    {
      UString message = XZipLanguage::Text(L"这组分卷未完成，无法合并。", L"This split set was never completed and cannot be combined.");
      message.Add_LF();
      message += fs2us(infoPath);
      srcPanel.MessageBox_Error(message);
      return;
    }
    if (parts.Size() != splitInfo.NumVolumes || combiner.TotalSize != splitInfo.TotalSize)
    {
      UString message = XZipLanguage::Text(L"分卷数量或总大小与分卷记录不符。",
          L"The part count or total size does not match the split record.");
      message.Add_LF();
      message += fs2us(infoPath);
      srcPanel.MessageBox_Error(message);
      return;
    }
  }
  if (combiner.Names.Size() < 2)
  {
    srcPanel.MessageBox_Error_LangID(IDS_COMBINE_CANT_FIND_MORE_THAN_ONE_PART);
    return;
  }
  CVolSeqName volSeqName;
  volSeqName.UnchangedPart = base;
  // **************** NanaZip Modification End ****************

  if (combiner.TotalSize == 0)
  {
    srcPanel.MessageBox_Error(L"No data");
    return;
  }

  UString info;
  // **************** NanaZip Modification Start ****************
  if (!hasSplitInfo)
  {
    info = XZipLanguage::Text(
        L"缺少分卷记录，无法核对末卷或内容。确定后按编号合并。",
        L"No split record. The final part and contents cannot be verified. Select OK to combine by part number.");
    info.Add_LF();
  }
  // **************** NanaZip Modification End ****************
  AddValuePair2(info, IDS_PROP_FILES, combiner.Names.Size(), combiner.TotalSize);

  info.Add_LF();
  // **************** NanaZip Modification Start ****************
  info += XZipLanguage::Text(L"原文件： ", L"Source: ");
  // **************** NanaZip Modification End ****************
  info += srcPath;

  // **************** NanaZip Modification Start ****************
  const unsigned previewCount = CopyInfoPreviewCount(combiner.Names.Size());
  unsigned i;
  for (i = 0; i < previewCount; i++)
    AddInfoFileName(info, fs2us(combiner.Names[i]));
  if (i != combiner.Names.Size())
    AddInfoFileName(info, L"...");
  // **************** NanaZip Modification End ****************

  {
    CCopyDialog copyDialog;
    copyDialog.Value = path;
    LangString(IDS_COMBINE, copyDialog.Title);
    // Source path and names are already shown in the information area.
    LangString(IDS_COMBINE_TO, copyDialog.Static);
    copyDialog.Info = info;
    if (copyDialog.Create(srcPanel.GetParent()) != IDOK)
      return;
    path = copyDialog.Value;
  }

  NName::NormalizeDirPathPrefix(path);
  if (!CreateComplexDir(us2fs(path)))
  {
    DWORD lastError = ::GetLastError();
    srcPanel.MessageBox_Error_2Lines_Message_HRESULT(MyFormatNew(IDS_CANNOT_CREATE_FOLDER, path), lastError);
    return;
  }

  UString outName = volSeqName.UnchangedPart;
  while (!outName.IsEmpty())
  {
    if (outName.Back() != L'.')
      break;
    outName.DeleteBack();
  }
  if (outName.IsEmpty())
    outName = "file";

  NFind::CFileInfo fileInfo;
  UString destFilePath = path + outName;
  combiner.OutputPath = us2fs(destFilePath);
  if (fileInfo.Find(combiner.OutputPath))
  {
    srcPanel.MessageBox_Error(MyFormatNew(IDS_FILE_EXIST, destFilePath));
    return;
  }

    CProgressDialog &progressDialog = combiner;
    progressDialog.ShowCompressionInfo = false;

    UString progressWindowTitle ("xZip"); // LangString(IDS_APP_TITLE, 0x03000000);
    UString title = LangString(IDS_COMBINING);

    progressDialog.MainWindow = _window;
    progressDialog.MainTitle = progressWindowTitle;
    progressDialog.MainAddTitle = title;
    progressDialog.MainAddTitle.Add_Space();

    combiner.InputDirPrefix = us2fs(srcPath);

    // CPanel::CDisableTimerProcessing disableTimerProcessing1(srcPanel);
    // CPanel::CDisableTimerProcessing disableTimerProcessing2(destPanel);

    if (combiner.Create(title, _window) != 0)
      return;
  }
  RefreshTitleAlways();

  // disableNotify.Restore();
  // disableNotify.Restore();
  // srcPanel.SetFocusToList();
  // srcPanel.RefreshListCtrlSaveFocused();
}
