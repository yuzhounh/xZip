// WorkDir.h

#ifndef __WORK_DIR_H
#define __WORK_DIR_H

#include "../../../Windows/FileDir.h"

// **************** NanaZip Modification Start ****************
#ifdef _WIN32
#include "../../../Windows/FileName.h"
#include <K7User.XZipFileCommit.h>
#endif
// **************** NanaZip Modification End ****************

#include "../../Common/FileStreams.h"

#include "ZipRegistry.h"

FString GetWorkDir(const NWorkDir::CInfo &workDirInfo, const FString &path, FString &fileName);

class CWorkDirTempFile
{
  FString _originalPath;
  NWindows::NFile::NDir::CTempFile _tempFile;
  // **************** NanaZip Modification Start ****************
  #ifdef _WIN32
  XZipFileCommit::CFileSnapshot _originalTarget;
  #endif
  // **************** NanaZip Modification End ****************
  COutFileStream *_outStreamSpec;
public:
  CMyComPtr<IOutStream> OutStream;

  HRESULT CreateTempFile(const FString &originalPath);
  HRESULT MoveToOriginal(bool deleteOriginal);
};

#endif
