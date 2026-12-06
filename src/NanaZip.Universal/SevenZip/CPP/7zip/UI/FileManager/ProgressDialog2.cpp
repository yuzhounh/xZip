// ProgressDialog2.cpp

#include "StdAfx.h"
// **************** NanaZip Modification Start ****************
#include <K7User.SizeFormat.h>
#include <K7User.DialogTextLayout.h>
#include <K7User.ReadOnlyText.h>
// **************** NanaZip Modification End ****************

#ifdef Z7_OLD_WIN_SDK
#include <ShlGuid.h>
#endif

#include "../../../Common/IntToString.h"
#include "../../../Common/StringConvert.h"

#include "../../../Windows/Clipboard.h"
#include "../../../Windows/ErrorMsg.h"

#include "../GUI/ExtractRes.h"

#include "LangUtils.h"

#include "DialogSize.h"
#include "ProgressDialog2.h"
#include "ProgressDialog2Res.h"
// **************** NanaZip Modification Start ****************
#include <K7User.ProgressLayout.h>
// **************** NanaZip Modification End ****************

// **************** NanaZip Modification Start ****************
#include <NanaZip.Modern.h>
#include <string>
#include <chrono>
// **************** NanaZip Modification End ****************

using namespace NWindows;

extern HINSTANCE g_hInstance;
extern bool g_DisableUserQuestions;

static const UINT_PTR kTimerID = 3;

static const UINT kCloseMessage = WM_APP + 1;
// we can't use WM_USER, since WM_USER can be used by standard Windows procedure for Dialog

static const UINT kTimerElapse =
  #ifdef UNDER_CE
  500
  #else
  200
  #endif
  ;

static const UINT kCreateDelay =
  #ifdef UNDER_CE
  2500
  #else
  500
  #endif
  ;

static const DWORD kPauseSleepTime = 100;

#ifdef Z7_LANG

static const UInt32 kLangIDs[] =
{
  IDT_PROGRESS_ELAPSED,
  IDT_PROGRESS_REMAINING,
  IDT_PROGRESS_TOTAL,
  IDT_PROGRESS_SPEED,
  IDT_PROGRESS_PROCESSED,
  IDT_PROGRESS_RATIO,
  IDT_PROGRESS_ERRORS,
  IDB_PROGRESS_BACKGROUND,
  IDB_PAUSE
};

static const UInt32 kLangIDs_Colon[] =
{
  IDT_PROGRESS_PACKED,
  IDT_PROGRESS_FILES
};

#endif


#define UNDEFINED_VAL         ((UInt64)(Int64)-1)
#define INIT_AS_UNDEFINED(v)  v = UNDEFINED_VAL;
#define IS_UNDEFINED_VAL(v)   ((v) == UNDEFINED_VAL)
#define IS_DEFINED_VAL(v)     ((v) != UNDEFINED_VAL)

CProgressSync::CProgressSync():
    _stopped(false),
    _paused(false),
    _filesProgressMode(false),
    _isDir(false),
    _totalBytes(UNDEFINED_VAL), _completedBytes(0),
    _totalFiles(UNDEFINED_VAL), _curFiles(0),
    _inSize(UNDEFINED_VAL),
    _outSize(UNDEFINED_VAL)
    {}

#define CHECK_STOP  if (_stopped) return E_ABORT; if (!_paused) return S_OK;
#define CRITICAL_LOCK NSynchronization::CCriticalSectionLock lock(_cs);

bool CProgressSync::Get_Paused()
{
  CRITICAL_LOCK
  return _paused;
}

HRESULT CProgressSync::CheckStop()
{
  for (;;)
  {
    {
      CRITICAL_LOCK
      CHECK_STOP
    }
    ::Sleep(kPauseSleepTime);
  }
}

void CProgressSync::Clear_Stop_Status()
{
  CRITICAL_LOCK
  if (_stopped)
    _stopped = false;
}

HRESULT CProgressSync::ScanProgress(UInt64 numFiles, UInt64 totalSize, const FString &fileName, bool isDir)
{
  {
    CRITICAL_LOCK
    _totalFiles = numFiles;
    _totalBytes = totalSize;
    _filePath = fs2us(fileName);
    _isDir = isDir;
    // _completedBytes = 0;
    CHECK_STOP
  }
  return CheckStop();
}

HRESULT CProgressSync::Set_NumFilesTotal(UInt64 val)
{
  {
    CRITICAL_LOCK
    _totalFiles = val;
    CHECK_STOP
  }
  return CheckStop();
}

void CProgressSync::Set_NumBytesTotal(UInt64 val)
{
  CRITICAL_LOCK
  _totalBytes = val;
}

void CProgressSync::Set_NumFilesCur(UInt64 val)
{
  CRITICAL_LOCK
  _curFiles = val;
}

HRESULT CProgressSync::Set_NumBytesCur(const UInt64 *val)
{
  {
    CRITICAL_LOCK
    if (val)
      _completedBytes = *val;
    CHECK_STOP
  }
  return CheckStop();
}

HRESULT CProgressSync::Set_NumBytesCur(UInt64 val)
{
  {
    CRITICAL_LOCK
    _completedBytes = val;
    CHECK_STOP
  }
  return CheckStop();
}

void CProgressSync::Set_Ratio(const UInt64 *inSize, const UInt64 *outSize)
{
  CRITICAL_LOCK
  if (inSize)
    _inSize = *inSize;
  if (outSize)
    _outSize = *outSize;
}

void CProgressSync::Set_TitleFileName(const UString &fileName)
{
  CRITICAL_LOCK
  _titleFileName = fileName;
}

// **************** NanaZip Modification Start ****************
void CProgressSync::SetBatchArchiveProgress(UInt64 completed, UInt64 total)
{
  CRITICAL_LOCK
  _batchArchivesCompleted = completed;
  _batchArchivesTotal = total;
}
// **************** NanaZip Modification End ****************

void CProgressSync::Set_Status(const UString &s)
{
  CRITICAL_LOCK
  _status = s;
}

HRESULT CProgressSync::Set_Status2(const UString &s, const wchar_t *path, bool isDir)
{
  {
    CRITICAL_LOCK
    _status = s;
    if (path)
      _filePath = path;
    else
      _filePath.Empty();
    _isDir = isDir;
  }
  return CheckStop();
}

void CProgressSync::Set_FilePath(const wchar_t *path, bool isDir)
{
  CRITICAL_LOCK
  if (path)
    _filePath = path;
  else
    _filePath.Empty();
  _isDir = isDir;
}


// **************** NanaZip Modification Start ****************
void CProgressSync::AddContextLine(const wchar_t *message)
{
  CRITICAL_LOCK
  const unsigned index = Messages.Add(message);
  try { ContextLines.Add(index); }
  catch (...) { Messages.DeleteBack(); throw; }
}
// **************** NanaZip Modification End ****************

void CProgressSync::AddError_Message(const wchar_t *message)
{
  CRITICAL_LOCK
  Messages.Add(message);
}

void CProgressSync::AddError_Message_Name(const wchar_t *message, const wchar_t *name)
{
  UString s;
  if (name && *name != 0)
    s += name;
  if (message && *message != 0)
  {
    if (!s.IsEmpty())
      s.Add_LF();
    s += message;
    if (!s.IsEmpty() && s.Back() == L'\n')
      s.DeleteBack();
  }
  AddError_Message(s);
}

void CProgressSync::AddError_Code_Name(HRESULT systemError, const wchar_t *name)
{
  UString s = NError::MyFormatMessage(systemError);
  if (systemError == 0)
    s = "Error";
  AddError_Message_Name(s, name);
}

CProgressDialog::CProgressDialog():
    _isDir(false),
    _wasCreated(false),
    _needClose(false),
    _errorsWereDisplayed(false),
    _waitCloseByCancelButton(false),
    _cancelWasPressed(false),
    _inCancelMessageBox(false),
    _externalCloseMessageWasReceived(false),
    _background(false),
    WaitMode(false),
    MessagesDisplayed(false),
    CompressingMode(true),
    ShowCompressionInfo(true),
// **************** NanaZip Modification Start ****************
    _createDelay(kCreateDelay),
// **************** NanaZip Modification End ****************
    _numPostedMessages(0),
    _numAutoSizeMessages(0),
    _numMessages(0),
    _timer(0),
    IconID(-1),
    MainWindow(NULL)
{

  if (_dialogCreatedEvent.Create() != S_OK)
    throw 1334987;
  if (_createDialogEvent.Create() != S_OK)
    throw 1334987;
  // The native dialog initializes its taskbar interface when it opens.
}

#ifndef Z7_SFX

CProgressDialog::~CProgressDialog()
{
  // #ifdef __ITaskbarList3_INTERFACE_DEFINED__
  SetTaskbarProgressState(TBPF_NOPROGRESS);
  // #endif
  AddToTitle(L"");
}
void CProgressDialog::AddToTitle(LPCWSTR s)
{
  if (MainWindow)
  {
    CWindow window(MainWindow);
    window.SetText((UString)s + MainTitle);
  }
}

#endif


void CProgressDialog::SetTaskbarProgressState()
{
  // #ifdef __ITaskbarList3_INTERFACE_DEFINED__
  if (_taskbarList && _hwndForTaskbar)
  {
    TBPFLAG tbpFlags;
    if (Sync.Get_Paused())
      tbpFlags = TBPF_PAUSED;
    else
      tbpFlags = _errorsWereDisplayed ? TBPF_ERROR: TBPF_NORMAL;
    SetTaskbarProgressState(tbpFlags);
  }
  // #endif
}

// **************** NanaZip Modification Start ****************
void CProgressDialog::EnableErrorsControls(bool enable)
{
  ShowItem_Bool(IDT_PROGRESS_ERRORS, enable);
  ShowItem_Bool(IDT_PROGRESS_ERRORS_VAL, enable);
  ShowItem_Bool(IDL_PROGRESS_MESSAGES, enable);
  if (enable && _layoutReady)
  {
    NanaZipProgressLayout::Metrics layout(*this, ShowCompressionInfo, true, true);
    layout.Fit(false);
    RECT client;
    GetClientRect(&client);
    OnSize(0, client.right, client.bottom);
  }
}
// **************** NanaZip Modification End ****************

bool CProgressDialog::OnInit()
{
// **************** NanaZip Modification Start ****************
  CoCreateInstance(CLSID_TaskbarList, NULL, CLSCTX_INPROC_SERVER,
      IID_ITaskbarList3, (void**)&_taskbarList);
  if (_taskbarList) _taskbarList->HrInit();
// **************** NanaZip Modification End ****************
  _hwndForTaskbar = MainWindow;
  if (!_hwndForTaskbar)
    _hwndForTaskbar = GetParent();
  if (!_hwndForTaskbar)
    _hwndForTaskbar = *this;

  INIT_AS_UNDEFINED(_progressBar_Range)
  INIT_AS_UNDEFINED(_progressBar_Pos)

  INIT_AS_UNDEFINED(_prevPercentValue)
  INIT_AS_UNDEFINED(_prevElapsedSec)
  INIT_AS_UNDEFINED(_prevRemainingSec)

  INIT_AS_UNDEFINED(_prevSpeed)
  _prevSpeed_MoveBits = 0;
  
  _prevTime = ::GetTickCount();
  _elapsedTime = 0;

  INIT_AS_UNDEFINED(_totalBytes_Prev)
  INIT_AS_UNDEFINED(_processed_Prev)
  INIT_AS_UNDEFINED(_packed_Prev)
  INIT_AS_UNDEFINED(_ratio_Prev)
  
  _filesStr_Prev.Empty();

  m_ProgressBar.Attach(GetItem(IDC_PROGRESS1));
  _messageList.Attach(GetItem(IDL_PROGRESS_MESSAGES));
  _messageList.SetUnicodeFormat();
  _messageList.SetExtendedListViewStyle(LVS_EX_FULLROWSELECT);

  _wasCreated = true;
  _dialogCreatedEvent.Set();

  #ifdef Z7_LANG
  LangSetDlgItems(*this, kLangIDs, Z7_ARRAY_SIZE(kLangIDs));
  LangSetDlgItems_Colon(*this, kLangIDs_Colon, Z7_ARRAY_SIZE(kLangIDs_Colon));
  #endif

  CWindow window(GetItem(IDB_PROGRESS_BACKGROUND));
  window.GetText(_background_String);
  _backgrounded_String = _background_String;
  _backgrounded_String.RemoveChar(L'&');

  window = GetItem(IDB_PAUSE);
  window.GetText(_pause_String);

  LangString(IDS_PROGRESS_FOREGROUND, _foreground_String);
  LangString(IDS_CONTINUE, _continue_String);
  LangString(IDS_PROGRESS_PAUSED, _paused_String);

  SetText(_title);
  SetPauseText();
  SetPriorityText();

  _messageList.InsertColumn(0, L"", 40);
  _messageList.InsertColumn(1, L"", 460);
  _messageList.SetColumnWidthAuto(0);
  _messageList.SetColumnWidthAuto(1);

  EnableErrorsControls(false);

// **************** NanaZip Modification Start ****************
  if (!CompressingMode && ShowCompressionInfo)
  {
    wchar_t label[96] = {};
    ::GetDlgItemTextW(*this, IDT_PROGRESS_TOTAL, label, 96);
    SetItemText(IDT_PROGRESS_PACKED, NanaZipDialogLayout::HasChineseText(label)
        ? L"已读压缩数据：" : L"Compressed data read:");
  }
  ShowItem_Bool(IDT_PROGRESS_PACKED, ShowCompressionInfo);
  ShowItem_Bool(IDT_PROGRESS_PACKED_VAL, ShowCompressionInfo);
  ShowItem_Bool(IDT_PROGRESS_RATIO, ShowCompressionInfo);
  ShowItem_Bool(IDT_PROGRESS_RATIO_VAL, ShowCompressionInfo);
  ShowItem_Bool(IDT_PROGRESS_FILE_NAME, true);
  _pathTip = NanaZipProgressLayout::CreatePathTip(*this);
  SetItemText(IDT_PROGRESS_REMAINING_VAL, L"\u2014");
  SetItemText(IDT_PROGRESS_SPEED_VAL, L"\u2014");
  SetItemText(IDT_PROGRESS_RATIO_VAL, L"\u2014");
  _layoutReady = true;
  NanaZipProgressLayout::Metrics(*this, ShowCompressionInfo, true, false).Fit(true);
  RECT client;
  GetClientRect(&client);
  OnSize(0, client.right, client.bottom);
  // The base dialog normalizes button bounds after OnInit returns.
  PostMsg(NanaZipProgressLayout::kRelayout);
// **************** NanaZip Modification End ****************

  if (IconID >= 0)
  {
    HICON icon = LoadIcon(g_hInstance, MAKEINTRESOURCE(IconID));
    // SetIcon(ICON_SMALL, icon);
    SetIcon(ICON_BIG, icon);
  }
  _timer = SetTimer(kTimerID, kTimerElapse);
  #ifdef UNDER_CE
  Foreground();
  #endif

  CheckNeedClose();

  SetTaskbarProgressState();

  return CModalDialog::OnInit();
}

// **************** NanaZip Modification Start ****************
void CProgressDialog::UpdatePathText()
{
  if (!_layoutReady || _checksumResultVisible) return;
  const UString &phase = Sync.Get_Paused() ? _paused_String : _status;
  const UString &path = _filePath.IsEmpty() ? _titleFileName : _filePath;
  NanaZipProgressLayout::SetPath(*this, _pathTip, phase.Ptr(), _title.Ptr(), path.Ptr());
}

bool CProgressDialog::OnSize(WPARAM type, int width, int height)
{
  if (!_layoutReady || type == SIZE_MINIMIZED || width <= 0 || height <= 0) return false;
  if (_checksumResultVisible)
    NanaZipReadOnlyText::LayoutProgressResult(*this, width, height);
  else
  {
    NanaZipProgressLayout::Metrics layout(*this, ShowCompressionInfo, true, _errorsWereDisplayed);
    layout.Layout(width, height, true, _errorsWereDisplayed);
    UpdatePathText();
  }
  return true;
}
// **************** NanaZip Modification End ****************

void CProgressDialog::OnCancel() { Sync.Set_Stopped(true); }
void CProgressDialog::OnOK() { }

void CProgressDialog::SetProgressRange(UInt64 range)
{
  if (range == _progressBar_Range)
    return;
  _progressBar_Range = range;
  INIT_AS_UNDEFINED(_progressBar_Pos)
  _progressConv.Init(range);
  m_ProgressBar.SetRange32(0, _progressConv.Count(range));
}

void CProgressDialog::SetProgressPos(UInt64 pos)
{
  if (pos >= _progressBar_Range ||
      pos <= _progressBar_Pos ||
      pos - _progressBar_Pos >= (_progressBar_Range >> 10))
  {
    m_ProgressBar.SetPos(_progressConv.Count(pos));
    // #ifdef __ITaskbarList3_INTERFACE_DEFINED__
    if (_taskbarList && _hwndForTaskbar)
      _taskbarList->SetProgressValue(_hwndForTaskbar, pos, _progressBar_Range);
    // #endif
    _progressBar_Pos = pos;
  }
}

#define UINT_TO_STR_2(val) { s[0] = (wchar_t)('0' + (val) / 10); s[1] = (wchar_t)('0' + (val) % 10); s += 2; }

void GetTimeString(UInt64 timeValue, wchar_t *s);
void GetTimeString(UInt64 timeValue, wchar_t *s)
{
  UInt64 hours = timeValue / 3600;
  UInt32 seconds = (UInt32)(timeValue - hours * 3600);
  UInt32 minutes = seconds / 60;
  seconds %= 60;
  if (hours > 99)
  {
    ConvertUInt64ToString(hours, s);
    for (; *s != 0; s++);
  }
  else
  {
    UInt32 hours32 = (UInt32)hours;
    UINT_TO_STR_2(hours32)
  }
  *s++ = ':'; UINT_TO_STR_2(minutes)
  *s++ = ':'; UINT_TO_STR_2(seconds)
  *s = 0;
}

// **************** NanaZip Modification Start ****************
// Size/rate display is shared through NanaZipSizeFormat.
// **************** NanaZip Modification End ****************

void CProgressDialog::ShowSize(unsigned id, UInt64 val, UInt64 &prev)
{
  // **************** NanaZip Modification Start ****************
  if (val == prev && (IS_DEFINED_VAL(val) ||
      ::GetWindowTextLengthW(::GetDlgItem(*this, static_cast<int>(id))) > 0))
    return;
  // **************** NanaZip Modification End ****************
  prev = val;
  wchar_t s[40];
  s[0] = 0;
  if (IS_DEFINED_VAL(val))
  {
    // **************** NanaZip Modification Start ****************
    NanaZipSizeFormat::FormatBytes(val, s, sizeof(s) / sizeof(s[0]));
    // **************** NanaZip Modification End ****************
  }
  // **************** NanaZip Modification Start ****************
  else
  {
    wchar_t label[64] = {};
    ::GetDlgItemTextW(*this, IDT_PROGRESS_TOTAL, label, 64);
    ::lstrcpynW(s, NanaZipDialogLayout::HasChineseText(label) ? L"未计算" : L"Not calculated", 40);
  }
  // **************** NanaZip Modification End ****************
  SetItemText(id, s);
}

static void GetChangedString(const UString &newStr, UString &prevStr, bool &hasChanged)
{
  hasChanged = !(prevStr == newStr);
  if (hasChanged)
    prevStr = newStr;
}

static unsigned GetPower32(UInt32 val)
{
  const unsigned kStart = 32;
  UInt32 mask = ((UInt32)1 << (kStart - 1));
  for (unsigned i = kStart;; i--)
  {
    if (i == 0 || (val & mask) != 0)
      return i;
    mask >>= 1;
  }
}

static unsigned GetPower64(UInt64 val)
{
  UInt32 high = (UInt32)(val >> 32);
  if (high == 0)
    return GetPower32((UInt32)val);
  return GetPower32(high) + 32;
}

static UInt64 MyMultAndDiv(UInt64 mult1, UInt64 mult2, UInt64 divider)
{
  unsigned pow1 = GetPower64(mult1);
  unsigned pow2 = GetPower64(mult2);
  while (pow1 + pow2 > 64)
  {
    if (pow1 > pow2) { pow1--; mult1 >>= 1; }
    else             { pow2--; mult2 >>= 1; }
    divider >>= 1;
  }
  UInt64 res = mult1 * mult2;
  if (divider != 0)
    res /= divider;
  return res;
}

void CProgressDialog::UpdateStatInfo(bool showAll)
{
  UInt64 total, completed, totalFiles, completedFiles, inSize, outSize;
  // **************** NanaZip Modification Start ****************
  UInt64 batchTotal, batchCompleted;
  // **************** NanaZip Modification End ****************
  bool filesProgressMode;

  bool titleFileName_Changed;
  bool curFilePath_Changed;
  bool status_Changed;
  unsigned messageCount;
  {
    NSynchronization::CCriticalSectionLock lock(Sync._cs);
    total = Sync._totalBytes;
    completed = Sync._completedBytes;
    totalFiles = Sync._totalFiles;
    completedFiles = Sync._curFiles;
    inSize = Sync._inSize;
    outSize = Sync._outSize;
    filesProgressMode = Sync._filesProgressMode;
    // **************** NanaZip Modification Start ****************
    batchTotal = Sync._batchArchivesTotal;
    batchCompleted = Sync._batchArchivesCompleted;
    // **************** NanaZip Modification End ****************

    GetChangedString(Sync._titleFileName, _titleFileName, titleFileName_Changed);
    GetChangedString(Sync._filePath, _filePath, curFilePath_Changed);
    GetChangedString(Sync._status, _status, status_Changed);
    if (_isDir != Sync._isDir)
    {
      curFilePath_Changed = true;
      _isDir = Sync._isDir;
    }
    messageCount = Sync.Messages.Size();
  }

  UInt32 curTime = ::GetTickCount();

  // **************** NanaZip Modification Start ****************
  const UInt64 progressTotal = batchTotal != 0 ? batchTotal : (filesProgressMode ? totalFiles : total);
  const UInt64 progressCompleted = batchTotal != 0 ? batchCompleted : (filesProgressMode ? completedFiles : completed);
  // **************** NanaZip Modification End ****************
  {
    if (IS_UNDEFINED_VAL(progressTotal))
    {
      // SetPos(0);
      // SetRange(progressCompleted);
    }
    else
    {
      if (_progressBar_Pos != 0 || progressCompleted != 0 ||
          (_progressBar_Range == 0 && progressTotal != 0))
      {
        SetProgressRange(progressTotal);
        SetProgressPos(progressCompleted);
      }
    }
  }

  ShowSize(IDT_PROGRESS_TOTAL_VAL, total, _totalBytes_Prev);

  _elapsedTime += (curTime - _prevTime);
  _prevTime = curTime;
  UInt64 elapsedSec = _elapsedTime / 1000;
  bool elapsedChanged = false;
  if (elapsedSec != _prevElapsedSec)
  {
    _prevElapsedSec = elapsedSec;
    elapsedChanged = true;
    wchar_t s[40];
    GetTimeString(elapsedSec, s);
    SetItemText(IDT_PROGRESS_ELAPSED_VAL, s);
  }

  bool needSetTitle = false;
  if (elapsedChanged || showAll)
  {
// **************** NanaZip Modification Start ****************
    if (messageCount > _numPostedMessages)
      UpdateMessagesDialog();
// **************** NanaZip Modification End ****************

    if (progressCompleted != 0)
    {
      if (IS_UNDEFINED_VAL(progressTotal))
      {
        if (IS_DEFINED_VAL(_prevRemainingSec))
        {
          INIT_AS_UNDEFINED(_prevRemainingSec)
          SetItemText(IDT_PROGRESS_REMAINING_VAL, L"\u2014");
        }
      }
      else
      {
        UInt64 remainingTime = 0;
        if (progressCompleted < progressTotal)
          remainingTime = MyMultAndDiv(_elapsedTime, progressTotal - progressCompleted, progressCompleted);
        UInt64 remainingSec = remainingTime / 1000;
        if (remainingSec != _prevRemainingSec)
        {
          _prevRemainingSec = remainingSec;
          wchar_t s[40];
          GetTimeString(remainingSec, s);
          SetItemText(IDT_PROGRESS_REMAINING_VAL, s);
        }
      }
      {
        const UInt64 elapsedTime = (_elapsedTime == 0) ? 1 : _elapsedTime;
        // 22.02: progressCompleted can be for number of files
        // **************** NanaZip Modification Start ****************
        const UInt64 v = MyMultAndDiv(IS_DEFINED_VAL(completed) ? completed : 0,
            1000, elapsedTime);
        if (IS_DEFINED_VAL(completed) && v != _prevSpeed)
        {
          _prevSpeed = v;
          wchar_t s[64];
          NanaZipSizeFormat::FormatBytes(v, s, sizeof(s) / sizeof(s[0]), true);
          SetItemText(IDT_PROGRESS_SPEED_VAL, s);
        }
        // **************** NanaZip Modification End ****************
      }
    }

    {
      UInt64 percent = 0;
      {
        if (IS_DEFINED_VAL(progressTotal))
        {
          percent = progressCompleted * 100;
          if (progressTotal != 0)
            percent /= progressTotal;
        }
      }
      if (percent != _prevPercentValue)
      {
        _prevPercentValue = percent;
        needSetTitle = true;
      }
    }
    
    {
      wchar_t s[64];
      
      ConvertUInt64ToString(completedFiles, s);
      // **************** NanaZip Modification Start ****************
      if (IS_DEFINED_VAL(totalFiles))
      {
        MyStringCat(s, L" / ");
        ConvertUInt64ToString(totalFiles, s + MyStringLen(s));
      }
      // **************** NanaZip Modification End ****************
      if (_filesStr_Prev != s)
      {
        _filesStr_Prev = s;
        SetItemText(IDT_PROGRESS_FILES_VAL, s);
      }

    }

// **************** NanaZip Modification Start ****************
    if ((!progressCompleted || IS_UNDEFINED_VAL(completed)) && IS_DEFINED_VAL(_prevSpeed))
    {
      INIT_AS_UNDEFINED(_prevSpeed)
      SetItemText(IDT_PROGRESS_SPEED_VAL, L"\u2014");
    }
    if ((!progressCompleted || IS_UNDEFINED_VAL(progressTotal)) && IS_DEFINED_VAL(_prevRemainingSec))
    {
      INIT_AS_UNDEFINED(_prevRemainingSec)
      SetItemText(IDT_PROGRESS_REMAINING_VAL, L"\u2014");
    }
// **************** NanaZip Modification End ****************
    const UInt64 packSize   = CompressingMode ? outSize : inSize;
    const UInt64 unpackSize = CompressingMode ? inSize : outSize;

// **************** NanaZip Modification Start ****************
    if ((!unpackSize || IS_UNDEFINED_VAL(unpackSize) || IS_UNDEFINED_VAL(packSize)) &&
        IS_DEFINED_VAL(_ratio_Prev))
    {
      INIT_AS_UNDEFINED(_ratio_Prev)
      SetItemText(IDT_PROGRESS_RATIO_VAL, L"\u2014");
    }
// **************** NanaZip Modification End ****************
    if (IS_UNDEFINED_VAL(unpackSize) &&
        IS_UNDEFINED_VAL(packSize))
    {
      ShowSize(IDT_PROGRESS_PROCESSED_VAL, completed, _processed_Prev);
      ShowSize(IDT_PROGRESS_PACKED_VAL, UNDEFINED_VAL, _packed_Prev);
    }
    else
    {
      ShowSize(IDT_PROGRESS_PROCESSED_VAL, unpackSize, _processed_Prev);
      ShowSize(IDT_PROGRESS_PACKED_VAL, packSize, _packed_Prev);
      
      if (IS_DEFINED_VAL(packSize) &&
          IS_DEFINED_VAL(unpackSize) &&
          unpackSize != 0)
      {
        wchar_t s[32];
        const UInt64 ratio = packSize * 100 / unpackSize;
        if (_ratio_Prev != ratio)
        {
          _ratio_Prev = ratio;
          wchar_t *dest = ConvertUInt64ToString(ratio, s);
          dest[0] = '%';
          dest[1] = 0;
          SetItemText(IDT_PROGRESS_RATIO_VAL, s);
        }
      }
    }
  }

  if (needSetTitle || titleFileName_Changed)
    SetTitleText();

// **************** NanaZip Modification Start ****************
  if (status_Changed || curFilePath_Changed || titleFileName_Changed)
    UpdatePathText();
// **************** NanaZip Modification End ****************
}

bool CProgressDialog::OnTimer(WPARAM /* timerID */, LPARAM /* callback */)
{
  if (Sync.Get_Paused())
    return true;
  CheckNeedClose();
  UpdateStatInfo(false);
  return true;
}

struct CWaitCursor
{
  HCURSOR _waitCursor;
  HCURSOR _oldCursor;
  CWaitCursor()
  {
    _waitCursor = LoadCursor(NULL, IDC_WAIT);
    if (_waitCursor != NULL)
      _oldCursor = SetCursor(_waitCursor);
  }
  ~CWaitCursor()
  {
    if (_waitCursor != NULL)
      SetCursor(_oldCursor);
  }
};

// **************** NanaZip Modification Start ****************
void CProgressDialog::ModernPause()
{
    bool Paused = !this->Sync.Get_Paused();
    this->Sync.Set_Paused(Paused);
    ::K7ModernSetProgressWindowPausedMode(this->_window, Paused);
}

void CProgressDialog::ModernUpdateStatus()
{
    K7_PROGRESS_WINDOW_STATUS Status = {};
    std::wstring Title = std::wstring(
        this->_title.Ptr(),
        this->_title.Len());
    std::wstring FilePath;
    std::wstring StatusMessage;
    {
        NSynchronization::CCriticalSectionLock Lock(this->Sync._cs);
        Status.BytesProgressMode = !this->Sync._filesProgressMode;
        Status.CompressionMode = this->CompressingMode;
        Status.HaveError = !this->Sync.Messages.IsEmpty();
        {
            // Keep archive paths out of the operation heading.
            Status.Title = Title.c_str();
        }
        {
            FilePath = std::wstring(
                this->Sync._filePath.Ptr(),
                this->Sync._filePath.Len());
            // **************** NanaZip Modification Start ****************
            if (FilePath.empty())
                FilePath.assign(this->Sync._titleFileName.Ptr(), this->Sync._titleFileName.Len());
            // **************** NanaZip Modification End ****************
            Status.FilePath = FilePath.c_str();
        }
        Status.TotalSize = this->Sync._totalBytes;
        Status.ProcessedSize = this->Sync._completedBytes;
        Status.TotalFiles = this->Sync._totalFiles;
        Status.ProcessedFiles = this->Sync._curFiles;
        // **************** NanaZip Modification Start ****************
        if (this->Sync._batchArchivesTotal != 0)
        {
            Status.BytesProgressMode = false;
            Status.TotalFiles = this->Sync._batchArchivesTotal;
            Status.ProcessedFiles = this->Sync._batchArchivesCompleted;
        }
        // **************** NanaZip Modification End ****************
        Status.InputSize = this->Sync._inSize;
        Status.OutputSize = this->Sync._outSize;
        {
            StatusMessage = std::wstring(
                this->Sync._status.Ptr(),
                this->Sync._status.Len());
            Status.Status = StatusMessage.c_str();
        }
    }
    ::K7ModernUpdateProgressWindowStatus(this->_window, &Status);
}

bool CProgressDialog::ModernExternalCloseMessage()
{
    this->ModernUpdateStatus();

    this->ProcessWasFinished_GuiVirt();

    bool HaveMessages = false;
    CProgressFinalMessage FinalMessage = {};
    {
        NSynchronization::CCriticalSectionLock Lock(this->Sync._cs);
        HaveMessages = !Sync.Messages.IsEmpty();
        FinalMessage = Sync.FinalMessage;
    }

    bool ShowMessages = HaveMessages;

    std::wstring Title;
    std::wstring Content;

    if (!FinalMessage.ErrorMessage.Message.IsEmpty())
    {
        this->MessagesDisplayed = true;

        ShowMessages = true;
        Title = std::wstring(
            FinalMessage.ErrorMessage.Title.Ptr(),
            FinalMessage.ErrorMessage.Title.Len());
        Content = std::wstring(
            FinalMessage.ErrorMessage.Message.Ptr(),
            FinalMessage.ErrorMessage.Message.Len());
    }
    else if (!HaveMessages)
    {
        this->MessagesDisplayed = true;

        if (!FinalMessage.OkMessage.Message.IsEmpty())
        {
            ShowMessages = true;
            Title = std::wstring(
                FinalMessage.OkMessage.Title.Ptr(),
                FinalMessage.OkMessage.Title.Len());
            Content = std::wstring(
                FinalMessage.OkMessage.Message.Ptr(),
                FinalMessage.OkMessage.Message.Len());
        }
    }

    if (ShowMessages && !this->_cancelWasPressed)
    {
        this->_waitCloseByCancelButton = true;
        if (HaveMessages)
        {
            NSynchronization::CCriticalSectionLock Lock(this->Sync._cs);
            for (unsigned i = 0; i < this->Sync.Messages.Size(); ++i)
            {
                if (!Content.empty())
                {
                    Content.append(L"--------------------------------\r\n");
                }
                Content.append(this->Sync.Messages[i]);
                Content.append(L"\r\n");
            }
        }

        if (Title.empty())
        {
            Title = std::wstring(this->_title.Ptr(), this->_title.Len());
            if (Title.empty())
            {
                Title = L"NanaZip";
            }
        }

        // The progress window stays alive until the result dialog returns, so
        // it has to be hidden first, otherwise both windows are stacked on
        // screen at the same time.
        ::ShowWindow(*this, SW_HIDE);
        ::K7ModernShowInformationDialog(
            ::GetWindow(*this, GW_OWNER),
            Title.c_str(),
            Content.c_str());
        this->MessagesDisplayed = true;
        this->Destroy();
        return true;
    }

    this->Destroy();

    return true;
}

bool CProgressDialog::ModernCancel()
{
    if (this->_waitCloseByCancelButton)
    {
        this->MessagesDisplayed = true;
        this->Destroy();
        return false;
    }

    if (this->_cancelWasPressed)
        return true;

    bool PreviousPaused = this->Sync.Get_Paused();

    if (!PreviousPaused)
    {
        this->ModernPause();
    }

    this->_inCancelMessageBox = true;
    const int res = ::MessageBoxW(
        *this,
        ::LangString(IDS_PROGRESS_ASK_CANCEL),
        this->_title,
        MB_YESNOCANCEL);
    this->_inCancelMessageBox = false;
    if (res == IDYES)
        this->_cancelWasPressed = true;

    if (!PreviousPaused)
    {
        this->ModernPause();
    }

    if (this->_externalCloseMessageWasReceived)
    {
        /* we have received kCloseMessage while we were in MessageBoxW().
           so we call OnExternalCloseMessage() here.
           it can show MessageBox and it can close dialog */
        this->ModernExternalCloseMessage();
        return true;
    }

    if (!this->_cancelWasPressed)
        return true;

    this->MessagesDisplayed = true;
    // we will call Sync.Set_Stopped(true) in OnButtonClicked() : OnCancel()
    this->Sync.Set_Stopped(true);

    return false;
}

bool CProgressDialog::ModernMessageRouter(UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_COMMAND:
    {
        int Code = HIWORD(wParam);
        int ItemID = LOWORD(wParam);
        if (BN_CLICKED == Code)
        {
            if (IDCANCEL == ItemID)
            {
                if (this->ModernCancel())
                {
                    return true;
                }
            }
            else if (K7_PROGRESS_WINDOW_COMMAND_PAUSE == ItemID)
            {
                this->ModernPause();
                return true;
            }
        }
        return false;
    }
    case WM_TIMER:
    {
        if (this->Sync.Get_Paused())
        {
            return true;
        }
        this->CheckNeedClose();
        this->ModernUpdateStatus();
        return true;
    }
    case kCloseMessage:
    {
        if (this->_timer)
        {
            /* 21.03 : KillTimer(kTimerID) instead of KillTimer(_timer).
               But (_timer == kTimerID) in Win10. So it worked too */
            this->KillTimer(kTimerID);
            this->_timer = 0;
        }
        if (this->_inCancelMessageBox)
        {
            /* if user is in MessageBox(), we will call OnExternalCloseMessage()
               later, when MessageBox() will be closed */
            this->_externalCloseMessageWasReceived = true;
            break;
        }
        return this->ModernExternalCloseMessage();
    }
    case WM_CLOSE:
    {
        if (this->ModernCancel())
        {
            return true;
        }
        return false;
    }
    default:
        break;
    }
    return false;
}

LRESULT CALLBACK CProgressDialog::ModernWindowHandler(
    _In_ HWND hWnd,
    _In_ UINT uMsg,
    _In_ WPARAM wParam,
    _In_ LPARAM lParam,
    _In_ UINT_PTR uIdSubclass,
    _In_ DWORD_PTR dwRefData)
{
    UNREFERENCED_PARAMETER(uIdSubclass);

    CProgressDialog* Instance =
        reinterpret_cast<CProgressDialog*>(dwRefData);
    if (Instance)
    {
        if (Instance->m_FirstRun)
        {
            Instance->m_FirstRun = false;
            Instance->_window = hWnd;
            Instance->_wasCreated = true;
            Instance->_dialogCreatedEvent.Set();
            Instance->_timer = Instance->SetTimer(kTimerID, kTimerElapse);
            Instance->CheckNeedClose();
        }
        if (Instance->ModernMessageRouter(uMsg, wParam, lParam))
        {
            return 0;
        }
    }

    return ::DefSubclassProc(
        hWnd,
        uMsg,
        wParam,
        lParam);
}
// **************** NanaZip Modification End ****************

// **************** NanaZip Modification Start ****************
static ULONGLONG ProgressClockMs()
{
  using namespace std::chrono;
  return static_cast<ULONGLONG>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

ULONGLONG CProgressDialog::BatchProgressDeadline()
{
  return ProgressClockMs() + kCreateDelay;
}

void CProgressDialog::UseBatchDeadline(ULONGLONG deadline)
{
  if (!deadline) return;
  const ULONGLONG now = ProgressClockMs();
  if (now < deadline)
  {
    _createDelay = static_cast<DWORD>(deadline - now);
    WaitMode = true;
  }
}
// **************** NanaZip Modification End ****************

INT_PTR CProgressDialog::Create(const UString &title, NWindows::CThread &thread, HWND wndParent)
{
  INT_PTR res = 0;
  try
  {
    if (WaitMode)
    {
      CWaitCursor waitCursor;
      HANDLE h[] = { thread, _createDialogEvent };
      
      const DWORD res2 = WaitForMultipleObjects(Z7_ARRAY_SIZE(h), h, FALSE, _createDelay);
      if (res2 == WAIT_OBJECT_0 && !Sync.ThereIsMessage())
        return 0;
    }
    _title = title;
    // **************** NanaZip Modification Start ****************
#if 0 // ******** Annotated 7-Zip Mainline Source Code snippet Start ********
    BIG_DIALOG_SIZE(360, 192);
    res = CModalDialog::Create(SIZED_DIALOG(IDD_PROGRESS), wndParent);
#endif // ******** Annotated 7-Zip Mainline Source Code snippet End ********
    if (::K7ModernAvailable())
    {
        res = ::K7ModernShowProgressWindow(
            wndParent,
            this->_title.Ptr(),
            this->ShowCompressionInfo,
            CProgressDialog::ModernWindowHandler,
            this);
    }
    else
    {
        BIG_DIALOG_SIZE(360, 192);
        res = CModalDialog::Create(SIZED_DIALOG(IDD_PROGRESS), wndParent);
    }
    // **************** NanaZip Modification End ****************
  }
  catch(...)
  {
    _wasCreated = true;
    _dialogCreatedEvent.Set();
  }
  thread.Wait_Close();
  if (!MessagesDisplayed)
  if (!g_DisableUserQuestions)
  {
    // **************** NanaZip Modification Start ****************
    //MessageBoxW(wndParent, L"Progress Error", L"7-Zip", MB_ICONERROR);
    MessageBoxW(wndParent, L"Progress Error", L"xZip", MB_ICONERROR);
    // **************** NanaZip Modification End ****************
  }
  return res;
}

// **************** NanaZip Modification Start ****************
bool CProgressDialog::ShowChecksumResult(const UString &title, const UString &rows)
{
  if (!::IsWindow(*this) || _cancelWasPressed || _checksumResultVisible || Sync.Get_Stopped()) return false;
  {
    NSynchronization::CCriticalSectionLock lock(Sync._cs);
    if (!Sync.Messages.IsEmpty() ||
        !Sync.FinalMessage.ErrorMessage.Message.IsEmpty()) return false;
  }
  const bool chinese = NanaZipDialogLayout::HasChineseText(title.Ptr());
  UString text = rows;
  wchar_t elapsed[64] = {};
  ::GetDlgItemTextW(*this, IDT_PROGRESS_ELAPSED_VAL, elapsed, 64);
  if (*elapsed)
  {
    text += chinese ? L"\r\n已用时间：\t" : L"\r\nElapsed time:\t";
    text += elapsed;
  }
  HFONT font = (HFONT)::SendMessageW(GetItem(IDT_PROGRESS_ELAPSED), WM_GETFONT, 0, 0);
  HWND view = NanaZipReadOnlyText::CreateProgressResult(*this, text.Ptr(), font);
  if (!view)
  {
    Sync.AddError_Message(chinese ? L"无法显示校验结果" : L"Could not display checksum results");
    UpdateStatInfo(true);
    return false;
  }
  _checksumResultVisible = true;
  ::SendMessageW(*this, DM_SETDEFID, IDCANCEL, 0);
  SetText(chinese ? L"校验完成" : L"Checksum complete");
  NanaZipReadOnlyText::FitContent(*this, view, IDCANCEL, true);
  NormalizeSize();
  RECT client;
  GetClientRect(&client);
  NanaZipReadOnlyText::LayoutProgressResult(*this, client.right, client.bottom);
  ::SetFocus(view);
  return true;
}
// **************** NanaZip Modification End ****************

bool CProgressDialog::OnExternalCloseMessage()
{
  // it doesn't work if there is MessageBox.
  // #ifdef __ITaskbarList3_INTERFACE_DEFINED__
  SetTaskbarProgressState(TBPF_NOPROGRESS);
  // #endif
  // AddToTitle(L"Finished ");
  // SetText(L"Finished2 ");

  UpdateStatInfo(true);
  
  SetItemText(IDCANCEL, LangString(IDS_CLOSE));
  ::SendMessage(GetItem(IDCANCEL), BM_SETSTYLE, BS_DEFPUSHBUTTON, MAKELPARAM(TRUE, 0));
  HideItem(IDB_PROGRESS_BACKGROUND);
  HideItem(IDB_PAUSE);

  ProcessWasFinished_GuiVirt();

  bool thereAreMessages;
  CProgressFinalMessage fm;
  {
    NSynchronization::CCriticalSectionLock lock(Sync._cs);
    thereAreMessages = !Sync.Messages.IsEmpty();
    fm = Sync.FinalMessage;
  }

  if (!fm.ErrorMessage.Message.IsEmpty())
  {
    MessagesDisplayed = true;
    // **************** NanaZip Modification Start ****************
    /*if (fm.ErrorMessage.Title.IsEmpty())
      fm.ErrorMessage.Title = "7-Zip";*/
    if (fm.ErrorMessage.Title.IsEmpty())
      fm.ErrorMessage.Title = "xZip";
    // **************** NanaZip Modification End ****************
    if (!g_DisableUserQuestions)
      MessageBoxW(*this, fm.ErrorMessage.Message, fm.ErrorMessage.Title, MB_ICONERROR);
  }
  else if (!thereAreMessages)
  {
    MessagesDisplayed = true;

    if (!fm.OkMessage.Message.IsEmpty())
    {
      // **************** NanaZip Modification Start ****************
      /*if (fm.OkMessage.Title.IsEmpty())
        fm.OkMessage.Title = "7-Zip";*/
      if (fm.OkMessage.Title.IsEmpty())
        fm.OkMessage.Title = "xZip";
      // **************** NanaZip Modification End ****************
      if (!g_DisableUserQuestions)
        MessageBoxW(*this, fm.OkMessage.Message, fm.OkMessage.Title, MB_OK);
    }
  }

  if (!g_DisableUserQuestions)
  if (thereAreMessages && !_cancelWasPressed)
  {
    _waitCloseByCancelButton = true;
    UpdateMessagesDialog();
    return true;
  }

  // **************** NanaZip Modification Start ****************
  if (_checksumResultVisible)
  {
    _waitCloseByCancelButton = true;
    return true;
  }
  // **************** NanaZip Modification End ****************
  End(0);
  return true;
}

bool CProgressDialog::OnMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  // **************** NanaZip Modification Start ****************
  if (message == WM_DESTROY)
  {
    _layoutReady = false;
    if (_pathTip) ::DestroyWindow(_pathTip);
    _pathTip = nullptr;
  }
  if (_layoutReady && !_checksumResultVisible)
  {
    if (message == WM_GETMINMAXINFO)
    {
      RECT outer = {}, work = {};
      NanaZipProgressLayout::Metrics layout(*this, ShowCompressionInfo, true, _errorsWereDisplayed);
      const SIZE size = layout.MinimumOuter(outer, work);
      reinterpret_cast<MINMAXINFO *>(lParam)->ptMinTrackSize = { size.cx, size.cy };
      return true;
    }
    if (message == NanaZipProgressLayout::kDpiChanged)
      PostMsg(NanaZipProgressLayout::kRelayout);
    if (message == NanaZipProgressLayout::kRelayout)
    {
      NanaZipProgressLayout::Metrics layout(*this, ShowCompressionInfo, true, _errorsWereDisplayed);
      layout.Fit(false);
      RECT client;
      GetClientRect(&client);
      OnSize(0, client.right, client.bottom);
      return true;
    }
  }
  if (_checksumResultVisible && message == NanaZipReadOnlyText::kCopySelectionMessage)
  {
    NWindows::ClipboardSetText(*this, UString(reinterpret_cast<const wchar_t *>(lParam)));
    return true;
  }
  // **************** NanaZip Modification End ****************
  switch (message)
  {
    case kCloseMessage:
    {
      if (_timer)
      {
        /* 21.03 : KillTimer(kTimerID) instead of KillTimer(_timer).
           But (_timer == kTimerID) in Win10. So it worked too */
        KillTimer(kTimerID);
        _timer = 0;
      }
      if (_inCancelMessageBox)
      {
        /* if user is in MessageBox(), we will call OnExternalCloseMessage()
           later, when MessageBox() will be closed */
        _externalCloseMessageWasReceived = true;
        break;
      }
      return OnExternalCloseMessage();
    }
    /*
    case WM_SETTEXT:
    {
      if (_timer == 0)
        return true;
      break;
    }
    */
  }
  return CModalDialog::OnMessage(message, wParam, lParam);
}

void CProgressDialog::SetTitleText()
{
  // **************** NanaZip Modification Start ****************
  // Native fallback follows the same concise-caption rule as XAML progress.
  UInt64 total, completed;
  {
    NSynchronization::CCriticalSectionLock lock(Sync._cs);
    total = Sync._batchArchivesTotal;
    completed = Sync._batchArchivesCompleted;
  }
  UString title = _title;
  if (total != 0)
  {
    title += L" (";
    title.Add_UInt64(completed < total ? completed + 1 : total);
    title += L" / ";
    title.Add_UInt64(total);
    title += L')';
  }
  SetText(title);
  // **************** NanaZip Modification End ****************
}

void CProgressDialog::SetPauseText()
{
  SetItemText(IDB_PAUSE, Sync.Get_Paused() ? _continue_String : _pause_String);
// **************** NanaZip Modification Start ****************
  UpdatePathText();
// **************** NanaZip Modification End ****************
  SetTitleText();
}

void CProgressDialog::OnPauseButton()
{
  bool paused = !Sync.Get_Paused();
  Sync.Set_Paused(paused);
  UInt32 curTime = ::GetTickCount();
  if (paused)
    _elapsedTime += (curTime - _prevTime);
  SetTaskbarProgressState();
  _prevTime = curTime;
  SetPauseText();
}

void CProgressDialog::SetPriorityText()
{
  SetItemText(IDB_PROGRESS_BACKGROUND, _background ?
      _foreground_String :
      _background_String);
  SetTitleText();
}

void CProgressDialog::OnPriorityButton()
{
  _background = !_background;
  #ifndef UNDER_CE
  SetPriorityClass(GetCurrentProcess(), _background ? IDLE_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
  #endif
  SetPriorityText();
}

void CProgressDialog::AddMessageDirect(LPCWSTR message, bool needNumber)
{
  wchar_t sz[16];
  sz[0] = 0;
  if (needNumber)
    ConvertUInt32ToString(_numMessages + 1, sz);
  const unsigned itemIndex = _messageStrings.Size(); // _messageList.GetItemCount();
  if (_messageList.InsertItem(itemIndex, sz) == (int)itemIndex)
  {
    _messageList.SetSubItem(itemIndex, 1, message);
    _messageStrings.Add(message);
  }
}

// **************** NanaZip Modification Start ****************
void CProgressDialog::AddMessage(LPCWSTR message, bool isError)
// **************** NanaZip Modification End ****************
{
  UString s = message;
  bool needNumber = isError;
  while (!s.IsEmpty())
  {
    const int pos = s.Find(L'\n');
    if (pos < 0)
      break;
    AddMessageDirect(s.Left((unsigned)pos), needNumber);
    needNumber = false;
    s.DeleteFrontal((unsigned)pos + 1);
  }
  AddMessageDirect(s, needNumber);
  if (isError) _numMessages++;
}

static unsigned GetNumDigits(unsigned val)
{
  unsigned i = 0;
  for (;;)
  {
    i++;
    val /= 10;
    if (val == 0)
      return i;
  }
}

void CProgressDialog::UpdateMessagesDialog()
{
  UStringVector messages;
  CBoolVector isError;
  {
    NSynchronization::CCriticalSectionLock lock(Sync._cs);
    const unsigned num = Sync.Messages.Size();
    if (num > _numPostedMessages)
    {
      messages.ClearAndReserve(num - _numPostedMessages);
      isError.ClearAndReserve(num - _numPostedMessages);
      for (unsigned i = _numPostedMessages; i < num; i++)
      {
        messages.AddInReserved(Sync.Messages[i]);
        isError.AddInReserved(Sync.ContextLines.FindInSorted(i) < 0);
      }
      _numPostedMessages = num;
    }
  }
  if (!messages.IsEmpty())
  {
    FOR_VECTOR (i, messages)
      AddMessage(messages[i], isError[i]);
    wchar_t count[32];
    ConvertUInt32ToString(_numMessages, count);
    SetItemText(IDT_PROGRESS_ERRORS_VAL, count);
    if (_numMessages && !_errorsWereDisplayed)
    {
      _errorsWereDisplayed = true;
      EnableErrorsControls(true);
      SetTaskbarProgressState();
    }
    // SetColumnWidthAuto() can be slow for big number of files.
    if (_numPostedMessages < 1000000 || _numAutoSizeMessages < 100)
    if (_numAutoSizeMessages < 100 ||
        GetNumDigits(_numPostedMessages) >
        GetNumDigits(_numAutoSizeMessages))
    {
      _messageList.SetColumnWidthAuto(0);
      _messageList.SetColumnWidthAuto(1);
      _numAutoSizeMessages = _numPostedMessages;
    }
  }
}


bool CProgressDialog::OnButtonClicked(unsigned buttonID, HWND buttonHWND)
{
  switch (buttonID)
  {
    // case IDOK: // if IDCANCEL is not DEFPUSHBUTTON
    case IDCANCEL:
    {
      if (_waitCloseByCancelButton)
      {
        MessagesDisplayed = true;
        End(IDCLOSE);
        break;
      }
      
      if (_cancelWasPressed)
        return true;
        
      const bool paused = Sync.Get_Paused();
      
      if (!paused)
      {
        OnPauseButton();
      }

      _inCancelMessageBox = true;
      const int res = ::MessageBoxW(*this, LangString(IDS_PROGRESS_ASK_CANCEL), _title, MB_YESNOCANCEL);
      _inCancelMessageBox = false;
      if (res == IDYES)
        _cancelWasPressed = true;
      
      if (!paused)
      {
        OnPauseButton();
      }

      if (_externalCloseMessageWasReceived)
      {
        /* we have received kCloseMessage while we were in MessageBoxW().
           so we call OnExternalCloseMessage() here.
           it can show MessageBox and it can close dialog */
        OnExternalCloseMessage();
        return true;
      }

      if (!_cancelWasPressed)
        return true;

      MessagesDisplayed = true;
      // we will call Sync.Set_Stopped(true) in OnButtonClicked() : OnCancel()
      break;
    }

    case IDB_PAUSE:
      OnPauseButton();
      return true;
    case IDB_PROGRESS_BACKGROUND:
      OnPriorityButton();
      return true;
  }
  return CModalDialog::OnButtonClicked(buttonID, buttonHWND);
}

void CProgressDialog::CheckNeedClose()
{
  if (_needClose)
  {
    PostMsg(kCloseMessage);
    _needClose = false;
  }
}

void CProgressDialog::ProcessWasFinished()
{
  // Set Window title here.
  if (!WaitMode)
    WaitCreating();
  
  if (_wasCreated)
    PostMsg(kCloseMessage);
  else
    _needClose = true;
}


bool CProgressDialog::OnNotify(UINT /* controlID */, LPNMHDR header)
{
  if (header->hwndFrom != _messageList)
    return false;
  switch (header->code)
  {
    case LVN_KEYDOWN:
    {
      LPNMLVKEYDOWN keyDownInfo = LPNMLVKEYDOWN(header);
      switch (keyDownInfo->wVKey)
      {
        case 'A':
        {
          if (IsKeyDown(VK_CONTROL))
          {
            _messageList.SelectAll();
            return true;
          }
          break;
        }
        case VK_INSERT:
        case 'C':
        {
          if (IsKeyDown(VK_CONTROL))
          {
            CopyToClipboard();
            return true;
          }
          break;
        }
      }
    }
  }
  return false;
}


static void ListView_GetSelected(NControl::CListView &listView, CUIntVector &vector)
{
  vector.Clear();
  int index = -1;
  for (;;)
  {
    index = listView.GetNextSelectedItem(index);
    if (index < 0)
      break;
    vector.Add((unsigned)index);
  }
}


void CProgressDialog::CopyToClipboard()
{
  CUIntVector indexes;
  ListView_GetSelected(_messageList, indexes);
  UString s;
  unsigned numIndexes = indexes.Size();
  if (numIndexes == 0)
    numIndexes = (unsigned)_messageList.GetItemCount();
  
  for (unsigned i = 0; i < numIndexes; i++)
  {
    const unsigned index = (i < indexes.Size() ? indexes[i] : i);
    // s.Add_UInt32(index);
    // s += ": ";
    s += _messageStrings[index];
    {
      s +=
        #ifdef _WIN32
          "\r\n"
        #else
          "\n"
        #endif
        ;
    }
  }
  
  ClipboardSetText(*this, s);
}


static THREAD_FUNC_DECL MyThreadFunction(void *param)
{
  CProgressThreadVirt *p = (CProgressThreadVirt *)param;
  try
  {
    p->Process();
    p->ThreadFinishedOK = true;
  }
  catch (...) { p->Result = E_FAIL; }
  return 0;
}


HRESULT CProgressThreadVirt::Create(const UString &title, HWND parentWindow)
{
  NWindows::CThread thread;
  const WRes wres = thread.Create(MyThreadFunction, this);
  if (wres != 0)
    return HRESULT_FROM_WIN32(wres);
  CProgressDialog::Create(title, thread, parentWindow);
  return S_OK;
}

static void AddMessageToString(UString &dest, const UString &src)
{
  if (!src.IsEmpty())
  {
    if (!dest.IsEmpty())
      dest.Add_LF();
    dest += src;
  }
}

void CProgressThreadVirt::Process()
{
  CProgressCloser closer(*this);
  UString m;
  try { Result = ProcessVirt(); }
  catch(const wchar_t *s) { m = s; }
  catch(const UString &s) { m = s; }
  catch(const char *s) { m = GetUnicodeString(s); }
  catch(int v)
  {
    m = "Error #";
    m.Add_UInt32((unsigned)v);
  }
  catch(...) { m = "Error"; }
  if (Result != E_ABORT)
  {
    if (m.IsEmpty() && Result != S_OK)
      m = HResultToMessage(Result);
  }
  AddMessageToString(m, FinalMessage.ErrorMessage.Message);

  {
    FOR_VECTOR(i, ErrorPaths)
    {
      if (i >= 32)
        break;
      AddMessageToString(m, fs2us(ErrorPaths[i]));
    }
  }

  CProgressSync &sync = Sync;
  NSynchronization::CCriticalSectionLock lock(sync._cs);
  if (m.IsEmpty())
  {
    if (!FinalMessage.OkMessage.Message.IsEmpty())
      sync.FinalMessage.OkMessage = FinalMessage.OkMessage;
  }
  else
  {
    sync.FinalMessage.ErrorMessage.Message = m;
    if (Result == S_OK)
      Result = E_FAIL;
  }
}

UString HResultToMessage(HRESULT errorCode)
{
  if (errorCode == E_OUTOFMEMORY)
    return LangString(IDS_MEM_ERROR);
  else
    return NError::MyFormatMessage(errorCode);
}
