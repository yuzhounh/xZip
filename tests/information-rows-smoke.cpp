#include "../NanaZip.Modern/NanaZip.Modern.h"
#include "../NanaZip.Modern/NanaZip.Modern.CustomInformationDialog.h"
#include <iostream>

int main()
{
    using NanaZipCustomUI::ReadRows;
    auto properties = ReadRows(L"大小 = 32 B\r\n\r\n----------------\r\n路径 = C:\\a = b.zip\r\nCRC = F8B5E699\r\n");
    if (properties.size() != 3 || properties[0].Value != L"32 B" ||
        properties[1].Value != L"C:\\a = b.zip" || properties[2].Value != L"F8B5E699")
        return 1;
    auto multiline = ReadRows(L"错误 =\r\n第一行\r\n\r\n第二行");
    if (multiline.size() != 1 || multiline[0].Value != L"第一行\n第二行")
        return 2;
    auto plain = ReadRows(L"信息详情\r\n\r\n第二行");
    if (plain.size() != 2 || !plain[0].Name.empty() || plain[1].Value != L"第二行")
        return 3;
    if (!ReadRows(nullptr).empty())
        return 4;
    auto statistics = ReadRows(L"压缩包: 1\r\n压缩后大小: 32 MB\r\n文件数量: 2\r\n大小: 32 MB\r\n");
    if (statistics.size() != 4 || statistics[0].Name != L"压缩包" ||
        statistics[1].Value != L"32 MB" || statistics[2].Value != L"2")
        return 5;
    auto checksum = ReadRows(L"名称: sample.bin\r\n大小: 128 MB\r\nSHA256:\r\n0123456789ABCDEF");
    if (checksum.size() != 3 || checksum[2].Name != L"SHA256" ||
        checksum[2].Value != L"0123456789ABCDEF")
        return 6;
    auto paths = ReadRows(L"C:\\example.zip\r\nhttps://example.invalid/a");
    if (paths.size() != 2 || !paths[0].Name.empty() || !paths[1].Name.empty())
        return 7;
    auto sourceFiles = ReadRows(L"源文件: D:\\a\\\r\n  file1.bin\r\n  file2.bin");
    if (sourceFiles.size() != 3 || sourceFiles[0].Name != L"源文件" || sourceFiles[0].Value != L"D:\\a\\" ||
        !sourceFiles[1].Name.empty() || sourceFiles[1].Value != L"file1.bin" ||
        !sourceFiles[2].Name.empty() || sourceFiles[2].Value != L"file2.bin")
        return 8;
    auto chkMulti = ReadRows(L"文件夹数量: 7\r\n文件数量: 26\r\n大小: 834.7 MB\r\nSHA256: 8e9c8b2234ec\r\n");
    if (chkMulti.size() != 4 || chkMulti[3].Name != L"SHA256" || chkMulti[3].Value != L"8e9c8b2234ec")
        return 9;
    auto chkColon = ReadRows(L"大小: 834.7 MB\r\nSHA256 数据校验：: 8e9c8b2234ec\r\n");
    if (chkColon.size() != 2 || chkColon[1].Name != L"SHA256 数据校验" || chkColon[1].Value != L"8e9c8b2234ec")
        return 10;
    std::cout << "PASS: properties, statistics, checksums, drive/URI paths, multiline details and source file rows.\n";
}
