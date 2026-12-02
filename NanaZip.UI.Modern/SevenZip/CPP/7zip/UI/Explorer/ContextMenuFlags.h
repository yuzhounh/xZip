// ContextMenuFlags.h

#ifndef __CONTEXT_MENU_FLAGS_H
#define __CONTEXT_MENU_FLAGS_H

namespace NContextMenuFlags
{
  const UInt32 kExtract = 1 << 0;
  const UInt32 kExtractHere = 1 << 1;
  const UInt32 kExtractTo = 1 << 2;
// **************** NanaZip Modification Start ****************
  const UInt32 kExtractHereSmart = 1 << 3;
// **************** NanaZip Modification End ****************

  const UInt32 kTest = 1 << 4;
  const UInt32 kOpen = 1 << 5;
  const UInt32 kOpenAs = 1 << 6;
// **************** NanaZip Modification Start ****************
  const UInt32 kExtractEach = 1 << 7;
// **************** NanaZip Modification End ****************

  const UInt32 kCompress = 1 << 8;
  const UInt32 kCompressTo7z = 1 << 9;
  const UInt32 kCompressEmail = 1 << 10;
  const UInt32 kCompressTo7zEmail = 1 << 11;
  const UInt32 kCompressToZip = 1 << 12;
  const UInt32 kCompressToZipEmail = 1 << 13;
// **************** NanaZip Modification Start ****************
  const UInt32 kCompressEach = 1 << 14;
  const UInt32 kExtractOnlyArchives = 1 << 15;
// **************** NanaZip Modification End ****************

  // **************** NanaZip Modification Start ****************
  // Keep the same three extraction and three compression actions as Settings.
  const UInt32 kCompressionMenu = kCompress | kCompressToZip | kCompressToZipEmail;
  const UInt32 kExtractionMenu = kExtract | kExtractHere | kExtractTo;
  const UInt32 kSimpleMenu = kCompressionMenu | kExtractionMenu;
  // **************** NanaZip Modification End ****************

  static const char kArchiveExtensions[] =
      " 001 7z apfs ar arj asar b64 br bz2 bzip2 cab cb7 cbr cbz cpio cramfs"
      " deb dmg esd fat gz gzip hfs img iso lha lz liz lz4 lz5 lzh lzma"
      " lzo lzma2 mbr msix msixbundle appx appxbundle msi mub ntfs ova qcow"
      " qcow2 rar rpm squashfs swm tar taz tbz tbz2 tgz tlz txz tz tzst udf"
      " ufs vdi vhd vhdx vmdk wim xar xz z zip zipx zst zstd ";

  const UInt32 kCRC_Cascaded = (UInt32)1 << 30;
  const UInt32 kCRC = (UInt32)1 << 31;
}

#endif
