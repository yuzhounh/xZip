/*
 * PROJECT:    NanaZip
 * FILE:       NanaZip.ShellExtension.cpp
 * PURPOSE:    Implementation for NanaZip Shell Extension
 *
 * LICENSE:    The MIT License
 *
 * MAINTAINER: MouriNaruto (Kenji.Mouri@outlook.com)
 */

#include <Windows.h>

#include <shlwapi.h>
#pragma comment(lib, "Shlwapi.lib")

#include <shobjidl_core.h>

#include <winrt/Windows.Foundation.h>

#include "../SevenZip/CPP/Common/Common.h"
#include "../SevenZip/CPP/Windows/DLL.h"
#include "../SevenZip/CPP/Windows/FileDir.h"
#include "../SevenZip/CPP/Windows/FileFind.h"
#include "../SevenZip/CPP/Windows/FileName.h"
#include "../SevenZip/CPP/Windows/ProcessUtils.h"
#include "../SevenZip/CPP/7zip/UI/Common/ArchiveName.h"
#include "../SevenZip/CPP/7zip/UI/Common/CompressCall.h"
#include "../SevenZip/CPP/7zip/UI/Common/ExtractingFilePath.h"
#include "../SevenZip/CPP/7zip/UI/Common/ZipRegistry.h"
#include "../SevenZip/CPP/7zip/UI/FileManager/FormatUtils.h"
#include "../SevenZip/CPP/7zip/UI/FileManager/LangUtils.h"
#include "../SevenZip/CPP/7zip/UI/Explorer/ContextMenuFlags.h"
#include "../SevenZip/CPP/7zip/UI/Explorer/resource.h"

// **************** NanaZip Modification Start ****************
#include "xZip.ShellMenu.h"
#include <K7User.XZipLanguage.h>
// **************** NanaZip Modification End ****************

namespace
{
    static UString GetNanaZipPath()
    {
        // **************** NanaZip Modification Start ****************
        return fs2us(NWindows::NDLL::GetModuleDirPrefix()) + L"xZip.exe";
        // **************** NanaZip Modification End ****************
    }
}

namespace NanaZip::ShellExtension
{
    // **************** NanaZip Modification Start ****************
    namespace CommandID = xZip::ShellMenu::CommandID;
    struct ShellSelection
    {
        std::vector<std::wstring> Paths;
        std::map<std::wstring, DWORD, xZip::ShellMenu::CaseInsensitiveWStringCompare> Attributes;

        DWORD Attribute(const std::wstring& path) const
        {
            const auto found = Attributes.find(path);
            return found == Attributes.end() ? INVALID_FILE_ATTRIBUTES : found->second;
        }

        xZip::ShellMenu::SelectionClassification Classify() const
        {
            return xZip::ShellMenu::ClassifySelection(Paths,
                [this](const std::wstring& path) { return Attribute(path); });
        }
    };

    static ShellSelection ReadSelection(IShellItemArray* selection)
    {
        ShellSelection result;
        if (!selection) return result;
        DWORD count = 0;
        if (FAILED(selection->GetCount(&count))) return result;
        result.Paths.reserve(count);
        for (DWORD i = 0; i < count; ++i)
        {
            winrt::com_ptr<IShellItem> item;
            if (FAILED(selection->GetItemAt(i, item.put()))) continue;
            LPWSTR path = nullptr;
            if (FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) || !path) continue;
            result.Paths.emplace_back(path);
            CoTaskMemFree(path);
            SFGAOF attributes = 0;
            if (SUCCEEDED(item->GetAttributes(SFGAO_FOLDER | SFGAO_STREAM, &attributes)))
                result.Attributes.emplace(result.Paths.back(),
                    (attributes & SFGAO_FOLDER) && !(attributes & SFGAO_STREAM)
                        ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL);
        }
        return result;
    }
    static std::wstring ParentFolder(const std::wstring& path)
    {
        const auto pos = path.find_last_of(L"\\/");
        return pos == std::wstring::npos ? L"" : path.substr(0, pos + 1);
    }
    static std::wstring ParentName(std::wstring folder)
    {
        while (!folder.empty() && (folder.back() == L'\\' || folder.back() == L'/')) folder.pop_back();
        auto name = folder.substr(folder.find_last_of(L"\\/") + 1);
        if (!name.empty() && name.back() != L':') return name;
        return XZipLanguage::UseChineseNow() ? L"归档" : L"Archive";
    }
    static std::wstring CompressionName(const std::vector<std::wstring>& paths, const ShellSelection& selection)
    {
        UStringVector names;
        for (const auto& path : paths) names.Add(path.c_str());
        NWindows::NFile::NFind::CFileInfo info;
        if (paths.size() == 1)
        {
            info.Attrib = selection.Attribute(paths.front());
            info.Name = us2fs(::PathFindFileNameW(paths.front().c_str()));
        }
        const auto name = CreateArchiveName(names,
            paths.size() == 1 && info.Attrib != INVALID_FILE_ATTRIBUTES ? &info : nullptr);
        return std::wstring(name.Ptr(), name.Len());
    }
    // **************** NanaZip Modification End ****************

    using SubCommandList = std::vector<winrt::com_ptr<IExplorerCommand>>;
    using SubCommandListIterator = SubCommandList::const_iterator;

    struct ExplorerCommandBase : public winrt::implements<
        ExplorerCommandBase,
        IExplorerCommand>
    {
    private:

        std::wstring m_Title;

        DWORD m_CommandID;
        bool m_IsSeparator;
        CBoolPair m_ElimDup;
        UInt32 m_WriteZone;

    public:

        ExplorerCommandBase(
            std::wstring const& Title = std::wstring(),
            DWORD CommandID = CommandID::None,
            CBoolPair const& ElimDup = CBoolPair(),
            UInt32 const& WriteZone = static_cast<UInt32>(-1)) :
            m_Title(Title),
            m_CommandID(CommandID),
            m_ElimDup(ElimDup),
            m_WriteZone(WriteZone)
        {
            this->m_IsSeparator = (this->m_CommandID == CommandID::None);
        }

#pragma region IExplorerCommand

        HRESULT STDMETHODCALLTYPE GetTitle(
            _In_opt_ IShellItemArray* psiItemArray,
            _Outptr_ LPWSTR* ppszName)
        {
            UNREFERENCED_PARAMETER(psiItemArray);

            if (this->m_IsSeparator)
            {
                *ppszName = nullptr;
                return S_FALSE;
            }

            return ::SHStrDupW(this->m_Title.c_str(), ppszName);
        }

        HRESULT STDMETHODCALLTYPE GetIcon(
            _In_opt_ IShellItemArray* psiItemArray,
            _Outptr_ LPWSTR* ppszIcon)
        {
            UNREFERENCED_PARAMETER(psiItemArray);

            *ppszIcon = nullptr;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetToolTip(
            _In_opt_ IShellItemArray* psiItemArray,
            _Outptr_ LPWSTR* ppszInfotip)
        {
            UNREFERENCED_PARAMETER(psiItemArray);
            *ppszInfotip = nullptr;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetCanonicalName(
            _Out_ GUID* pguidCommandName)
        {
            *pguidCommandName = GUID_NULL;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetState(
            _In_opt_ IShellItemArray* psiItemArray,
            _In_ BOOL fOkToBeSlow,
            _Out_ EXPCMDSTATE* pCmdState)
        {
            UNREFERENCED_PARAMETER(psiItemArray);
            UNREFERENCED_PARAMETER(fOkToBeSlow);
            *pCmdState = ECS_ENABLED;
            return S_OK;
        }

        // **************** NanaZip Modification Start ****************
        HRESULT STDMETHODCALLTYPE Invoke(IShellItemArray* selection, IBindCtx*)
        {
            if (m_IsSeparator) return E_NOTIMPL;
            try
            {
                const auto selected = ReadSelection(selection);
                if (m_CommandID == CommandID::ExtractEach)
                {
                    if (selected.Paths.empty()) return E_INVALIDARG;
                    UStringVector archives;
                    for (const auto& path : selected.Paths) archives.Add(path.c_str());
                    return ExtractArchives(archives, ParentFolder(selected.Paths.front()).c_str(),
                        false, false, m_WriteZone, false, false, true);
                }
                const auto classified = selected.Classify();
                const bool compression = m_CommandID == CommandID::CompressEach ||
                    m_CommandID == CommandID::Compress || m_CommandID == CommandID::CompressToZip ||
                    m_CommandID == CommandID::CompressTo7z || m_CommandID == CommandID::CompressToZipEmail;
                const auto& paths = compression ? selected.Paths : classified.allPaths;
                if (paths.empty()) return E_INVALIDARG;
                const auto base = ParentFolder(paths.front());
                UStringVector names;
                for (const auto& path : paths) names.Add(path.c_str());
                if (m_CommandID == CommandID::Open)
                {
                    if (classified.primaryArchivePaths.size() != 1) return E_INVALIDARG;
                    const WRes result = NWindows::MyCreateProcess(GetNanaZipPath(), GetQuotedString(classified.primaryArchivePaths.front().c_str()));
                    return result == 0 ? S_OK : HRESULT_FROM_WIN32(result);
                }
                if (m_CommandID == CommandID::Extract || m_CommandID == CommandID::ExtractHere ||
                    m_CommandID == CommandID::ExtractTo || m_CommandID == CommandID::ExtractOnlyArchives)
                {
                    if (classified.primaryArchivePaths.empty()) return E_INVALIDARG;
                    UStringVector archives;
                    for (const auto& path : classified.primaryArchivePaths) archives.Add(path.c_str());
                    std::wstring folder = base;
                    if (m_CommandID == CommandID::ExtractTo)
                        folder += classified.logicalArchiveCount == 1 ?
                            xZip::ShellMenu::GetArchiveBaseSubfolder(PathFindFileNameW(classified.primaryArchivePaths.front().c_str())) + L"\\" : ParentName(base) + L"\\";
                    return ExtractArchives(archives, folder.c_str(),
                        m_CommandID == CommandID::Extract || m_CommandID == CommandID::ExtractOnlyArchives,
                        false, m_WriteZone, false, false);
                }
                if (m_CommandID == CommandID::CompressEach)
                    return BatchCompressFiles(base.c_str(), names);
                const bool is7z = m_CommandID == CommandID::CompressTo7z;
                const bool dialog = m_CommandID == CommandID::Compress;
                const bool email = m_CommandID == CommandID::CompressToZipEmail;
                if (!dialog && !email && !is7z && m_CommandID != CommandID::CompressToZip) return E_INVALIDARG;
                const auto name = CompressionName(paths, selected) + (dialog ? L"" : (is7z ? L".7z" : L".zip"));
                return CompressFiles(base.c_str(), name.c_str(), is7z ? L"7z" : L"zip", dialog,
                    names, email, dialog, false);
            }
            catch (...) { return winrt::to_hresult(); }
        }
        // **************** NanaZip Modification End ****************

        HRESULT STDMETHODCALLTYPE GetFlags(
            _Out_ EXPCMDFLAGS* pFlags)
        {
            *pFlags =
                this->m_IsSeparator
                ? ECF_ISSEPARATOR
                : ECF_DEFAULT;
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE EnumSubCommands(
            _Outptr_ IEnumExplorerCommand** ppEnum)
        {
            *ppEnum = nullptr;
            return E_NOTIMPL;
        }

#pragma endregion
    };


    struct ExplorerCommandRoot : public winrt::implements<
        ExplorerCommandRoot,
        IExplorerCommand,
        IEnumExplorerCommand>
    {
    private:

        DWORD m_ContextMenuFlags;
        CBoolPair m_ContextMenuElimDup;

        bool m_Initialized = false;
        // **************** NanaZip Modification Start ****************
        winrt::com_ptr<IShellItemArray> m_Selection;
        // **************** NanaZip Modification End ****************
        SubCommandList m_SubCommands;
        SubCommandListIterator m_CurrentSubCommand;

        // **************** NanaZip Modification Start ****************
        void Initialize(IShellItemArray* selection)
        {
            if (m_Initialized || !selection) return;
            const auto selected = ReadSelection(selection);
            const auto classified = selected.Classify();
            if (classified.allPaths.empty()) return;
            CContextMenuInfo info;
            info.Load();
            const auto base = ParentFolder(classified.allPaths.front());
            const auto singleFolder = classified.primaryArchivePaths.empty() ? L"" :
                xZip::ShellMenu::GetArchiveBaseSubfolder(PathFindFileNameW(classified.primaryArchivePaths.front().c_str())) + L"\\";
            const auto items = xZip::ShellMenu::BuildMenuPlan(classified.situation, singleFolder,
                ParentName(base), info.Flags, CompressionName(classified.allPaths, selected), XZipLanguage::UseChineseNow());
            for (const auto& item : items)
                m_SubCommands.push_back(winrt::make<ExplorerCommandBase>(item.title, item.commandId, info.ElimDup, info.WriteZone));
            m_Initialized = true;
        }
        // **************** NanaZip Modification End ****************

    public:

        ExplorerCommandRoot()
        {
            CContextMenuInfo ContextMenuInfo;
            ContextMenuInfo.Load();
            this->m_ContextMenuFlags = ContextMenuInfo.Flags;
            this->m_ContextMenuElimDup = ContextMenuInfo.ElimDup;
        }

#pragma region IExplorerCommand

        HRESULT STDMETHODCALLTYPE GetTitle(
            _In_opt_ IShellItemArray* psiItemArray,
            _Outptr_ LPWSTR* ppszName)
        {
            // **************** NanaZip Modification Start ****************
            if (!ppszName) return E_POINTER;
            UNREFERENCED_PARAMETER(psiItemArray);
            // Shell may request this metadata before it supplies a selection.
            if (psiItemArray) m_Selection.copy_from(psiItemArray);
            return ::SHStrDupW(L"xZip", ppszName);
            // **************** NanaZip Modification End ****************
        }

        HRESULT STDMETHODCALLTYPE GetIcon(
            _In_opt_ IShellItemArray* psiItemArray,
            _Outptr_ LPWSTR* ppszIcon)
        {
            UNREFERENCED_PARAMETER(psiItemArray);
            UString Path = ::GetNanaZipPath();
            // **************** NanaZip Modification Start ****************
            std::wstring Icon = L"\"";
            Icon.append(Path.Ptr(), Path.Len());
            Icon += L"\",0";
            // **************** NanaZip Modification End ****************
            return ::SHStrDupW(Icon.c_str(), ppszIcon);
        }

        HRESULT STDMETHODCALLTYPE GetToolTip(
            _In_opt_ IShellItemArray* psiItemArray,
            _Outptr_ LPWSTR* ppszInfotip)
        {
            UNREFERENCED_PARAMETER(psiItemArray);
            *ppszInfotip = nullptr;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetCanonicalName(
            _Out_ GUID* pguidCommandName)
        {
            *pguidCommandName = GUID_NULL;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetState(
            _In_opt_ IShellItemArray* psiItemArray,
            _In_ BOOL fOkToBeSlow,
            _Out_ EXPCMDSTATE* pCmdState)
        {
            // **************** NanaZip Modification Start ****************
            if (!pCmdState) return E_POINTER;
            *pCmdState = ECS_HIDDEN;
            if (!psiItemArray) return S_OK;
            if (!m_Initialized && !fOkToBeSlow) return E_PENDING;
            this->Initialize(psiItemArray);
            *pCmdState = m_SubCommands.empty() ? ECS_HIDDEN : ECS_ENABLED;
            return S_OK;
            // **************** NanaZip Modification End ****************
        }

        HRESULT STDMETHODCALLTYPE Invoke(
            _In_opt_ IShellItemArray* psiItemArray,
            _In_opt_ IBindCtx* pbc)
        {
            UNREFERENCED_PARAMETER(psiItemArray);
            UNREFERENCED_PARAMETER(pbc);
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetFlags(
            _Out_ EXPCMDFLAGS* pFlags)
        {
            *pFlags = ECF_HASSUBCOMMANDS;
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE EnumSubCommands(
            _Outptr_ IEnumExplorerCommand** ppEnum)
        {
            // **************** NanaZip Modification Start ****************
            // Also support hosts that enumerate directly after requesting a title.
            if (!ppEnum) return E_POINTER;
            if (!m_Initialized) Initialize(m_Selection.get());
            // **************** NanaZip Modification End ****************
            if (this->m_SubCommands.empty())
            {
                *ppEnum = nullptr;
                return E_NOTIMPL;
            }
            else
            {
                this->m_CurrentSubCommand = this->m_SubCommands.cbegin();
                return this->QueryInterface(IID_PPV_ARGS(ppEnum));
            }
        }

#pragma endregion

#pragma region IEnumExplorerCommand

        HRESULT STDMETHODCALLTYPE Next(
            _In_ ULONG celt,
            _Out_ IExplorerCommand** pUICommand,
            _Out_opt_ ULONG* pceltFetched)
        {
            ULONG Fetched = 0;

            for (
                ULONG i = 0;
                (i < celt) &&
                (this->m_CurrentSubCommand != this->m_SubCommands.cend());
                ++i)
            {
                this->m_CurrentSubCommand->copy_to(&pUICommand[i]);
                ++Fetched;
                ++this->m_CurrentSubCommand;
            }

            if (pceltFetched)
            {
                *pceltFetched = Fetched;
            }

            return (Fetched == celt) ? S_OK : S_FALSE;
        }

        HRESULT STDMETHODCALLTYPE Skip(
            _In_ ULONG celt)
        {
            UNREFERENCED_PARAMETER(celt);
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE Reset()
        {
            this->m_CurrentSubCommand = this->m_SubCommands.cbegin();
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE Clone(
            _Out_ IEnumExplorerCommand** ppenum)
        {
            *ppenum = nullptr;
            return E_NOTIMPL;
        }

#pragma endregion
    };

    // **************** NanaZip Modification Start ****************
    // Dedicated unpackaged xZip identity; do not take over NanaZip's COM class.
    struct DECLSPEC_UUID("7E83CDFA-8DB2-4FE6-9F09-30AC0D52C07D")
    // **************** NanaZip Modification End ****************
        ClassFactory : public winrt::implements<
        ClassFactory, IClassFactory>
    {
    public:

        HRESULT STDMETHODCALLTYPE CreateInstance(
            _In_opt_ IUnknown* pUnkOuter,
            _In_ REFIID riid,
            _COM_Outptr_ void** ppvObject) noexcept override
        {
            // **************** NanaZip Modification Start ****************
            if (!ppvObject) return E_POINTER;
            *ppvObject = nullptr;
            if (pUnkOuter) return CLASS_E_NOAGGREGATION;
            // **************** NanaZip Modification End ****************

            try
            {
                return winrt::make<ExplorerCommandRoot>()->QueryInterface(
                    riid, ppvObject);
            }
            catch (...)
            {
                return winrt::to_hresult();
            }
        }

        HRESULT STDMETHODCALLTYPE LockServer(
            _In_ BOOL fLock) noexcept override
        {
            if (fLock)
            {
                ++winrt::get_module_lock();
            }
            else
            {
                --winrt::get_module_lock();
            }

            return S_OK;
        }
    };
}

EXTERN_C HRESULT STDAPICALLTYPE DllCanUnloadNow()
{
    if (winrt::get_module_lock())
    {
        return S_FALSE;
    }

    winrt::clear_factory_cache();
    return S_OK;
}

EXTERN_C HRESULT STDAPICALLTYPE DllGetClassObject(
    _In_ REFCLSID rclsid,
    _In_ REFIID riid,
    _Outptr_ LPVOID* ppv)
{
    if (!ppv)
    {
        return E_POINTER;
    }

    if (riid != IID_IClassFactory && riid != IID_IUnknown)
    {
        return E_NOINTERFACE;
    }

    if (rclsid != __uuidof(NanaZip::ShellExtension::ClassFactory))
    {
        return E_INVALIDARG;
    }

    try
    {
        return winrt::make<NanaZip::ShellExtension::ClassFactory>(
            )->QueryInterface(riid, ppv);
    }
    catch (...)
    {
        return winrt::to_hresult();
    }
}

long g_DllRefCount = 0;
HWND g_HWND = nullptr;
HINSTANCE g_hInstance = nullptr;

// Only used in Shell Extension to check whether NanaZip Modern is loaded.
EXTERN_C HMODULE K7ModernCurrentModule;

BOOL WINAPI DllMain(
    _In_ HINSTANCE hinstDLL,
    _In_ DWORD fdwReason,
    _In_ LPVOID lpvReserved)
{
    UNREFERENCED_PARAMETER(lpvReserved);

    switch (fdwReason)
    {
    case DLL_PROCESS_ATTACH:
    {
        g_hInstance = hinstDLL;
        ::K7ModernCurrentModule = hinstDLL;
        break;
    }
    case DLL_THREAD_ATTACH:
        break;
    case DLL_THREAD_DETACH:
        break;
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}
