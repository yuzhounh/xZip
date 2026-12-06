// ExtractGUI.cpp

#include "StdAfx.h"
#include <K7User.XZipLanguage.h>

#include "../../../Common/IntToString.h"
#include "../../../Common/StringConvert.h"

#include "../../../Windows/FileDir.h"
#include "../../../Windows/FileFind.h"
#include "../../../Windows/FileName.h"
#include "../../../Windows/Thread.h"

#include "../FileManager/ExtractCallback.h"
#include "../FileManager/FormatUtils.h"
#include "../FileManager/LangUtils.h"
#include "../FileManager/resourceGui.h"
#include "../FileManager/OverwriteDialogRes.h"

#include "../Common/ArchiveExtractCallback.h"
#include "../Common/PropIDUtils.h"

#include "../Explorer/MyMessages.h"

#include "resource2.h"
#include "ExtractRes.h"

#include "ExtractDialog.h"
#include "ExtractGUI.h"
#include "HashGUI.h"

#include "../FileManager/PropertyNameRes.h"

// **************** NanaZip Modification Start ****************
#ifndef Z7_SFX
#include "../../../../../../NanaZip.UI.Modern/xZip.ShellMenu.h"
#include "../Common/EnumDirItems.h"
#include <K7User.XZipFileCommit.h>
#endif
// **************** NanaZip Modification End ****************

using namespace NWindows;
using namespace NFile;
using namespace NDir;

static const wchar_t * const kIncorrectOutDir = L"Incorrect output directory path";

#ifndef Z7_SFX

static void AddValuePair(UString &s, UINT resourceID, UInt64 value, bool addColon = true)
{
  AddLangString(s, resourceID);
  if (addColon)
    s.Add_Colon();
  s.Add_Space();
  s.Add_UInt64(value);
  s.Add_LF();
}

static void AddSizePair(UString &s, UINT resourceID, UInt64 value)
{
  AddLangString(s, resourceID);
  s += ": ";
  AddSizeValue(s, value);
  s.Add_LF();
}

// **************** NanaZip Modification Start ****************
static void AddSizePairLabel(UString &s, const wchar_t *label, UInt64 value)
{
  s += label;
  s += ": ";
  AddSizeValue(s, value);
  s.Add_LF();
}
// **************** NanaZip Modification End ****************

#endif

class CThreadExtracting: public CProgressThreadVirt
{
  HRESULT ProcessVirt() Z7_override;
public:
  /*
  #ifdef Z7_EXTERNAL_CODECS
  const CExternalCodecs *externalCodecs;
  #endif
  */

  CCodecs *codecs;
  CExtractCallbackImp *ExtractCallbackSpec;
  const CObjectVector<COpenType> *FormatIndices;
  const CIntVector *ExcludedFormatIndices;

  UStringVector *ArchivePaths;
  UStringVector *ArchivePathsFull;
  const NWildcard::CCensorNode *WildcardCensor;
  const CExtractOptions *Options;

  #ifndef Z7_SFX
  CHashBundle *HashBundle;
  virtual void ProcessWasFinished_GuiVirt() Z7_override;
  #endif

  CMyComPtr<IFolderArchiveExtractCallback> FolderArchiveExtractCallback;
  UString Title;

  CPropNameValPairs Pairs;
};


#ifndef Z7_SFX
void CThreadExtracting::ProcessWasFinished_GuiVirt()
{
  if (HashBundle && !Pairs.IsEmpty())
    ShowHashResults(Pairs, *this);
}
#endif

HRESULT CThreadExtracting::ProcessVirt()
{
  // **************** NanaZip Modification Start ****************
  //CDecompressStat Stat;
  CDecompressStat &Stat = ExtractCallbackSpec->Stat;
  // **************** NanaZip Modification End ****************
  
  #ifndef Z7_SFX
  /*
  if (HashBundle)
    HashBundle->Init();
  */
  #endif

  HRESULT res = Extract(
      /*
      #ifdef Z7_EXTERNAL_CODECS
      externalCodecs,
      #endif
      */
      codecs,
      *FormatIndices, *ExcludedFormatIndices,
      *ArchivePaths, *ArchivePathsFull,
      *WildcardCensor, *Options,
      ExtractCallbackSpec, ExtractCallbackSpec, FolderArchiveExtractCallback,
      #ifndef Z7_SFX
        HashBundle,
      #endif
      FinalMessage.ErrorMessage.Message, Stat);
  
  #ifndef Z7_SFX
  if (res == S_OK && ExtractCallbackSpec->IsOK())
  {
    if (HashBundle)
    {
      AddValuePair(Pairs, IDS_ARCHIVES_COLON, Stat.NumArchives);
      AddSizeValuePair(Pairs, IDS_PROP_PACKED_SIZE, Stat.PackSize);
      AddHashBundleRes(Pairs, *HashBundle);
    }
    else if (Options->TestMode)
    {
      UString s;
    
      // **************** NanaZip Modification Start ****************
      // Order: archives -> files -> original size -> packed size.
      AddValuePair(s, IDS_ARCHIVES_COLON, Stat.NumArchives, false);
      AddValuePair(s, IDS_PROP_FILES, Stat.NumFiles);
      if (Stat.NumFolders != 0)
        AddValuePair(s, IDS_PROP_FOLDERS, Stat.NumFolders);
      {
        const wchar_t *OriginalSizeLabel =
            (XZipLanguage::IsChinese())
            ? L"\u539F\u59CB\u5927\u5C0F" : L"Original size";
        AddSizePairLabel(s, OriginalSizeLabel, Stat.UnpackSize);
      }
      AddSizePair(s, IDS_PROP_PACKED_SIZE, Stat.PackSize);
      // **************** NanaZip Modification End ****************
      if (Stat.NumAltStreams != 0)
      {
        s.Add_LF();
        AddValuePair(s, IDS_PROP_NUM_ALT_STREAMS, Stat.NumAltStreams);
        AddSizePair(s, IDS_PROP_ALT_STREAMS_SIZE, Stat.AltStreams_UnpackSize);
      }
      s.Add_LF();
      // Statistics remain visible; only actual errors get an error message.
      FinalMessage.OkMessage.Title = Title;
      FinalMessage.OkMessage.Message = s;
    }
  }
  #endif

  return res;
}



// **************** NanaZip Modification Start ****************
#ifndef Z7_SFX

extern bool g_DisableUserQuestions;

static HRESULT PublishBatchFolder(const std::wstring &staged,
    const std::wstring &parent, const std::wstring &planned)
{
  const std::wstring leaf = planned.substr(0, planned.size() - 1);
  for (unsigned ordinal = 1; ordinal != 0; ++ordinal)
  {
    const std::wstring target = parent + leaf +
        (ordinal == 1 ? L"" : L" (" + std::to_wstring(ordinal) + L")");
    const HRESULT result = XZipFileCommit::Publish(us2fs(staged.c_str()), us2fs(target.c_str()), false);
    if (result == S_OK)
      return S_OK;
    if (NFind::GetFileAttrib(us2fs(target.c_str())) == INVALID_FILE_ATTRIBUTES)
      return result;
  }
  return HRESULT_FROM_WIN32(ERROR_FILE_EXISTS);
}

class CThreadExtractBatch Z7_final: public CProgressThreadVirt, public IDirItemsCallback
{
  UInt64 _total = 0;
  UInt64 _succeeded = 0;
  UInt64 _failed = 0;
  UInt64 _skipped = 0;
  UString _summary;
  CPropNameValPairs _hashResults;
  CDecompressStat _testStats = {};
  #ifndef Z7_NO_CRYPTO
  UString _lastPassword;
  bool _havePassword = false;
  #endif

  HRESULT ProcessVirt() Z7_override;
  void ProcessWasFinished_GuiVirt() Z7_override;
  HRESULT ScanError(const FString &path, DWORD systemError) Z7_override;
  HRESULT ScanProgress(const CDirItemsStat &st, const FString &path, bool isDir) Z7_override;
  HRESULT Complete(HRESULT stopped);
  HRESULT ProcessArchive(const UString &path, const std::wstring &parent, const std::wstring &folder);

public:
  CCodecs *Codecs;
  const CObjectVector<COpenType> *FormatIndices;
  const CIntVector *ExcludedFormats;
  NWildcard::CCensor *ArchiveCensor;
  const NWildcard::CCensorNode *WildcardCensor;
  const CExtractOptions *Options;
  CHashBundle *HashBundle;
  const CExtractCallbackImp *InitialCallback;
  HRESULT BatchResult = E_FAIL;
};

HRESULT CThreadExtractBatch::ScanError(const FString &path, DWORD systemError)
{
  ++_failed;
  Sync.AddError_Code_Name(HRESULT_FROM_WIN32(systemError), fs2us(path));
  return Sync.CheckStop();
}

HRESULT CThreadExtractBatch::ScanProgress(const CDirItemsStat &st, const FString &path, bool isDir)
{
  return Sync.ScanProgress(st.NumFiles, st.GetTotalBytes(), path, isDir);
}

HRESULT CThreadExtractBatch::Complete(HRESULT stopped)
{
  if (stopped != S_OK)
    BatchResult = stopped;
  else if (_succeeded == 0 && _failed != 0)
    BatchResult = E_FAIL;
  else
    BatchResult = (_failed != 0 || _skipped != 0) ? S_FALSE : S_OK;

  _summary = XZipLanguage::Text(L"成功 ", L"Succeeded ");
  _summary.Add_UInt64(_succeeded);
  _summary += XZipLanguage::Text(L"，失败 ", L", failed ");
  _summary.Add_UInt64(_failed);
  _summary += XZipLanguage::Text(L"，跳过 ", L", skipped ");
  _summary.Add_UInt64(_skipped);
  const UInt64 handled = _succeeded + _failed + _skipped;
  if (_total > handled)
  {
    _summary += XZipLanguage::Text(L"，未处理 ", L", not processed ");
    _summary.Add_UInt64(_total - handled);
  }
  if (Options->TestMode && _succeeded != 0 && !HashBundle)
  {
    _summary.Add_LF();
    _summary.Add_LF();
    AddValuePair(_summary, IDS_PROP_FILES, _testStats.NumFiles);
    if (_testStats.NumFolders != 0)
      AddValuePair(_summary, IDS_PROP_FOLDERS, _testStats.NumFolders);
    AddSizePairLabel(_summary, XZipLanguage::Text(L"原始大小", L"Original size"), _testStats.UnpackSize);
    AddSizePair(_summary, IDS_PROP_PACKED_SIZE, _testStats.PackSize);
  }
  Sync.Set_FilePath(L"");
  Sync.Set_TitleFileName(L"");
  Sync.Set_Status(_summary);
  if (!g_DisableUserQuestions && (!_hashResults.IsEmpty() || Options->TestMode))
    WaitCreating();
  return S_OK;
}

void CThreadExtractBatch::ProcessWasFinished_GuiVirt()
{
  if (g_DisableUserQuestions || _summary.IsEmpty())
    return;
  const wchar_t *caption = BatchResult == E_ABORT
      ? XZipLanguage::Text(L"批量解压已取消", L"Batch extraction canceled")
      : XZipLanguage::Text(L"批量解压结果", L"Batch extraction results");
  MessageBoxW(*this, _summary, caption, MB_OK);
  MessagesDisplayed = true;
  if (!_hashResults.IsEmpty())
    ShowHashResults(_hashResults, *this, this);
}

HRESULT CThreadExtractBatch::ProcessArchive(const UString &path, const std::wstring &parent,
    const std::wstring &folder)
{
  #ifndef Z7_NO_CRYPTO
  bool useCachedPassword = _havePassword;
  #endif
  for (;;)
  {
    RINOK(Sync.CheckStop())
    CExtractOptions itemOptions = *Options;
    std::wstring destination;
    if (itemOptions.TestMode)
      itemOptions.OutputDir.Empty();
    else
    {
      try
      {
        const std::wstring pending = folder.substr(0, folder.size() - 1) + L".partial";
        destination = xZip::ShellMenu::AllocateDirectory(parent, pending);
      }
      catch (const std::system_error &error)
      {
        const HRESULT result = HRESULT_FROM_WIN32(error.code().value());
        const UString message = MyFormatNew(
            XZipLanguage::Text(L"无法为 {0} 创建解压目录。", L"Cannot create the extraction folder for {0}."), path);
        Sync.AddError_Message_Name(HResultToMessage(result), message);
        return result;
      }
      itemOptions.OutputDir = destination.c_str();
    }
    itemOptions.SmartExtract.Val = false;
    itemOptions.SmartExtract.Def = true;
    itemOptions.ElimDup.Val = false;
    itemOptions.ElimDup.Def = true;
    itemOptions.OutDirMode = NExtractOutDirMode::k_Direct;

    CBatchExtractAttempt attempt;
    CExtractCallbackImp *callback = new CExtractCallbackImp;
    CMyComPtr<IFolderArchiveExtractCallback> callbackOwner(callback);
    IExtractCallbackUI *const extractCallback = callback;
    callback->ProgressDialog = this;
    callback->BatchAttempt = &attempt;
    callback->TestMode = itemOptions.TestMode;
    callback->YesToAll = itemOptions.YesToAll;
    #ifndef Z7_NO_CRYPTO
    if (useCachedPassword)
      RINOK(extractCallback->SetPassword(_lastPassword))
    #endif
    callback->Init();

    UStringVector paths;
    paths.Add(path);
    UStringVector fullPaths = paths;
    CDecompressStat stat;
    UString errorMessage;
    CHashBundle attemptHash;
    if (HashBundle)
      attemptHash.Hashers = HashBundle->Hashers;
    HRESULT result = Extract(Codecs, *FormatIndices, *ExcludedFormats, paths, fullPaths,
        *WildcardCensor, itemOptions, callback, extractCallback, callbackOwner,
        HashBundle ? &attemptHash : NULL, errorMessage, stat);

    if (result == S_OK && callback->IsOK() && !attempt.SkipRequested && !Sync.Get_Stopped())
    {
      if (!destination.empty())
      {
        const std::wstring pending = destination.substr(0, destination.size() - 1);
        result = PublishBatchFolder(pending, parent, folder);
        if (result != S_OK)
        {
          Sync.AddError_Code_Name(result, pending.c_str());
          return result;
        }
      }
      #ifndef Z7_NO_CRYPTO
      if (callback->PasswordWasAsked && callback->PasswordIsDefined)
      {
        _lastPassword = callback->Password;
        _havePassword = true;
      }
      #endif
      if (HashBundle)
      {
        CProperty &archive = _hashResults.AddNew();
        LangString(IDS_PROP_NAME, archive.Name);
        archive.Value = path;
        AddHashBundleRes(_hashResults, attemptHash);
      }
      else if (Options->TestMode)
      {
        _testStats.NumFiles += stat.NumFiles;
        _testStats.NumFolders += stat.NumFolders;
        _testStats.UnpackSize += stat.UnpackSize;
        _testStats.PackSize += stat.PackSize;
      }
      return S_OK;
    }

    // Only remove the empty folder allocated for this attempt.
    if (!destination.empty())
    {
      destination.pop_back();
      if (!RemoveDir(us2fs(destination.c_str())))
      {
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
        {
          UString retained = XZipLanguage::Text(L"已保留输出目录 ", L"Output folder retained ");
          retained += destination.c_str();
          Sync.AddContextLine(retained);
        }
      }
    }

    if (Sync.Get_Stopped())
      return E_ABORT;
    if (attempt.SkipRequested)
      return S_FALSE;
    if (result == E_ABORT)
      return result;

    #ifndef Z7_NO_CRYPTO
    if (attempt.PasswordRejected && !g_DisableUserQuestions && !IsBatchExtractResourceError(result))
    {
      UString question = XZipLanguage::Text(
          L"无法使用当前密码解压。重试可重新输入密码，继续可跳过此归档，取消将停止整批。",
          L"The current password could not open this archive. Try Again enters a new password. Continue skips this archive. Cancel stops the batch.");
      question.Add_LF();
      question += path;
      WaitCreating();
      const int choice = MessageBoxW(*this, question, L"xZip", MB_ICONWARNING | MB_CANCELTRYCONTINUE);
      if (choice == IDTRYAGAIN)
      {
        useCachedPassword = false;
        continue;
      }
      return choice == IDCONTINUE ? S_FALSE : E_ABORT;
    }
    #endif

    if (!errorMessage.IsEmpty())
      attempt.Errors.Add(errorMessage);
    if (attempt.Errors.IsEmpty())
      Sync.AddError_Code_Name(FAILED(result) ? result : E_FAIL, path);
    else
    {
      Sync.AddContextLine(path);
      FOR_VECTOR(i, attempt.Errors)
        Sync.AddError_Message(attempt.Errors[i]);
    }
    return FAILED(result) ? result : E_FAIL;
  }
}

HRESULT CThreadExtractBatch::ProcessVirt()
{
  #ifndef Z7_NO_CRYPTO
  _lastPassword = InitialCallback->Password;
  _havePassword = InitialCallback->PasswordIsDefined;
  #endif

  UStringVector paths, fullPaths;
  CDirItemsStat scan;
  const HRESULT enumerated = EnumerateDirItemsAndSort(*ArchiveCensor, NWildcard::k_RelatPath,
      UString(), paths, fullPaths, scan, this, false);
  if (enumerated != S_OK)
    return enumerated == E_ABORT ? Complete(enumerated) : enumerated;

  std::vector<std::wstring> files;
  files.reserve(fullPaths.Size());
  FOR_VECTOR(i, fullPaths) files.emplace_back(fullPaths[i].Ptr());
  const auto archives = xZip::ShellMenu::PrimaryArchivePaths(files);
  _total = _failed + archives.size();
  if (archives.empty())
  {
    if (_failed == 0)
      Sync.AddError_Message(Options->TestMode
          ? XZipLanguage::Text(L"未找到可测试的压缩包。", L"No archives were found to test.")
          : XZipLanguage::Text(L"未找到可分别解压的压缩包。", L"No archives were found for separate extraction."));
    return Complete(E_FAIL);
  }

  const HRESULT ready = Sync.CheckStop();
  if (ready != S_OK)
    return Complete(ready);

  std::wstring parent;
  std::vector<std::wstring> folders;
  if (!Options->TestMode)
  {
    parent = fs2us(Options->OutputDir).Ptr();
    if (parent.empty())
      parent = L".\\";
    if (parent.back() != L'\\' && parent.back() != L'/')
      parent += L'\\';
    if (!CreateComplexDir(us2fs(parent.c_str())))
    {
      const HRESULT result = GetLastError_noZero_HRESULT();
      Sync.AddError_Code_Name(result, parent.c_str());
      return Complete(result);
    }
    folders = xZip::ShellMenu::ComputeSeparateFolderNames(parent, archives);
  }

  Sync.SetBatchArchiveProgress(_failed, _total);
  const std::wstring noFolder;
  for (size_t i = 0; i < archives.size(); ++i)
  {
    const UString path = archives[i].c_str();
    Sync.Set_FilePath(L"");
    Sync.Set_TitleFileName(path);
    Sync.Set_NumBytesTotal((UInt64)-1);
    Sync.Set_NumFilesCur(0);
    const HRESULT byteCount = Sync.Set_NumBytesCur((UInt64)0);
    if (byteCount != S_OK)
      return Complete(byteCount);
    const HRESULT fileCount = Sync.Set_NumFilesTotal((UInt64)-1);
    if (fileCount != S_OK)
      return Complete(fileCount);

    const HRESULT result = ProcessArchive(path, parent, Options->TestMode ? noFolder : folders[i]);
    if (result == E_ABORT)
      return Complete(result);

    if (result == S_OK)
      ++_succeeded;
    else if (result == S_FALSE)
    {
      ++_skipped;
      UString skipped = XZipLanguage::Text(L"已跳过 ", L"Skipped ");
      skipped += path;
      Sync.AddContextLine(skipped);
    }
    else
      ++_failed;

    Sync.SetBatchArchiveProgress(_succeeded + _skipped + _failed, _total);
    if (IsBatchExtractResourceError(result))
      return Complete(result);
  }
  return Complete(S_OK);
}

HRESULT ExtractBatchGUI(
    CCodecs *codecs,
    const CObjectVector<COpenType> &formatIndices,
    const CIntVector &excludedFormatIndices,
    NWildcard::CCensor &archiveCensor,
    const NWildcard::CCensorNode &wildcardCensor,
    const CExtractOptions &options,
    CHashBundle *hashBundle,
    const CExtractCallbackImp &initialCallback,
    bool &messageWasDisplayed)
{
  CThreadExtractBatch batch;
  batch.Codecs = codecs;
  batch.FormatIndices = &formatIndices;
  batch.ExcludedFormats = &excludedFormatIndices;
  batch.ArchiveCensor = &archiveCensor;
  batch.WildcardCensor = &wildcardCensor;
  batch.Options = &options;
  batch.HashBundle = hashBundle;
  batch.InitialCallback = &initialCallback;
  batch.CompressingMode = false;
  batch.IconID = IDI_ICON;
  batch.UseBatchDeadline(CProgressDialog::BatchProgressDeadline());
  RINOK(batch.Create(LangString(options.TestMode ? IDS_PROGRESS_TESTING : IDS_PROGRESS_EXTRACTING), NULL))
  messageWasDisplayed = batch.ThreadFinishedOK && batch.MessagesDisplayed;
  return batch.Result == S_OK ? batch.BatchResult : batch.Result;
}

#endif
// **************** NanaZip Modification End ****************

HRESULT ExtractGUI(
    // DECL_EXTERNAL_CODECS_LOC_VARS
    CCodecs *codecs,
    const CObjectVector<COpenType> &formatIndices,
    const CIntVector &excludedFormatIndices,
    UStringVector &archivePaths,
    UStringVector &archivePathsFull,
    const NWildcard::CCensorNode &wildcardCensor,
    CExtractOptions &options,
    #ifndef Z7_SFX
    CHashBundle *hb,
    #endif
    bool showDialog,
    bool &messageWasDisplayed,
    CExtractCallbackImp *extractCallback,
// **************** NanaZip Modification Start ****************
    HWND hwndParent)
// **************** NanaZip Modification End ****************
{
  messageWasDisplayed = false;

  CThreadExtracting extracter;
  /*
  #ifdef Z7_EXTERNAL_CODECS
  extracter.externalCodecs = _externalCodecs;
  #endif
  */
  extracter.codecs = codecs;
  extracter.FormatIndices = &formatIndices;
  extracter.ExcludedFormatIndices = &excludedFormatIndices;

  if (!options.TestMode)
  {
    FString outputDir = options.OutputDir;
    #ifndef UNDER_CE
    if (outputDir.IsEmpty())
      GetCurrentDir(outputDir);
    #endif
    if (showDialog)
    {
      CExtractDialog dialog;
      FString outputDirFull;
      if (!MyGetFullPathName(outputDir, outputDirFull))
      {
        ShowErrorMessage(kIncorrectOutDir);
        messageWasDisplayed = true;
        return E_FAIL;
      }
      NName::NormalizeDirPathPrefix(outputDirFull);

      dialog.DirPath = fs2us(outputDirFull);
      // **************** NanaZip Modification Start ****************
      dialog.SmartExtract = options.SmartExtract.Val;
      // **************** NanaZip Modification End ****************

      dialog.OverwriteMode = options.OverwriteMode;
      dialog.OverwriteMode_Force = options.OverwriteMode_Force;
      dialog.PathMode = options.PathMode;
      dialog.PathMode_Force = options.PathMode_Force;
      dialog.ElimDup = options.ElimDup;
      // **************** NanaZip Modification Start ****************
      dialog.OpenFolder = options.OpenFolder;
      // **************** NanaZip Modification End ****************

      if (archivePathsFull.Size() == 1)
        dialog.ArcPath = archivePathsFull[0];

      #ifndef Z7_SFX
      // dialog.AltStreams = options.NtOptions.AltStreams;
      dialog.NtSecurity = options.NtOptions.NtSecurity;
      if (extractCallback->PasswordIsDefined)
        dialog.Password = extractCallback->Password;
      #endif

      if (dialog.Create(hwndParent) != IDOK)
        return E_ABORT;

      outputDir = us2fs(dialog.DirPath);

      options.OverwriteMode = dialog.OverwriteMode;
      options.PathMode = dialog.PathMode;
      options.ElimDup = dialog.ElimDup;
      // **************** NanaZip Modification Start ****************
      if (options.SmartExtract.Val)
        options.ElimDup.Val = false;
      // **************** NanaZip Modification End ****************
      // **************** NanaZip Modification Start ****************
      options.OpenFolder = dialog.OpenFolder;
      // **************** NanaZip Modification End ****************
      
      #ifndef Z7_SFX
      // options.NtOptions.AltStreams = dialog.AltStreams;
      options.NtOptions.NtSecurity = dialog.NtSecurity;
      extractCallback->Password = dialog.Password;
      extractCallback->PasswordIsDefined = !dialog.Password.IsEmpty();
      #endif
    }
    if (!MyGetFullPathName(outputDir, options.OutputDir))
    {
      ShowErrorMessage(kIncorrectOutDir);
      messageWasDisplayed = true;
      return E_FAIL;
    }
    NName::NormalizeDirPathPrefix(options.OutputDir);
    
    /*
    if (!CreateComplexDirectory(options.OutputDir))
    {
      UString s = GetUnicodeString(NError::MyFormatMessage(GetLastError()));
      UString s2 = MyFormatNew(IDS_CANNOT_CREATE_FOLDER,
      #ifdef Z7_LANG
      0x02000603,
      #endif
      options.OutputDir);
      s2.Add_LF();
      s2 += s;
      MyMessageBox(s2);
      return E_FAIL;
    }
    */
  }
  
  UString title = LangString(options.TestMode ? IDS_PROGRESS_TESTING : IDS_PROGRESS_EXTRACTING);

  extracter.Title = title;
  extracter.ExtractCallbackSpec = extractCallback;
  extracter.ExtractCallbackSpec->ProgressDialog = &extracter;
  extracter.FolderArchiveExtractCallback = extractCallback;
  extracter.ExtractCallbackSpec->Init();

  extracter.CompressingMode = false;

  extracter.ArchivePaths = &archivePaths;
  extracter.ArchivePathsFull = &archivePathsFull;
  extracter.WildcardCensor = &wildcardCensor;
  extracter.Options = &options;
  #ifndef Z7_SFX
  extracter.HashBundle = hb;
  #endif

  extracter.IconID = IDI_ICON;

  RINOK(extracter.Create(title, hwndParent))
  messageWasDisplayed = extracter.ThreadFinishedOK && extracter.MessagesDisplayed;
  return extracter.Result;
}
