// **************** NanaZip Modification Start ****************
#include "../src/NanaZip.UI.Modern/xZip.ShellMenu.h"
#include <iostream>
#include <stdexcept>
#pragma comment(lib, "shlwapi.lib")
using namespace xZip::ShellMenu;
static void Check(bool value, const char* message)
{
    if (!value) throw std::runtime_error(message);
}
int main()
{
    try
    {
        using namespace CommandID;
        const std::vector<std::vector<DWORD>> expected = {
            {Open, None, Extract, ExtractHere, ExtractTo},
            {Extract, ExtractHere, ExtractEach, ExtractTo, None, Compress, CompressToZip, CompressTo7z, None, CompressToZipEmail},
            {Compress, CompressToZip, CompressTo7z, None, CompressToZipEmail},
            {Compress, CompressToZip, CompressTo7z, CompressEach, None, CompressToZipEmail},
            {Compress, CompressToZip, CompressTo7z, CompressEach, None, ExtractOnlyArchives, None, CompressToZipEmail}
        };
        for (int scenario = 1; scenario <= 5; ++scenario)
        {
            const auto plan = BuildMenuPlan(static_cast<MenuSituation>(scenario), L"A\\", L"Project", 0xffff);
            Check(plan.size() == expected[scenario - 1].size(), "menu size");
            for (size_t i = 0; i < plan.size(); ++i)
                Check(plan[i].commandId == expected[scenario - 1][i], "menu order/separator");
            for (DWORD flags = 0; flags <= 0xffff; ++flags)
            {
                const auto filtered = BuildMenuPlan(static_cast<MenuSituation>(scenario), L"A\\", L"Project", flags);
                if (filtered.empty()) continue;
                Check(!filtered.front().isSeparator && !filtered.back().isSeparator, "edge separator");
                for (size_t i = 1; i < filtered.size(); ++i)
                    Check(!filtered[i].isSeparator || !filtered[i - 1].isSeparator, "adjacent separators");
            }
        }
        const auto exists = [](const std::wstring& path) {
            return path == L"C:\\out\\Downloads (zip)" || path == L"C:\\out\\Downloads (zip) (2)";
        };
        const auto folders = ComputeSeparateFolderNames(L"C:\\out\\",
            {L"C:\\in\\Downloads.zip", L"C:\\in\\downloads.7z", L"C:\\in\\Unique.zip"}, exists);
        Check(folders == std::vector<std::wstring>{L"Downloads (zip) (3)\\", L"downloads (7z)\\", L"Unique\\"}, "case-insensitive directory collision naming");
        Check(PrimaryArchivePaths({L"C:\\in\\vol.7z.002", L"C:\\in\\z.zip", L"C:\\in\\vol.7z.001",
            L"C:\\in\\ordinary.txt"}) == std::vector<std::wstring>{L"C:\\in\\vol.7z.001", L"C:\\in\\z.zip"},
            "group scanned files without probing their paths again");
        const size_t occupiedCount = 64;
        const size_t archiveCount = 128;
        std::set<std::wstring, CaseInsensitiveWStringCompare> occupied;
        occupied.insert(L"C:\\out\\Downloads (zip)");
        for (size_t i = 2; i <= occupiedCount; ++i)
            occupied.insert(L"C:\\out\\Downloads (zip) (" + std::to_wstring(i) + L")");
        std::vector<std::wstring> duplicateArchives;
        for (size_t i = 1; i <= archiveCount; ++i)
            duplicateArchives.push_back(L"C:\\in\\" + std::to_wstring(i) + L"\\Downloads.zip");
        size_t probes = 0;
        const auto numbered = ComputeSeparateFolderNames(L"C:\\out\\", duplicateArchives, [&](const std::wstring& path) {
            ++probes;
            return occupied.count(path) != 0;
        });
        Check(numbered.size() == archiveCount, "one directory per matching archive");
        for (size_t i = 0; i < archiveCount; ++i)
            Check(numbered[i] == L"Downloads (zip) (" + std::to_wstring(occupiedCount + i + 1) + L")\\",
                "unchanged allocation with many duplicate names");
        Check(probes == occupiedCount + archiveCount, "do not repeat probes for occupied suffixes");
        Check(!IsValidArchiveFileName(L"raw.001"), "arbitrary split file");
        const auto usable = ClassifySelection({L"C:\\in\\first.zip", L"C:\\in\\offline.zip", L"C:\\in\\second.7z"},
            [](const std::wstring& path) {
                return path.find(L"offline") != std::wstring::npos
                    ? INVALID_FILE_ATTRIBUTES : (DWORD)FILE_ATTRIBUTE_NORMAL;
            });
        Check(usable.logicalArchiveCount == 2 && usable.allPaths.size() == 2,
            "a failed attribute query leaves other archives available");
        Check(IsValidArchiveFileName(L"archive.7z.002"), "archive volume");
        Check(GetLogicalArchiveKey(L"C:\\a.part01.rar") == GetLogicalArchiveKey(L"C:\\a.part02.rar"), "RAR volume grouping");
        Check(GetArchiveBaseSubfolder(L"report.partial.rar") == L"report.partial", "non-volume RAR filename");
        std::cout << "PASS: five menu layouts, enabled-option combinations, collision names, volume naming\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
// **************** NanaZip Modification End ****************
