// **************** NanaZip Modification Start ****************
#pragma once
#include <winrt/Windows.UI.Xaml.Hosting.h>
#include <K7User.FormatSize.h>

namespace NanaZipCustomUI
{
inline void SetProgressFonts(winrt::Windows::UI::Xaml::DependencyObject const& node)
{
    using namespace winrt::Windows::UI::Xaml;
    if (auto text = node.try_as<Controls::TextBlock>())
    {
        text.FontFamily(Media::FontFamily(L"Microsoft YaHei UI"));
        text.FontWeight(winrt::Windows::UI::Text::FontWeight{ 400 });
        if (text.Name().empty())
        {
            if (text.Text() == L"\u6587\u4ef6") text.Text(L"\u6587\u4ef6\u8fdb\u5ea6\uFF1A");
            else if (text.Text() == L"\u5269\u4f59\u65f6\u95f4\uFF1A") text.Text(L"\u9884\u8ba1\u5269\u4f59\u65f6\u95f4\uFF1A");
            else if (text.Text() == L"\u538b\u7f29\u540e\u5927\u5c0f") text.Text(L"\u538b\u7f29\u540e\u5927\u5c0f\uFF1A");
        }
    }
    if (auto control = node.try_as<Controls::Control>())
    {
        control.FontFamily(Media::FontFamily(L"Microsoft YaHei UI"));
        control.FontWeight(winrt::Windows::UI::Text::FontWeight{ 400 });
    }
    const int count = Media::VisualTreeHelper::GetChildrenCount(node);
    for (int i = 0; i < count; ++i)
        SetProgressFonts(Media::VisualTreeHelper::GetChild(node, i));
}
inline winrt::Windows::UI::Xaml::FrameworkElement ProgressPage(HWND window)
{
    using namespace winrt::Windows::UI::Xaml;
    Hosting::DesktopWindowXamlSource source{ nullptr };
    void* abi = ::GetPropW(window, L"XamlWindowSource");
    if (!abi) return nullptr;
    winrt::copy_from_abi(source, abi);
    return source.Content().try_as<FrameworkElement>();
}
inline void SetProgressHeading(HWND window, const wchar_t* title)
{
    using namespace winrt::Windows::UI::Xaml;
    auto page = ProgressPage(window);
    if (!page) return;
    auto heading = page.FindName(L"TitleTextBlock").try_as<Controls::TextBlock>();
    if (heading)
    {
        heading.Text(title ? title : L"");
        heading.Visibility(Visibility::Collapsed);
    }
    ::SetWindowTextW(window, title);
}
inline void StyleProgress(HWND window, const K7_PROGRESS_WINDOW_STATUS* status)
{
    using namespace winrt::Windows::UI::Xaml;
    if (!status) return;
    auto page = ProgressPage(window);
    if (!page) return;
    auto heading = page.FindName(L"TitleTextBlock").try_as<Controls::TextBlock>();
    auto path = page.FindName(L"FilePathTextBlock").try_as<Controls::TextBlock>();
    auto bar = page.FindName(L"ProgressBar").try_as<Controls::ProgressBar>();
    if (!heading || !path || !bar) return;
    // The prebuilt upstream runtime formats these values with IEC suffixes.
    // Change display labels only; its existing 1024-based values are retained.
    for (const wchar_t* name : { L"SpeedTextBlock", L"TotalSizeTextBlock",
        L"ProcessedSizeTextBlock", L"PackedSizeTextBlock" })
    {
        auto text = page.FindName(name).try_as<Controls::TextBlock>();
        if (!text) continue;
        std::wstring value(text.Text());
        for (const wchar_t* unit : { L"KiB", L"MiB", L"GiB", L"TiB", L"PiB", L"EiB" })
        {
            const auto position = value.find(unit);
            if (position != std::wstring::npos) value.erase(position + 1, 1);
        }
        if (value != text.Text()) text.Text(value);
    }
    if (!::GetPropW(window, L"xZip.ProgressStyled"))
    {
        ::MileAllowNonClientDefaultDrawingForWindow(window, TRUE);
        ApplyTaskSurface(window, page);
        SetProgressFonts(page);
        heading.FontSize(20);
        path.FontSize(12);
        path.MaxLines(1);
        path.TextWrapping(TextWrapping::NoWrap);
        path.Margin({ 0, 8, 0, 0 });
        heading.Margin({ 16, 0, 84, 0 });
        if (auto root = Media::VisualTreeHelper::GetParent(heading).try_as<Controls::Grid>())
        {
            Controls::TextBlock percent;
            percent.Name(L"xZipProgressPercent");
            percent.FontFamily(Media::FontFamily(L"Microsoft YaHei UI"));
            percent.FontWeight(winrt::Windows::UI::Text::FontWeight{ 400 });
            percent.FontSize(14);
            percent.HorizontalAlignment(HorizontalAlignment::Right);
            percent.VerticalAlignment(VerticalAlignment::Center);
            percent.Margin({ 0, 0, 16, 0 });
            root.Children().Append(percent);
        }
        auto parent = Media::VisualTreeHelper::GetParent(path).try_as<Controls::Panel>();
        if (parent)
        {
            uint32_t index = 0;
            if (parent.Children().IndexOf(path, index))
            {
                parent.Children().RemoveAt(index);
                if (parent.Children().IndexOf(bar, index))
                    parent.Children().InsertAt(index + 1, path);
                else
                    parent.Children().Append(path);
            }
        }
        ::SetPropW(window, L"xZip.ProgressStyled", reinterpret_cast<HANDLE>(1));
    }
    // Use the same single, scaled size across progress, summaries and metadata.
    const UINT64 rawSizes[] = { status->TotalSize,
        status->CompressionMode ? status->InputSize : status->OutputSize,
        status->CompressionMode ? status->OutputSize : status->InputSize };
    const wchar_t* sizeNames[] = { L"TotalSizeTextBlock", L"ProcessedSizeTextBlock", L"PackedSizeTextBlock" };
    for (unsigned i = 0; i < 3; ++i)
        if (rawSizes[i] != UINT64(-1))
            if (auto text = page.FindName(sizeNames[i]).try_as<Controls::TextBlock>())
                text.Text(NanaZipDisplay::Size(rawSizes[i]));
    if (auto message = page.FindName(L"StatusTextBlock").try_as<Controls::TextBlock>())
        message.Visibility(status->Status && status->Title &&
            std::wstring(status->Status) == status->Title ? Visibility::Collapsed : Visibility::Visible);
    // Upstream splits the path over two lines. Preserve its full content on the
    // separate small line, including the filename, with a tooltip for overflow.
    const winrt::hstring file = status->FilePath ? status->FilePath : L"";
    if (path.Text() != file)
    {
        path.Text(file);
        path.IsTextSelectionEnabled(true);
        Controls::ToolTipService::SetToolTip(path, winrt::box_value(file));
    }
    Controls::TextBlock percent{ nullptr };
    if (auto root = Media::VisualTreeHelper::GetParent(heading).try_as<Controls::Grid>())
        for (auto child : root.Children())
            if (auto text = child.try_as<Controls::TextBlock>())
                if (text.Name() == L"xZipProgressPercent") percent = text;
    if (percent)
    {
        const UINT64 total = status->BytesProgressMode ? status->TotalSize : status->TotalFiles;
        const UINT64 done = status->BytesProgressMode ? status->ProcessedSize : status->ProcessedFiles;
        const bool known = total != UINT64(-1) && done != UINT64(-1) && total != 0;
        const UINT64 value = known ? static_cast<UINT64>((std::min)(100.0,
            static_cast<double>(done) / static_cast<double>(total) * 100.0)) : 0;
        percent.Text(known ? winrt::hstring(std::to_wstring(value) + L"%") : L"");
    }
    SetProgressHeading(window, status->Title);
}
}
// **************** NanaZip Modification End ****************
