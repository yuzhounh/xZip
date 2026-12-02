// Local customization of the MIT-licensed NanaZip/Mile.Xaml dialog host.
#pragma once

#include <algorithm>
#include <sstream>
#include <vector>
#undef GetCurrentTime
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.Text.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <Mile.Helpers.h>
#include <Mile.Xaml.h>

namespace NanaZipCustomUI
{
    // Match the main window (010) UI font (Microsoft YaHei UI, 9 pt / 12 DIP).
    constexpr double BodyFontSize = 12;
    constexpr double BodyLineHeight = 18;
    constexpr double PropertyRowHeight = 24;

    struct InformationRow
    {
        std::wstring Name;
        std::wstring Value;
    };

    inline std::wstring Trim(std::wstring value)
    {
        const auto first = value.find_first_not_of(L" \t\r\n");
        if (first == std::wstring::npos)
            return {};
        return value.substr(first, value.find_last_not_of(L" \t\r\n") - first + 1);
    }

    inline std::vector<InformationRow> ReadRows(const wchar_t* content)
    {
        std::vector<InformationRow> rows;
        std::wistringstream input(content ? content : L"");
        std::wstring line;
        bool inSourceFiles = false;
        while (std::getline(input, line))
        {
            line = Trim(line);
            if (line.empty() || line.find_first_not_of(L"-") == std::wstring::npos)
                continue;
            auto split = line.find(L" =");
            size_t separatorSize = 2;
            if (split == std::wstring::npos)
            {
                split = line.find_first_of(L":\uFF1A");
                if (split != std::wstring::npos)
                {
                    // A drive path (e.g. C:\...) or URI (e.g. https://) is content, not a property label.
                    if (split <= 1 || (split + 1 < line.size() && (line[split + 1] == L'/' || line[split + 1] == L'\\')))
                    {
                        split = std::wstring::npos;
                    }
                    else
                    {
                        size_t valStart = split;
                        while (valStart < line.size() && (line[valStart] == L':' || line[valStart] == L'\uFF1A' || line[valStart] == L' ' || line[valStart] == L'\t'))
                        {
                            valStart++;
                        }
                        separatorSize = valStart - split;
                    }
                }
            }
            if (split != std::wstring::npos && split > 0)
            {
                auto name = Trim(line.substr(0, split));
                auto val = Trim(line.substr(split + separatorSize));
                if (name.find(L"\u6E90\u6587\u4EF6") != std::wstring::npos || name.find(L"Source") != std::wstring::npos)
                    inSourceFiles = true;
                rows.push_back({ name, val });
            }
            else if (inSourceFiles)
            {
                // Lines after source files are values with empty key
                rows.push_back({ {}, line });
            }
            else if (!rows.empty() && !rows.back().Name.empty())
            {
                rows.back().Value += (rows.back().Value.empty() ? L"" : L"\n") + line;
            }
            else
            {
                rows.push_back({ {}, line });
            }
        }
        return rows;
    }

    inline int PropertyRank(const std::wstring& name)
    {
        const unsigned ids[] = { 1003, 1004, 1020, 1007, 1008, 1044, 1012, 1031, 1032 };
        for (unsigned i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
        {
            const wchar_t* translated = ::K7ModernGetLegacyStringResource(ids[i]);
            if (translated && name == translated)
                return (int)i;
        }
        return 100;
    }

    inline winrt::Windows::UI::Xaml::Controls::TextBlock MakeText(
        const std::wstring& text, double size = BodyFontSize, bool selectable = false)
    {
        using namespace winrt::Windows::UI::Xaml;
        Controls::TextBlock block;
        block.Text(text);
        block.FontFamily(Media::FontFamily(L"Microsoft YaHei UI"));
        block.FontSize(size);
        block.LineHeight(size == BodyFontSize ? BodyLineHeight : 32);
        block.TextWrapping(TextWrapping::Wrap);
        block.IsTextSelectionEnabled(selectable);
        return block;
    }

    inline void PaintTaskPanels(
        winrt::Windows::UI::Xaml::Controls::Panel const& panel,
        winrt::Windows::UI::Xaml::Media::Brush const& background)
    {
        panel.Background(background);
        if (auto grid = panel.try_as<winrt::Windows::UI::Xaml::Controls::Grid>())
            grid.BorderThickness({ 0, 0, 0, 0 });
        // Change layout containers, leaving input/button templates intact.
        for (auto child : panel.Children())
            if (auto nested = child.try_as<winrt::Windows::UI::Xaml::Controls::Panel>())
                PaintTaskPanels(nested, background);
    }

    inline void ApplyTaskSurface(HWND window,
        winrt::Windows::UI::Xaml::FrameworkElement const& element)
    {
        using namespace winrt::Windows::UI::Xaml;
        auto page = element.try_as<Controls::Page>();
        if (!page) return;
        const COLORREF color = ::GetSysColor(COLOR_BTNFACE);
        Media::SolidColorBrush background(winrt::Windows::UI::Color{
            255, GetRValue(color), GetGValue(color), GetBValue(color) });
        page.Background(background);
        if (auto panel = page.Content().try_as<Controls::Panel>())
            PaintTaskPanels(panel, background);
        ::MileSetWindowCaptionColorAttribute(window, color);
    }

    inline int ShowInformationDialog(HWND parent, const wchar_t* title, const wchar_t* content)
    {
        using namespace winrt::Windows::UI::Xaml;
        using namespace winrt::Windows::UI::Xaml::Controls;
        HWND window = nullptr;
        bool ownerDisabled = false;
        try
        {
            auto rows = ReadRows(content);
            const bool structured = std::all_of(rows.begin(), rows.end(),
                [](const InformationRow& row) { return !row.Name.empty(); });
            const bool propertyFormat = content && std::wstring(content).find(L" =") != std::wstring::npos;
            if (structured && propertyFormat)
                std::stable_sort(rows.begin(), rows.end(), [](const auto& a, const auto& b)
                { return PropertyRank(a.Name) < PropertyRank(b.Name); });

            Page page;
            page.FontFamily(Media::FontFamily(L"Microsoft YaHei UI"));
            page.FontSize(BodyFontSize);
            page.Background(nullptr);
            Grid root;
            root.Padding({ 20, 8, 20, 12 });
            RowDefinition headingRow;
            headingRow.Height({ 1, GridUnitType::Auto });
            root.RowDefinitions().Append(headingRow);
            RowDefinition contentRow;
            contentRow.Height({ 1, GridUnitType::Star });
            root.RowDefinitions().Append(contentRow);
            RowDefinition actionsRow;
            actionsRow.Height({ 1, GridUnitType::Auto });
            root.RowDefinitions().Append(actionsRow);
            // The operation belongs in the real caption, not a duplicate heading.

            StackPanel fields;
            bool basicHeading = false;
            bool technicalHeading = false;
            const bool chinese = PRIMARYLANGID(::GetUserDefaultUILanguage()) == LANG_CHINESE;
            double nameWidth = 0;
            double valueWidth = 0;
            for (const auto& row : rows)
            {
                if (!row.Name.empty())
                {
                    auto label = MakeText(row.Name + L":");
                    label.TextWrapping(TextWrapping::NoWrap);
                    label.Measure({ 100000.0f, 100000.0f });
                    nameWidth = (std::max)(nameWidth, static_cast<double>(label.DesiredSize().Width));
                }
                auto value = MakeText(row.Value);
                value.TextWrapping(TextWrapping::NoWrap);
                value.Measure({ 100000.0f, 100000.0f });
                valueWidth = (std::max)(valueWidth, static_cast<double>(value.DesiredSize().Width));
            }
            nameWidth = (std::min)(nameWidth, 260.0);
            const double preferredWidth = nameWidth + (nameWidth ? 16.0 : 0.0) + (std::min)(valueWidth, 680.0);
            for (const auto& row : rows)
            {
                if (structured && propertyFormat)
                {
                    const bool technical = PropertyRank(row.Name) == 100;
                    bool& shown = technical ? technicalHeading : basicHeading;
                    if (!shown)
                    {
                        auto label = MakeText(technical
                            ? (chinese ? L"技术信息" : L"Technical details")
                            : (chinese ? L"基本信息" : L"General"));
                        label.FontWeight(winrt::Windows::UI::Text::FontWeight{ 400 });
                        label.Margin({ 0, technical && basicHeading ? 12.0 : 0.0, 0, 4 });
                        fields.Children().Append(label);
                        shown = true;
                    }
                }
                Grid property;
                property.MinHeight(PropertyRowHeight);
                property.Padding({ 0, 3, 0, 3 });
                property.HorizontalAlignment(HorizontalAlignment::Left);
                property.MaxWidth((std::max)(preferredWidth, 1.0));
                ColumnDefinition nameColumn;
                nameColumn.Width({ nameWidth ? nameWidth + 16.0 : 0.0, GridUnitType::Pixel });
                property.ColumnDefinitions().Append(nameColumn);
                ColumnDefinition valueColumn;
                valueColumn.Width({ 1, GridUnitType::Star });
                property.ColumnDefinitions().Append(valueColumn);
                if (!row.Name.empty())
                {
                    auto label = MakeText(row.Name + L":");
                    label.Margin({ 0, 0, 16, 0 });
                    property.Children().Append(label);
                }
                const auto& text = row.Value;
                auto value = MakeText(text, BodyFontSize, true);
                const wchar_t* pathLabel = ::K7ModernGetLegacyStringResource(1003);
                if ((structured && pathLabel && row.Name == pathLabel) ||
                    text.find(L":\\") != std::wstring::npos || text.rfind(L"\\\\", 0) == 0)
                {
                    value.TextWrapping(TextWrapping::NoWrap);
                    value.TextTrimming(TextTrimming::CharacterEllipsis);
                    value.MaxLines(1);
                    ToolTip tooltip;
                    tooltip.MaxWidth(640);
                    tooltip.Content(MakeText(text, BodyFontSize, true));
                    ToolTipService::SetToolTip(value, tooltip);
                }
                Grid::SetColumn(value, 1);
                property.Children().Append(value);
                fields.Children().Append(property);
            }

            ScrollViewer scroll;
            scroll.HorizontalScrollBarVisibility(ScrollBarVisibility::Disabled);
            scroll.VerticalScrollBarVisibility(ScrollBarVisibility::Auto);
            scroll.HorizontalScrollMode(ScrollMode::Disabled);
            scroll.IsTabStop(false);
            scroll.Content(fields);
            Grid::SetRow(scroll, 1);
            root.Children().Append(scroll);
            StackPanel actions;
            actions.Orientation(Orientation::Horizontal);
            actions.HorizontalAlignment(HorizontalAlignment::Right);
            actions.Margin({ 0, 12, 0, 0 });
            Button ok;
            ok.Content(winrt::box_value(chinese ? L"\u786e\u5b9a" : L"OK"));
            ok.MinWidth(120);
            ok.Height(32);
            ok.FontFamily(Media::FontFamily(L"Microsoft YaHei UI"));
            ok.FontSize(BodyFontSize);
            actions.Children().Append(ok);
            Grid::SetRow(actions, 2);
            root.Children().Append(actions);
            page.Content(root);

            window = ::CreateWindowExW(WS_EX_DLGMODALFRAME,
                L"Mile.Xaml.ContentWindow", title,
                WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
                CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, parent, nullptr, nullptr, nullptr);
            if (!window)
                return -1;
            ::MileAllowNonClientDefaultDrawingForWindow(window, TRUE);
            ok.Click([window](auto const&, auto const&)
            {
                ::PostMessageW(window, WM_CLOSE, 0, 0);
            });
            page.KeyDown([window](auto const&, Input::KeyRoutedEventArgs const& args)
            {
                if (args.Key() == winrt::Windows::System::VirtualKey::Escape ||
                    args.Key() == winrt::Windows::System::VirtualKey::Enter)
                {
                    args.Handled(true);
                    ::PostMessageW(window, WM_CLOSE, 0, 0);
                }
            });
            winrt::check_hresult(::MileXamlSetXamlContentForContentWindow(window, winrt::get_abi(page)));
            // The XAML host may replace caption metadata during attachment.
            // Keep the result dialog discoverable even when its progress owner
            // has been hidden while showing the final result.
            ::SetWindowTextW(window, title ? title : L"xZip");
            ApplyTaskSurface(window, page);

            MONITORINFO monitor = { sizeof(MONITORINFO) };
            ::GetMonitorInfoW(::MonitorFromWindow(parent ? parent : window,
                MONITOR_DEFAULTTONEAREST), &monitor);
            const int dpi = (int)::GetDpiForWindow(window);
            const int requestedHeight = (int)(130 + rows.size() * PropertyRowHeight);
            const int heightDip = (std::clamp)(requestedHeight, 190, 720);
            const int widthDip = (std::clamp)((int)(preferredWidth + 60.0), 520, 960);
            const int width = (std::min)(::MulDiv(widthDip, dpi, 96), (int)(monitor.rcWork.right - monitor.rcWork.left - 40));
            const int height = (std::min)(::MulDiv(heightDip, dpi, 96), (int)(monitor.rcWork.bottom - monitor.rcWork.top - 40));
            RECT owner = monitor.rcWork;
            if (parent)
                ::GetWindowRect(parent, &owner);
            const int x = (std::clamp)((int)(owner.left + owner.right - width) / 2,
                (int)monitor.rcWork.left, (int)monitor.rcWork.right - width);
            const int y = (std::clamp)((int)(owner.top + owner.bottom - height) / 2,
                (int)monitor.rcWork.top, (int)monitor.rcWork.bottom - height);
            ::SetWindowPos(window, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
            if (parent)
            {
                ::EnableWindow(parent, FALSE);
                ownerDisabled = true;
            }
            ::ShowWindow(window, SW_SHOW);
            ::UpdateWindow(window);
            const int result = ::MileXamlContentWindowDefaultMessageLoop();
            if (ownerDisabled)
            {
                ::EnableWindow(parent, TRUE);
                ::SetActiveWindow(parent);
            }
            return result;
        }
        catch (...)
        {
            if (ownerDisabled)
                ::EnableWindow(parent, TRUE);
            if (window && ::IsWindow(window))
            {
                ::DestroyWindow(window);
                MSG message;
                ::PeekMessageW(&message, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE);
            }
            return -1;
        }
    }
}
