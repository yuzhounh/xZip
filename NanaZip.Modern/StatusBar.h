#pragma once

#include "StatusBar.g.h"
#include "ControlMacros.h"

namespace winrt::NanaZip::Modern::implementation
{
    struct StatusBar : StatusBarT<StatusBar>
    {
        StatusBar() = default;

        DEPENDENCY_PROPERTY_HEADER(Text1, winrt::hstring);
        DEPENDENCY_PROPERTY_HEADER(Text2, winrt::hstring);
        // **************** NanaZip Modification Start ****************
        // Text3 and Text4 were removed together with their IDL declarations.
        // **************** NanaZip Modification End ****************
    };
}

namespace winrt::NanaZip::Modern::factory_implementation
{
    struct StatusBar : StatusBarT<StatusBar, implementation::StatusBar>
    { };
}
