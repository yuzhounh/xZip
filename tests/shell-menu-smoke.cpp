// **************** NanaZip Modification Start ****************
// Exercise the native IExplorerCommand, optionally without COM registration.
// **************** NanaZip Modification End ****************
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <wrl/client.h>
#include <iostream>
#include <string>
#include <vector>
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "user32.lib")
using Microsoft::WRL::ComPtr;

static std::string Utf8(const wchar_t* value)
{
    if (!value) return "<empty>";
    int size = WideCharToMultiByte(CP_UTF8, 0, value, -1, nullptr, 0, nullptr, nullptr);
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, value, -1, result.data(), size, nullptr, nullptr);
    result.resize(size - 1);
    return result;
}

// **************** NanaZip Modification Start ****************
// Exercise the actual Shell menu bridge, not just direct COM enumeration.
static int CheckExplorerMenu(PCIDLIST_ABSOLUTE item, int expectedCount)
{
    ComPtr<IShellFolder> parent;
    PCUITEMID_CHILD child = nullptr;
    HRESULT hr = SHBindToParent(item, IID_PPV_ARGS(&parent), &child);
    if (FAILED(hr)) return 12;
    ComPtr<IContextMenu> context;
    hr = parent->GetUIObjectOf(nullptr, 1, &child, IID_IContextMenu, nullptr,
        reinterpret_cast<void **>(context.GetAddressOf()));
    if (FAILED(hr)) return 13;
    struct Menu {
        HMENU Handle = CreatePopupMenu();
        ~Menu() { if (Handle) DestroyMenu(Handle); }
    } menu;
    if (!menu.Handle) return 14;
    hr = context->QueryContextMenu(menu.Handle, 0, 1, 0x7FFF,
        CMF_NORMAL | CMF_SYNCCASCADEMENU);
    if (FAILED(hr)) return 15;
    for (int i = 0; i < GetMenuItemCount(menu.Handle); ++i)
    {
        wchar_t title[512] = {};
        GetMenuStringW(menu.Handle, i, title, ARRAYSIZE(title), MF_BYPOSITION);
        if (!wcsstr(title, L"xZip")) continue;
        HMENU submenu = GetSubMenu(menu.Handle, i);
        std::cout << "Explorer root: " << Utf8(title) << "; submenu=" << (submenu ? "yes" : "no") << '\n';
        if (!submenu) return 16;
        ComPtr<IContextMenu3> context3;
        ComPtr<IContextMenu2> context2;
        if (SUCCEEDED(context.As(&context3)))
        {
            LRESULT result = 0;
            context3->HandleMenuMsg2(WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(submenu),
                MAKELPARAM(i, FALSE), &result);
        }
        else if (SUCCEEDED(context.As(&context2)))
            context2->HandleMenuMsg(WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(submenu), MAKELPARAM(i, FALSE));
        const int count = GetMenuItemCount(submenu);
        for (int j = 0; j < count; ++j)
        {
            GetMenuStringW(submenu, j, title, ARRAYSIZE(title), MF_BYPOSITION);
            std::cout << j << ": " << Utf8(title) << '\n';
        }
        return count == expectedCount ? 0 : 17;
    }
    std::cerr << "Explorer xZip submenu was not created\n";
    return 18;
}
// **************** NanaZip Modification End ****************

// **************** NanaZip Modification Start ****************
struct DefaultMenuRegistry
{
    HKEY Key = nullptr;
    std::wstring Path;
    bool OwnsKey = false;
    bool Overridden = false;

    bool Open()
    {
        Path = L"Software\\xZip Menu Smoke " + std::to_wstring(GetCurrentProcessId()) +
            L"-" + std::to_wstring(GetTickCount64());
        DWORD disposition;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, Path.c_str(), 0, nullptr, REG_OPTION_VOLATILE,
                KEY_ALL_ACCESS, nullptr, &Key, &disposition) != ERROR_SUCCESS)
            return false;
        OwnsKey = disposition == REG_CREATED_NEW_KEY;
        Overridden = OwnsKey && RegOverridePredefKey(HKEY_CURRENT_USER, Key) == ERROR_SUCCESS;
        return Overridden;
    }

    ~DefaultMenuRegistry()
    {
        if (Overridden)
            RegOverridePredefKey(HKEY_CURRENT_USER, nullptr);
        if (Key)
            RegCloseKey(Key);
        if (OwnsKey)
            RegDeleteKeyW(HKEY_CURRENT_USER, Path.c_str());
    }
};
// **************** NanaZip Modification End ****************

int wmain(int argc, wchar_t** argv)
{
    if (argc < 2) return 2;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    std::vector<PIDLIST_ABSOLUTE> items;
    int invoke = -1;
    // **************** NanaZip Modification Start ****************
    const wchar_t *dllPath = nullptr;
    bool shellMenu = false;
    bool defaultMenu = false;
    DefaultMenuRegistry registry;
    struct Module {
        HMODULE Handle = nullptr;
        ~Module() { if (Handle) FreeLibrary(Handle); }
    } module;
    // **************** NanaZip Modification End ****************
    // **************** NanaZip Modification Start ****************
    int expectedCount = 3;
    // **************** NanaZip Modification End ****************
    for (int i = 1; i < argc; ++i)
    {
        // **************** NanaZip Modification Start ****************
        if (wcscmp(argv[i], L"--shell-menu") == 0) { shellMenu = true; continue; }
        if (wcscmp(argv[i], L"--default-menu") == 0) { defaultMenu = true; continue; }
        // **************** NanaZip Modification End ****************
        // **************** NanaZip Modification Start ****************
        if (wcsncmp(argv[i], L"--dll=", 6) == 0)
        {
            dllPath = argv[i] + 6;
            continue;
        }
        // **************** NanaZip Modification End ****************
        // **************** NanaZip Modification Start ****************
        if (wcsncmp(argv[i], L"--expected-count=", 17) == 0)
        {
            expectedCount = _wtoi(argv[i] + 17);
            continue;
        }
        // **************** NanaZip Modification End ****************
        if (wcsncmp(argv[i], L"--invoke=", 9) == 0)
        {
            invoke = _wtoi(argv[i] + 9);
            continue;
        }
        PIDLIST_ABSOLUTE id = nullptr;
        if (FAILED(SHParseDisplayName(argv[i], nullptr, &id, 0, nullptr))) return 3;
        items.push_back(id);
    }
    // **************** NanaZip Modification Start ****************
    if (defaultMenu && (!dllPath || shellMenu))
        return 2;
    if (shellMenu)
    {
        const int result = items.size() == 1 ? CheckExplorerMenu(items[0], expectedCount) : 2;
        for (auto id : items) CoTaskMemFree(id);
        return result;
    }
    // **************** NanaZip Modification End ****************
    ComPtr<IShellItemArray> selection;
    HRESULT hr = SHCreateShellItemArrayFromIDLists(static_cast<UINT>(items.size()),
        const_cast<PCIDLIST_ABSOLUTE*>(items.data()), &selection);
    for (auto id : items) CoTaskMemFree(id);
    if (FAILED(hr)) return 4;
    CLSID clsid;
    // **************** NanaZip Modification Start ****************
    CLSIDFromString(L"{7E83CDFA-8DB2-4FE6-9F09-30AC0D52C07D}", &clsid);
    ComPtr<IExplorerCommand> root;
    if (dllPath)
    {
        if (defaultMenu && !registry.Open())
        {
            std::cerr << "Cannot isolate the user registry for a default menu test.\n";
            return 21;
        }
        module.Handle = LoadLibraryExW(dllPath, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!module.Handle) return 5;
        using GetClass = HRESULT (STDAPICALLTYPE *)(REFCLSID, REFIID, void **);
        const auto getClass = reinterpret_cast<GetClass>(GetProcAddress(module.Handle, "DllGetClassObject"));
        if (!getClass) return 5;
        ComPtr<IClassFactory> factory;
        hr = getClass(clsid, IID_PPV_ARGS(&factory));
        if (SUCCEEDED(hr)) hr = factory->CreateInstance(nullptr, IID_PPV_ARGS(&root));
    }
    else
        hr = CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&root));
    // **************** NanaZip Modification End ****************
    if (FAILED(hr)) { std::wcerr << L"Activation: " << std::hex << hr; return 5; }
    // **************** NanaZip Modification Start ****************
    // Shell metadata queries can precede the selected-item state query.
    LPWSTR metadataTitle = nullptr;
    hr = root->GetTitle(nullptr, &metadataTitle);
    CoTaskMemFree(metadataTitle);
    if (FAILED(hr)) { std::wcerr << L"Metadata title: " << std::hex << hr; return 19; }
    EXPCMDSTATE state = ECS_HIDDEN;
    hr = root->GetState(selection.Get(), TRUE, &state);
    if (FAILED(hr) || state != ECS_ENABLED) return 20;
    // **************** NanaZip Modification End ****************
    LPWSTR title = nullptr;
    hr = root->GetTitle(selection.Get(), &title);
    if (FAILED(hr)) { std::wcerr << L"GetTitle: " << std::hex << hr; return 6; }
    std::cout << "Root: " << Utf8(title) << '\n';
    CoTaskMemFree(title);
    ComPtr<IEnumExplorerCommand> commands;
    if (FAILED(root->EnumSubCommands(&commands))) return 7;
    unsigned count = 0;
    ComPtr<IExplorerCommand> command;
    ULONG fetched = 0;
    while (commands->Next(1, &command, &fetched) == S_OK && fetched)
    {
        // **************** NanaZip Modification Start ****************
        EXPCMDFLAGS flags = ECF_DEFAULT;
        command->GetFlags(&flags);
        if (flags & ECF_ISSEPARATOR)
        {
            std::cout << "---\n";
            command.Reset();
            continue;
        }
        // **************** NanaZip Modification End ****************
        title = nullptr;
        command->GetTitle(selection.Get(), &title);
        std::cout << count << ": " << Utf8(title) << '\n';
        if (!title || !*title) return 8;
        CoTaskMemFree(title);
        LPWSTR icon = nullptr;
        command->GetIcon(selection.Get(), &icon);
        if (icon) { CoTaskMemFree(icon); return 9; }
        if (static_cast<int>(count) == invoke)
        {
            hr = command->Invoke(selection.Get(), nullptr);
            if (FAILED(hr)) { std::wcerr << L"Invoke: " << std::hex << hr; return 10; }
        }
        ++count;
        command.Reset();
    }
    // **************** NanaZip Modification Start ****************
    return count == static_cast<unsigned>(expectedCount) ? 0 : 11;
    // **************** NanaZip Modification End ****************
}
