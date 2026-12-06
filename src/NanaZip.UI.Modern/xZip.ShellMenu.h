// **************** NanaZip Modification Start ****************
/*
 * PROJECT:    NanaZip
 * FILE:       xZip.ShellMenu.h
 * PURPOSE:    Definition and logic for xZip 5-situation context menu and collision rules
 */

#ifndef __XZIP_SHELL_MENU_H
#define __XZIP_SHELL_MENU_H

#include <cstring>
#include <cctype>
#include <windows.h>
#include <shlwapi.h>
#include <string>
#include <vector>
#include <cwctype>
#include <algorithm>
#include <set>
#include <map>
#include <functional>
#include <system_error>

namespace xZip::ShellMenu
{
    enum class MenuSituation
    {
        None,
        Case1_SingleArchive,
        Case2_MultipleArchives,
        Case3_SingleOrdinary,
        Case4_MultipleOrdinary,
        Case5_MixedArchivesAndOrdinary
    };

    namespace CommandID
    {
        enum
        {
            None = 0,

            Open,
            Test,

            Extract,
            ExtractHere,
            ExtractHereSmart,
            ExtractTo,
            ExtractEach,
            ExtractOnlyArchives,

            Compress,
            CompressTo7z,
            CompressToZip,
            CompressEach,

            CompressEmail,
            CompressTo7zEmail,
            CompressToZipEmail,

            HashCRC32,
            HashCRC64,
            HashSHA1,
            HashSHA256,
            HashAll,

            Maximum
        };
    }

    struct MenuItemPlan
    {
        bool isSeparator = false;
        DWORD commandId = CommandID::None;
        std::wstring title;
        std::wstring targetFolder;
        bool showDialog = false;
        bool is7z = false;
        bool isEmail = false;
    };

    struct CaseInsensitiveWStringCompare
    {
        bool operator()(const std::wstring& a, const std::wstring& b) const
        {
            return ::_wcsicmp(a.c_str(), b.c_str()) < 0;
        }
    };

    inline std::wstring ToLowerW(const std::wstring& s)
    {
        std::wstring res = s;
        for (wchar_t& c : res)
            c = static_cast<wchar_t>(::towlower(c));
        return res;
    }

    inline const char* const kArchiveExtensions =
        " 001 7z apfs ar arj asar b64 br bz2 bzip2 cab cb7 cbr cbz cpio cramfs"
        " deb dmg esd fat gz gzip hfs img iso lha lz liz lz4 lz5 lzh lzma"
        " lzo lzma2 mbr msix msixbundle appx appxbundle msi mub ntfs ova qcow"
        " qcow2 rar rpm squashfs swm tar taz tbz tbz2 tgz tlz txz tz tzst udf"
        " ufs vdi vhd vhdx vmdk wim xar xz z zip zipx zst zstd ";

    inline bool MatchesExtList(const char* p, const std::wstring& name)
    {
        size_t dotPos = name.rfind(L'.');
        if (dotPos == std::wstring::npos || dotPos + 1 >= name.length())
            return false;

        std::string s;
        for (size_t pos = dotPos + 1; pos < name.length(); ++pos)
        {
            wchar_t c = name[pos];
            if (c >= 0x80)
                return false;
            s += static_cast<char>(::tolower(static_cast<char>(c)));
        }

        for (unsigned i = 0; p[i] != 0;)
        {
            unsigned j;
            for (j = i; p[j] != ' '; j++);
            if (s.length() == j - i && memcmp(p + i, s.c_str(), s.length()) == 0)
                return true;
            i = j + 1;
        }
        return false;
    }

    inline bool IsKnownArcExt(const std::wstring& extLower)
    {
        static const wchar_t* const kArcExts[] =
        {
            L"7z", L"bz2", L"gz", L"lz", L"liz", L"lz4", L"lz5", L"rar", L"zip", L"zst",
            L"tar", L"iso", L"cab", L"wim", L"xz", L"bz", L"tbz", L"tbz2", L"tgz", L"txz"
        };
        for (const wchar_t* arcExt : kArcExts)
        {
            if (extLower == arcExt)
                return true;
        }
        return false;
    }

    inline bool IsDigitsOnly(const std::wstring& s)
    {
        if (s.empty()) return false;
        for (wchar_t c : s)
        {
            if (c < L'0' || c > L'9')
                return false;
        }
        return true;
    }

    // Bare arbitrary .001 files must not be silently declared valid archives.
    // Self-extracting .exe files must not be executed or treated as archives.
    inline bool IsValidArchiveFileName(const std::wstring& fileName)
    {
        size_t dotPos = fileName.rfind(L'.');
        if (dotPos == std::wstring::npos || dotPos + 1 >= fileName.length())
            return false;

        std::wstring ext = ToLowerW(fileName.substr(dotPos + 1));
        if (ext == L"exe")
            return false;

        if (IsDigitsOnly(ext))
        {
            size_t dotPos2 = fileName.substr(0, dotPos).rfind(L'.');
            if (dotPos2 == std::wstring::npos)
                return false;
            std::wstring ext2 = ToLowerW(fileName.substr(dotPos2 + 1, dotPos - dotPos2 - 1));
            return IsKnownArcExt(ext2);
        }

        return MatchesExtList(kArchiveExtensions, fileName);
    }

    inline std::wstring GetArchiveBaseSubfolder(const std::wstring& arcName)
    {
        size_t dotPos = arcName.rfind(L'.');
        if (dotPos == std::wstring::npos)
            return arcName + L'~';

        std::wstring ext = ToLowerW(arcName.substr(dotPos + 1));
        std::wstring res = arcName.substr(0, dotPos);

        size_t dotPos2 = res.rfind(L'.');
        if (dotPos2 != std::wstring::npos && dotPos2 > 0)
        {
            std::wstring ext2 = ToLowerW(res.substr(dotPos2 + 1));
            if ((IsDigitsOnly(ext) && IsKnownArcExt(ext2)) ||
                (ext == L"rar" && (ext2.rfind(L"part", 0) == 0 && IsDigitsOnly(ext2.substr(4)))))
            {
                res = res.substr(0, dotPos2);
            }
        }

        while (!res.empty() && (res.back() == L' ' || res.back() == L'.'))
            res.pop_back();

        return res.empty() ? (arcName + L'~') : res;
    }

    inline std::wstring GetArchiveExtension(const std::wstring& arcName)
    {
        size_t dotPos = arcName.rfind(L'.');
        if (dotPos == std::wstring::npos || dotPos + 1 >= arcName.length())
            return L"";

        std::wstring ext = ToLowerW(arcName.substr(dotPos + 1));
        if (IsDigitsOnly(ext))
        {
            size_t dotPos2 = arcName.substr(0, dotPos).rfind(L'.');
            if (dotPos2 != std::wstring::npos)
            {
                std::wstring ext2 = ToLowerW(arcName.substr(dotPos2 + 1, dotPos - dotPos2 - 1));
                if (IsKnownArcExt(ext2))
                    return ext2;
            }
        }
        else if (ext == L"rar")
        {
            return L"rar";
        }
        return ext;
    }

    // Treat a split-volume archive set as one logical archive.
    // E.g. foo.7z.001 and foo.7z.002 belong to logical key "foo.7z".
    // foo.part1.rar and foo.part2.rar belong to logical key "foo.rar".
    inline std::wstring GetLogicalArchiveKey(const std::wstring& fullPath, bool* outIsPrimaryVolume = nullptr)
    {
        const wchar_t* name = ::PathFindFileNameW(fullPath.c_str());
        std::wstring dir;
        const wchar_t* p = wcsrchr(fullPath.c_str(), L'\\');
        if (!p) p = wcsrchr(fullPath.c_str(), L'/');
        if (p) dir.assign(fullPath.c_str(), p - fullPath.c_str() + 1);

        std::wstring sName = name;
        size_t dotPos = sName.rfind(L'.');
        bool isPrimary = true;

        if (dotPos != std::wstring::npos)
        {
            std::wstring ext = ToLowerW(sName.substr(dotPos + 1));
            std::wstring base = sName.substr(0, dotPos);
            size_t dotPos2 = base.rfind(L'.');

            if (IsDigitsOnly(ext) && dotPos2 != std::wstring::npos)
            {
                std::wstring ext2 = ToLowerW(base.substr(dotPos2 + 1));
                if (IsKnownArcExt(ext2))
                {
                    isPrimary = (ext == L"001" || ext == L"1");
                    if (outIsPrimaryVolume) *outIsPrimaryVolume = isPrimary;
                    return ToLowerW(dir + base);
                }
            }
            else if (ext == L"rar" && dotPos2 != std::wstring::npos)
            {
                std::wstring ext2 = ToLowerW(base.substr(dotPos2 + 1));
                if (ext2.rfind(L"part", 0) == 0 && IsDigitsOnly(ext2.substr(4)))
                {
                    std::wstring num = ext2.substr(4);
                    isPrimary = (num == L"1" || num == L"01" || num == L"001");
                    if (outIsPrimaryVolume) *outIsPrimaryVolume = isPrimary;
                    return ToLowerW(dir + base.substr(0, dotPos2) + L".rar");
                }
            }
        }

        if (outIsPrimaryVolume) *outIsPrimaryVolume = isPrimary;
        return ToLowerW(fullPath);
    }

    struct SelectionClassification
    {
        MenuSituation situation = MenuSituation::None;
        std::vector<std::wstring> allPaths;
        std::vector<std::wstring> archivePaths;
        std::vector<std::wstring> primaryArchivePaths;
        std::vector<std::wstring> ordinaryPaths;
        size_t logicalArchiveCount = 0;
        size_t ordinaryCount = 0;
    };

    using ArchiveGroups = std::map<std::wstring, std::wstring, CaseInsensitiveWStringCompare>;

    inline void AddArchiveToGroup(ArchiveGroups& groups, const std::wstring& path)
    {
        bool isPrimary = false;
        auto entry = groups.try_emplace(GetLogicalArchiveKey(path, &isPrimary), path);
        if (!entry.second && isPrimary)
            entry.first->second = path;
    }

    // Archive enumeration already checks path attributes. Group its results by name.
    inline std::vector<std::wstring> PrimaryArchivePaths(const std::vector<std::wstring>& files)
    {
        ArchiveGroups groups;
        for (const auto& path : files)
            if (IsValidArchiveFileName(::PathFindFileNameW(path.c_str())))
                AddArchiveToGroup(groups, path);

        std::vector<std::wstring> primaryPaths;
        primaryPaths.reserve(groups.size());
        for (const auto& group : groups)
            primaryPaths.push_back(group.second);
        return primaryPaths;
    }

    inline SelectionClassification ClassifySelection(const std::vector<std::wstring>& paths,
        const std::function<DWORD(const std::wstring&)>& readAttributes = {})
    {
        SelectionClassification res;
        if (paths.empty())
            return res;

        ArchiveGroups logicalToPrimaryPath;

        for (const std::wstring& path : paths)
        {
            const DWORD attr = readAttributes ? readAttributes(path) : ::GetFileAttributesW(path.c_str());
            if (attr == INVALID_FILE_ATTRIBUTES)
                continue;

            res.allPaths.push_back(path);
            if (attr & FILE_ATTRIBUTE_DIRECTORY)
            {
                res.ordinaryPaths.push_back(path);
                res.ordinaryCount++;
            }
            else
            {
                const wchar_t* fileName = ::PathFindFileNameW(path.c_str());
                if (IsValidArchiveFileName(fileName))
                {
                    res.archivePaths.push_back(path);
                    AddArchiveToGroup(logicalToPrimaryPath, path);
                }
                else
                {
                    res.ordinaryPaths.push_back(path);
                    res.ordinaryCount++;
                }
            }
        }

        res.logicalArchiveCount = logicalToPrimaryPath.size();
        for (const auto& kv : logicalToPrimaryPath)
            res.primaryArchivePaths.push_back(kv.second);

        if (res.logicalArchiveCount == 1 && res.ordinaryCount == 0)
            res.situation = MenuSituation::Case1_SingleArchive;
        else if (res.logicalArchiveCount >= 2 && res.ordinaryCount == 0)
            res.situation = MenuSituation::Case2_MultipleArchives;
        else if (res.logicalArchiveCount == 0 && res.ordinaryCount == 1)
            res.situation = MenuSituation::Case3_SingleOrdinary;
        else if (res.logicalArchiveCount == 0 && res.ordinaryCount >= 2)
            res.situation = MenuSituation::Case4_MultipleOrdinary;
        else if (res.logicalArchiveCount >= 1 && res.ordinaryCount >= 1)
            res.situation = MenuSituation::Case5_MixedArchivesAndOrdinary;
        else
            res.situation = MenuSituation::None;

        return res;
    }

    // FINAL collision rule implementation:
    // ONLY the explicit "每个压缩包解压到独立文件夹" command guarantees separate new destination folders:
    // - A.zip -> A\ normally.
    // - For a same-batch basename collision, Downloads.zip and Downloads.7z -> Downloads (zip)\ and Downloads (7z)\.
    // - If the resulting folder name is still duplicated, or already exists, append a number starting at (2), e.g. Downloads (zip) (2)\.
    // - Compare names case-insensitively on Windows. Consider folders AND files as occupied names.
    // - Do not delete/overwrite existing destinations to make room. Do not name a directory exactly Downloads.zip beside the source Downloads.zip file.
    inline std::vector<std::wstring> ComputeSeparateFolderNames(
        const std::wstring& baseFolder,
        const std::vector<std::wstring>& archivePaths,
        std::function<bool(const std::wstring&)> pathExistsFn = nullptr)
    {
        std::vector<std::wstring> result;
        if (archivePaths.empty())
            return result;

        if (!pathExistsFn)
        {
            pathExistsFn = [](const std::wstring& p) -> bool {
                DWORD attr = ::GetFileAttributesW(p.c_str());
                return (attr != INVALID_FILE_ATTRIBUTES);
            };
        }

        std::wstring base = baseFolder;
        if (!base.empty() && base.back() != L'\\' && base.back() != L'/')
            base += L'\\';

        std::vector<std::wstring> baseNames;
        std::vector<std::wstring> extensions;
        std::map<std::wstring, int, CaseInsensitiveWStringCompare> baseNameCounts;

        for (const std::wstring& path : archivePaths)
        {
            std::wstring fname = ::PathFindFileNameW(path.c_str());
            std::wstring bname = GetArchiveBaseSubfolder(fname);
            std::wstring ext = GetArchiveExtension(fname);

            baseNames.push_back(bname);
            extensions.push_back(ext);
            baseNameCounts[bname]++;
        }

        std::set<std::wstring, CaseInsensitiveWStringCompare> occupiedNames;
        std::map<std::wstring, size_t, CaseInsensitiveWStringCompare> nextSuffix;

        for (size_t i = 0; i < archivePaths.size(); ++i)
        {
            const std::wstring& bname = baseNames[i];
            const std::wstring& ext = extensions[i];

            std::wstring candidate;
            if (baseNameCounts[bname] > 1)
            {
                candidate = bname;
                if (!ext.empty())
                {
                    candidate += L" (";
                    candidate += ext;
                    candidate += L")";
                }
            }
            else
            {
                candidate = bname;
            }

            auto isOccupied = [&](const std::wstring& name) -> bool {
                if (occupiedNames.count(name) > 0)
                    return true;
                std::wstring full = base + name;
                return pathExistsFn(full);
            };

            size_t& suffix = nextSuffix.try_emplace(candidate, 1).first->second;
            std::wstring chosen;
            do {
                chosen = candidate;
                if (suffix > 1)
                    chosen += L" (" + std::to_wstring(suffix) + L")";
                ++suffix;
            } while (isOccupied(chosen));

            occupiedNames.insert(chosen);
            result.push_back(chosen + L'\\');
        }

        return result;
    }

    inline std::wstring AllocateDirectory(const std::wstring& parent, const std::wstring& proposed)
    {
        std::wstring name = proposed;
        while (!name.empty() && (name.back() == L'\\' || name.back() == L'/')) name.pop_back();
        for (unsigned index = 1;; ++index)
        {
            const auto leaf = name + (index == 1 ? L"" : L" (" + std::to_wstring(index) + L")");
            const auto path = parent + leaf;
            if (::CreateDirectoryW(path.c_str(), nullptr)) return path + L"\\";
            const DWORD error = ::GetLastError();
            if (error != ERROR_ALREADY_EXISTS && error != ERROR_FILE_EXISTS)
                throw std::system_error(static_cast<int>(error), std::system_category());
        }
    }

    inline void AddSeparatorToPlan(std::vector<MenuItemPlan>& items)
    {
        if (!items.empty() && !items.back().isSeparator)
        {
            MenuItemPlan sep;
            sep.isSeparator = true;
            sep.commandId = CommandID::None;
            items.push_back(sep);
        }
    }

    inline void CleanTrailingSeparator(std::vector<MenuItemPlan>& items)
    {
        while (!items.empty() && items.back().isSeparator)
            items.pop_back();
    }

    inline std::vector<MenuItemPlan> BuildMenuPlan(
        MenuSituation situation,
        const std::wstring& singleArchiveSubfolder, // e.g. "A\"
        const std::wstring& parentFolderName,       // e.g. "项目"
        DWORD contextMenuFlags,
        const std::wstring& compressionName = L"",
        bool chinese = true)
    {
        const auto ui = [chinese](const wchar_t *zh, const wchar_t *en) { return chinese ? zh : en; };
        std::vector<MenuItemPlan> items;
        using namespace CommandID;
        const std::wstring& outputName = compressionName.empty() ? parentFolderName : compressionName;

        // Mask flags:
        // kOpen (1 << 5)
        // kExtract (1 << 0)
        // kExtractHere (1 << 1)
        // kExtractTo (1 << 2)
        // kExtractEach (1 << 7)
        // kCompress (1 << 8)
        // kCompressTo7z (1 << 9)
        // kCompressToZip (1 << 12)
        // kCompressToZipEmail (1 << 13)
        // kCompressEach (1 << 14)
        // kExtractOnlyArchives (1 << 15)

        const DWORD fOpen = 1 << 5;
        const DWORD fExtract = 1 << 0;
        const DWORD fExtractHere = 1 << 1;
        const DWORD fExtractTo = 1 << 2;
        const DWORD fExtractEach = 1 << 7;
        const DWORD fCompress = 1 << 8;
        const DWORD fCompressTo7z = 1 << 9;
        const DWORD fCompressToZip = 1 << 12;
        const DWORD fCompressToZipEmail = 1 << 13;
        const DWORD fCompressEach = 1 << 14;
        const DWORD fExtractOnly = 1 << 15;

        switch (situation)
        {
        case MenuSituation::Case1_SingleArchive:
        {
            // 1. Single supported archive A.zip:
            //    用 xZip 打开
            //    ---
            //    解压到…
            //    解压到当前文件夹
            //    解压到“A\”
            if (contextMenuFlags & fOpen)
            {
                items.push_back({ false, Open, ui(L"用 xZip 打开", L"Open with xZip") });
            }

            AddSeparatorToPlan(items);

            if (contextMenuFlags & fExtract)
            {
                items.push_back({ false, Extract, ui(L"解压到…", L"Extract to…"), singleArchiveSubfolder, true });
            }
            if (contextMenuFlags & fExtractHere)
            {
                items.push_back({ false, ExtractHere, ui(L"解压到当前文件夹", L"Extract to current folder"), L"" });
            }
            if (contextMenuFlags & fExtractTo)
            {
                std::wstring title = std::wstring(ui(L"解压到“", L"Extract to “")) + singleArchiveSubfolder + L"”";
                items.push_back({ false, ExtractTo, title, singleArchiveSubfolder });
            }
            break;
        }

        case MenuSituation::Case2_MultipleArchives:
        {
            // 2. Multiple supported archives in folder 项目:
            //    解压到…
            //    解压到当前文件夹
            //    每个压缩包解压到独立文件夹
            //    全部解压到“项目\”
            //    ---
            //    添加到压缩文件…
            //    添加到“项目.zip”
            //    添加到“项目.7z”
            //    ---
            //    添加到“项目.zip”并邮件
            if (contextMenuFlags & fExtract)
            {
                items.push_back({ false, Extract, ui(L"解压到…", L"Extract to…"), L"", true });
            }
            if (contextMenuFlags & fExtractHere)
            {
                items.push_back({ false, ExtractHere, ui(L"解压到当前文件夹", L"Extract to current folder"), L"" });
            }
            if (contextMenuFlags & fExtractEach)
            {
                items.push_back({ false, ExtractEach, ui(L"每个压缩包解压到独立文件夹", L"Extract each archive to a separate folder"), L"" });
            }
            if (contextMenuFlags & fExtractTo)
            {
                std::wstring title = std::wstring(ui(L"全部解压到“", L"Extract all to “")) + parentFolderName + L"\\”";
                items.push_back({ false, ExtractTo, title, parentFolderName + L"\\" });
            }

            AddSeparatorToPlan(items);

            if (contextMenuFlags & fCompress)
            {
                items.push_back({ false, Compress, ui(L"添加到压缩文件…", L"Add to archive…"), L"", true });
            }
            if (contextMenuFlags & fCompressToZip)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + L".zip”";
                items.push_back({ false, CompressToZip, title, outputName + L".zip", false, false, false });
            }
            if (contextMenuFlags & fCompressTo7z)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + L".7z”";
                items.push_back({ false, CompressTo7z, title, outputName + L".7z", false, true, false });
            }

            AddSeparatorToPlan(items);

            if (contextMenuFlags & fCompressToZipEmail)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + ui(L".zip”并邮件", L".zip” and email");
                items.push_back({ false, CompressToZipEmail, title, outputName + L".zip", false, false, true });
            }
            break;
        }

        case MenuSituation::Case3_SingleOrdinary:
        {
            // 3. One ordinary file or folder 报告:
            //    添加到压缩文件…
            //    添加到“报告.zip”
            //    添加到“报告.7z”
            //    ---
            //    添加到“报告.zip”并邮件
            if (contextMenuFlags & fCompress)
            {
                items.push_back({ false, Compress, ui(L"添加到压缩文件…", L"Add to archive…"), L"", true });
            }
            if (contextMenuFlags & fCompressToZip)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + L".zip”";
                items.push_back({ false, CompressToZip, title, outputName + L".zip", false, false, false });
            }
            if (contextMenuFlags & fCompressTo7z)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + L".7z”";
                items.push_back({ false, CompressTo7z, title, outputName + L".7z", false, true, false });
            }

            AddSeparatorToPlan(items);

            if (contextMenuFlags & fCompressToZipEmail)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + ui(L".zip”并邮件", L".zip” and email");
                items.push_back({ false, CompressToZipEmail, title, outputName + L".zip", false, false, true });
            }
            break;
        }

        case MenuSituation::Case4_MultipleOrdinary:
        {
            // 4. Multiple ordinary files/folders, including mixed files+folders in 项目:
            //    添加到压缩文件…
            //    添加到“项目.zip”
            //    添加到“项目.7z”
            //    分别压缩为独立压缩包…
            //    ---
            //    添加到“项目.zip”并邮件
            if (contextMenuFlags & fCompress)
            {
                items.push_back({ false, Compress, ui(L"添加到压缩文件…", L"Add to archive…"), L"", true });
            }
            if (contextMenuFlags & fCompressToZip)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + L".zip”";
                items.push_back({ false, CompressToZip, title, outputName + L".zip", false, false, false });
            }
            if (contextMenuFlags & fCompressTo7z)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + L".7z”";
                items.push_back({ false, CompressTo7z, title, outputName + L".7z", false, true, false });
            }
            if (contextMenuFlags & fCompressEach)
            {
                items.push_back({ false, CompressEach, ui(L"分别压缩为独立压缩包…", L"Compress each item to a separate archive…"), L"", true });
            }

            AddSeparatorToPlan(items);

            if (contextMenuFlags & fCompressToZipEmail)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + ui(L".zip”并邮件", L".zip” and email");
                items.push_back({ false, CompressToZipEmail, title, outputName + L".zip", false, false, true });
            }
            break;
        }

        case MenuSituation::Case5_MixedArchivesAndOrdinary:
        {
            // 5. Archives mixed with ordinary files/folders in 项目:
            //    添加到压缩文件…
            //    添加到“项目.zip”
            //    添加到“项目.7z”
            //    分别压缩为独立压缩包…
            //    ---
            //    仅解压选中的压缩包…
            //    ---
            //    添加到“项目.zip”并邮件
            if (contextMenuFlags & fCompress)
            {
                items.push_back({ false, Compress, ui(L"添加到压缩文件…", L"Add to archive…"), L"", true });
            }
            if (contextMenuFlags & fCompressToZip)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + L".zip”";
                items.push_back({ false, CompressToZip, title, outputName + L".zip", false, false, false });
            }
            if (contextMenuFlags & fCompressTo7z)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + L".7z”";
                items.push_back({ false, CompressTo7z, title, outputName + L".7z", false, true, false });
            }
            if (contextMenuFlags & fCompressEach)
            {
                items.push_back({ false, CompressEach, ui(L"分别压缩为独立压缩包…", L"Compress each item to a separate archive…"), L"", true });
            }

            AddSeparatorToPlan(items);

            if (contextMenuFlags & fExtractOnly)
            {
                items.push_back({ false, ExtractOnlyArchives, ui(L"仅解压选中的压缩包…", L"Extract selected archives only…"), L"", true });
            }

            AddSeparatorToPlan(items);

            if (contextMenuFlags & fCompressToZipEmail)
            {
                std::wstring title = std::wstring(ui(L"添加到“", L"Add to “")) + outputName + ui(L".zip”并邮件", L".zip” and email");
                items.push_back({ false, CompressToZipEmail, title, outputName + L".zip", false, false, true });
            }
            break;
        }

        default:
            break;
        }

        CleanTrailingSeparator(items);
        return items;
    }
}

#endif // __XZIP_SHELL_MENU_H
// **************** NanaZip Modification End ****************
