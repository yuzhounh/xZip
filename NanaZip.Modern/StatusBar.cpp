#include "pch.h"
#include "StatusBar.h"
#include "StatusBar.g.cpp"

using namespace winrt::NanaZip::Modern::implementation;

DEPENDENCY_PROPERTY_SOURCE_BOX(
    Text1,
    winrt::hstring,
    StatusBar,
    winrt::NanaZip::Modern::StatusBar
);

DEPENDENCY_PROPERTY_SOURCE_BOX(
    Text2,
    winrt::hstring,
    StatusBar,
    winrt::NanaZip::Modern::StatusBar
);
// **************** NanaZip Modification Start ****************
// The Text3 and Text4 property sources were removed; see StatusBar.idl.
// **************** NanaZip Modification End ****************
