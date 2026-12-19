#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <string>

namespace TharaNav
{
// Rewrites shell32.dll.mun's UTF-8 FolderLayout UIFILE resources (#3-#6, #19-#21)
// in memory so the Classic Details pane sits at the bottom (Windows 7 style)
// while keeping the Preview pane (ReadingPane) docked on the right.
struct DetailsPaneBottom
{
    static constexpr DWORD OptionFlag = 16384u; // DetailsBottomFlag

    using FindResourceWFn = HRSRC(WINAPI *)(HMODULE, LPCWSTR, LPCWSTR);
    using FindResourceExWFn = HRSRC(WINAPI *)(HMODULE, LPCWSTR, LPCWSTR, WORD);
    using LoadResourceFn = HGLOBAL(WINAPI *)(HMODULE, HRSRC);
    using LockResourceFn = LPVOID(WINAPI *)(HGLOBAL);
    using SizeofResourceFn = DWORD(WINAPI *)(HMODULE, HRSRC);

    struct PatchedSlot
    {
        void **slot;
        void *original;
        void *replacement;
    };

    struct OverrideEntry
    {
        uint32_t magic;
        HMODULE module;
        WORD resId;
        std::string xml;
    };

    static constexpr uint32_t EntryMagic = 0x54444231u;
    static constexpr size_t MaxSlots = 32;
    static constexpr size_t MaxEntries = 16;

    static inline CRITICAL_SECTION lock{};
    static inline bool lockReady = false;
    static inline FindResourceWFn origFindResourceW = nullptr;
    static inline FindResourceExWFn origFindResourceExW = nullptr;
    static inline LoadResourceFn origLoadResource = nullptr;
    static inline LockResourceFn origLockResource = nullptr;
    static inline SizeofResourceFn origSizeofResource = nullptr;
    static inline PatchedSlot slots[MaxSlots]{};
    static inline size_t slotCount = 0;
    static inline OverrideEntry entries[MaxEntries]{};
    static inline size_t entryCount = 0;
    static inline HMODULE cachedShell32 = nullptr;
    static inline HMODULE cachedShell32Mun = nullptr;

    static void Initialize()
    {
        if (!lockReady)
        {
            InitializeCriticalSectionAndSpinCount(&lock, 400);
            lockReady = true;
        }
    }

    static bool IsFolderLayoutId(LPCWSTR name, LPCWSTR type, WORD &outId)
    {
        if (!type || IS_INTRESOURCE(type) || _wcsicmp(type, L"UIFILE") != 0) return false;
        if (!IS_INTRESOURCE(name)) return false;
        const ULONG_PTR id = reinterpret_cast<ULONG_PTR>(name);
        switch (id)
        {
        case 3u:
        case 4u:
        case 5u:
        case 6u:
        case 19u:
        case 20u:
        case 21u:
            outId = static_cast<WORD>(id);
            return true;
        default:
            return false;
        }
    }

    static bool EndsWithInsensitive(const wchar_t *text, const wchar_t *suffix)
    {
        if (!text || !suffix) return false;
        size_t tlen = std::wcslen(text);
        size_t slen = std::wcslen(suffix);
        if (tlen < slen) return false;
        return CompareStringOrdinal(text + tlen - slen, static_cast<int>(slen), suffix, static_cast<int>(slen), TRUE) ==
               CSTR_EQUAL;
    }

    static bool IsShell32Module(HMODULE inst)
    {
        if (!inst) return false;
        if (inst == cachedShell32 || inst == cachedShell32Mun) return true;
        wchar_t path[MAX_PATH]{};
        DWORD len = GetModuleFileNameW(inst, path, MAX_PATH);
        if (len == 0 || len >= MAX_PATH) return false;
        if (EndsWithInsensitive(path, L"\\shell32.dll"))
        {
            cachedShell32 = inst;
            return true;
        }
        if (EndsWithInsensitive(path, L"\\shell32.dll.mun"))
        {
            cachedShell32Mun = inst;
            return true;
        }
        return false;
    }

    static bool IsModernExplorerLayout()
    {
        wchar_t build[32]{};
        DWORD bytes = sizeof(build);
        if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                         L"CurrentBuild", RRF_RT_REG_SZ, nullptr, build, &bytes) != ERROR_SUCCESS)
            return false;
        wchar_t *end{};
        unsigned long number = std::wcstoul(build, &end, 10);
        if (!end || end == build || *end || number < 21996u) return false;
        const wchar_t *overrides[] = {
            L"Software\\Classes\\CLSID\\{2aa9162e-c906-4dd9-ad0b-3d24a8eef5a0}\\InProcServer32",
            L"Software\\Classes\\CLSID\\{6480100b-5a83-4d1e-9f69-8ae5a88e9a33}\\InProcServer32"};
        for (const auto path : overrides)
        {
            wchar_t value[2]{};
            DWORD size = sizeof(value);
            if (RegGetValueW(HKEY_CURRENT_USER, path, nullptr, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND,
                             nullptr, value, &size) == ERROR_SUCCESS &&
                value[0] == L'\0')
                return false;
        }
        return true;
    }

    static bool IsOptionEnabled()
    {
        DWORD flags{}, size = sizeof(flags);
        if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\TharaThemeExplorer\\NavigationStyle", L"Options",
                         RRF_RT_REG_DWORD, nullptr, &flags, &size) != ERROR_SUCCESS)
            return false;
        if (!(flags & OptionFlag)) return false;
        wchar_t owner[40]{};
        DWORD ownerBytes = sizeof(owner);
        const wchar_t *registration =
            L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Browser Helper "
            L"Objects\\{9E2F7198-4575-4569-B4C6-A56905EEAF86}";
        if (RegGetValueW(HKEY_LOCAL_MACHINE, registration, L"TharaNavigationOwner", RRF_RT_REG_SZ, nullptr, owner,
                         &ownerBytes) != ERROR_SUCCESS ||
            wcscmp(owner, L"Thara.NavigationStyle.1") != 0)
            return false;
        return !IsModernExplorerLayout();
    }

    static bool TransformFolderLayoutXml(const char *src, size_t srcLen, std::string &out)
    {
        if (!src || srcLen < 64) return false;
        const std::string input(src, srcLen);
        if (input.find("<duixml") == std::string::npos ||
            input.find("resid=\"FolderLayout\"") == std::string::npos ||
            input.find("atom(PreviewContainer)") != std::string::npos)
            return false;

        const size_t statusStart = input.find("<StatusBarModule");
        if (statusStart == std::string::npos) return false;
        const size_t statusEnd = input.find('>', statusStart);
        if (statusEnd == std::string::npos) return false;

        const char *detailsTag = "<DetailsContainer layoutpos=\"right\"/>";
        const size_t detailsPos = input.find(detailsTag, statusEnd);
        if (detailsPos == std::string::npos) return false;

        const char *previewBlock =
            "\r\n<TemplateBackground id=\"atom(PreviewContainer)\" height=\"90rp\" layoutpos=\"bottom\" layout=\"filllayout()\">"
            "\r\n<TemplateBackground id=\"atom(PreviewShineLayer)\"/>"
            "\r\n<PreviewBackground id=\"atom(BackgroundClear)\" background=\"ARGB(0, 0, 0, 0)\" layout=\"borderlayout()\">"
            "\r\n<PreviewThumbnail ModuleID=\"PreviewThumbnailModule\" MaxThumbSize=\"256\" layoutpos=\"Left\"/>"
            "\r\n<Element layoutpos=\"Client\" layout=\"filllayout()\">"
            "\r\n<PreviewMetadata ModuleID=\"PreviewMetadataModule\" NullSelectPropertyString=\"prop:*System.OfflineStatus;*System.OfflineAvailability\" layoutpos=\"Client\"/>"
            "\r\n</Element>"
            "\r\n</PreviewBackground>"
            "\r\n<Sizer id=\"atom(PreviewPaneSizer)\" sizingtarget=\"atom(PreviewContainer)\" FramePersistType=\"2\" SlidesUpAndDown=\"true\" layoutpos=\"top\" DownOrRightGrowsTarget=\"false\"/>"
            "\r\n</TemplateBackground>";

        const char *readingBlock =
            "<TemplateBackground id=\"atom(ReadingPane)\" layout=\"filllayout()\" layoutpos=\"right\">"
            "\r\n<PreviewThumbnail ModuleID=\"ReadingPaneThumbnailModule\" HideProperty=\"PreviewHandlerRunning\" Vertical=\"true\" layoutpos=\"client\" background=\"ARGB(0, 0, 0, 0)\"/>"
            "\r\n<ReadingPaneModule ModuleID=\"ReadingPaneModule\" layoutpos=\"none\"/>"
            "\r\n</TemplateBackground>"
            "\r\n<Sizer id=\"atom(ReadingPaneSizer)\" sizingtarget=\"atom(ReadingPane)\" GrowTargetFirst=\"true\" SlidesUpAndDown=\"false\" PrioritySizer=\"atom(PageSpaceControlSizer)\" DownOrRightGrowsTarget=\"false\" FramePersistType=\"2\" layoutpos=\"Right\"/>";

        out.clear();
        out.reserve(input.size() + 1024);
        out.append(input, 0, statusEnd + 1);
        out.append(previewBlock);
        out.append(input, statusEnd + 1, detailsPos - (statusEnd + 1));
        out.append(readingBlock);
        const size_t tailPos = detailsPos + std::strlen(detailsTag);
        out.append(input, tailPos, input.size() - tailPos);
        return true;
    }

    static OverrideEntry *FindOverride(const void *handle)
    {
        if (!handle || !lockReady) return nullptr;
        const uintptr_t p = reinterpret_cast<uintptr_t>(handle);
        const uintptr_t begin = reinterpret_cast<uintptr_t>(&entries[0]);
        const uintptr_t end = reinterpret_cast<uintptr_t>(&entries[MaxEntries]);
        if (p < begin || p >= end) return nullptr;
        if ((p - begin) % sizeof(OverrideEntry) != 0) return nullptr;
        auto *entry = const_cast<OverrideEntry *>(reinterpret_cast<const OverrideEntry *>(p));
        return entry->magic == EntryMagic && !entry->xml.empty() ? entry : nullptr;
    }

    static HRSRC BuildOrGetOverride(HMODULE mod, WORD id, HRSRC realRes)
    {
        if (!realRes || !origLoadResource || !origLockResource || !origSizeofResource) return realRes;
        if (!lockReady) return realRes;
        EnterCriticalSection(&lock);
        for (size_t i = 0; i < entryCount; ++i)
        {
            if (entries[i].magic == EntryMagic && entries[i].module == mod && entries[i].resId == id)
            {
                HRSRC ret = reinterpret_cast<HRSRC>(&entries[i]);
                LeaveCriticalSection(&lock);
                return ret;
            }
        }
        HRSRC result = realRes;
        if (entryCount < MaxEntries)
        {
            DWORD sz = origSizeofResource(mod, realRes);
            HGLOBAL loaded = sz > 0 ? origLoadResource(mod, realRes) : nullptr;
            const char *raw = loaded ? static_cast<const char *>(origLockResource(loaded)) : nullptr;
            std::string rewritten;
            if (raw && TransformFolderLayoutXml(raw, sz, rewritten))
            {
                OverrideEntry &slot = entries[entryCount++];
                slot.magic = EntryMagic;
                slot.module = mod;
                slot.resId = id;
                slot.xml = rewritten;
                result = reinterpret_cast<HRSRC>(&slot);
            }
        }
        LeaveCriticalSection(&lock);
        return result;
    }

    static HRSRC WINAPI FindResourceWHook(HMODULE mod, LPCWSTR name, LPCWSTR type)
    {
        HRSRC realRes = origFindResourceW ? origFindResourceW(mod, name, type) : nullptr;
        WORD id = 0;
        if (realRes && IsFolderLayoutId(name, type, id) && IsShell32Module(mod) && IsOptionEnabled())
        {
            return BuildOrGetOverride(mod, id, realRes);
        }
        return realRes;
    }

    static HRSRC WINAPI FindResourceExWHook(HMODULE mod, LPCWSTR type, LPCWSTR name, WORD lang)
    {
        HRSRC realRes = origFindResourceExW ? origFindResourceExW(mod, type, name, lang) : nullptr;
        WORD id = 0;
        if (realRes && IsFolderLayoutId(name, type, id) && IsShell32Module(mod) && IsOptionEnabled())
        {
            return BuildOrGetOverride(mod, id, realRes);
        }
        return realRes;
    }

    static HGLOBAL WINAPI LoadResourceHook(HMODULE mod, HRSRC res)
    {
        if (FindOverride(res)) return reinterpret_cast<HGLOBAL>(res);
        return origLoadResource ? origLoadResource(mod, res) : nullptr;
    }

    static LPVOID WINAPI LockResourceHook(HGLOBAL resData)
    {
        if (OverrideEntry *entry = FindOverride(resData))
            return const_cast<char *>(entry->xml.data());
        return origLockResource ? origLockResource(resData) : nullptr;
    }

    static DWORD WINAPI SizeofResourceHook(HMODULE mod, HRSRC res)
    {
        if (OverrideEntry *entry = FindOverride(res))
            return static_cast<DWORD>(entry->xml.size());
        return origSizeofResource ? origSizeofResource(mod, res) : 0;
    }

    static bool WriteIatSlot(void **slot, void *replacement, void *expected)
    {
        DWORD oldProtect = 0;
        if (!VirtualProtect(slot, sizeof(void *), PAGE_READWRITE, &oldProtect)) return false;
        void *prev = InterlockedCompareExchangePointer(slot, replacement, expected);
        DWORD unused = 0;
        VirtualProtect(slot, sizeof(void *), oldProtect, &unused);
        return prev == expected;
    }

    static bool IsLibraryLoaderDll(const char *dllName)
    {
        return dllName &&
               (_stricmp(dllName, "KERNEL32.dll") == 0 ||
                _strnicmp(dllName, "api-ms-win-core-libraryloader-", 30) == 0);
    }

    static void PatchFunctionSlot(void **slot, void *hookPtr, void **origStorage)
    {
        if (slotCount >= MaxSlots) return;
        for (size_t i = 0; i < slotCount; ++i)
            if (slots[i].slot == slot) return;
        void *current = *slot;
        if (current == hookPtr) return;
        if (*origStorage == nullptr) *origStorage = current;
        if (WriteIatSlot(slot, hookPtr, current))
            slots[slotCount++] = PatchedSlot{slot, current, hookPtr};
    }

    static void PatchModule(HMODULE mod)
    {
        if (!mod || slotCount >= MaxSlots) return;
        const auto base = reinterpret_cast<const uint8_t *>(mod);
        const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
        const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return;
        const auto &dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        if (!dir.VirtualAddress || !dir.Size) return;
        const auto *desc = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR *>(base + dir.VirtualAddress);
        for (; desc->Name; ++desc)
        {
            const char *dllName = reinterpret_cast<const char *>(base + desc->Name);
            if (!IsLibraryLoaderDll(dllName)) continue;
            const ULONG_PTR origRva = desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk;
            const auto *origThunk = reinterpret_cast<const IMAGE_THUNK_DATA *>(base + origRva);
            auto *iatThunk = reinterpret_cast<IMAGE_THUNK_DATA *>(const_cast<uint8_t *>(base) + desc->FirstThunk);
            for (; origThunk->u1.AddressOfData; ++origThunk, ++iatThunk)
            {
                if (IMAGE_SNAP_BY_ORDINAL(origThunk->u1.Ordinal)) continue;
                const auto *byName = reinterpret_cast<const IMAGE_IMPORT_BY_NAME *>(base + origThunk->u1.AddressOfData);
                const char *fn = reinterpret_cast<const char *>(byName->Name);
                void **slot = reinterpret_cast<void **>(&iatThunk->u1.Function);
                if (std::strcmp(fn, "FindResourceW") == 0)
                    PatchFunctionSlot(slot, reinterpret_cast<void *>(&FindResourceWHook), reinterpret_cast<void **>(&origFindResourceW));
                else if (std::strcmp(fn, "FindResourceExW") == 0)
                    PatchFunctionSlot(slot, reinterpret_cast<void *>(&FindResourceExWHook), reinterpret_cast<void **>(&origFindResourceExW));
                else if (std::strcmp(fn, "LoadResource") == 0)
                    PatchFunctionSlot(slot, reinterpret_cast<void *>(&LoadResourceHook), reinterpret_cast<void **>(&origLoadResource));
                else if (std::strcmp(fn, "LockResource") == 0)
                    PatchFunctionSlot(slot, reinterpret_cast<void *>(&LockResourceHook), reinterpret_cast<void **>(&origLockResource));
                else if (std::strcmp(fn, "SizeofResource") == 0)
                    PatchFunctionSlot(slot, reinterpret_cast<void *>(&SizeofResourceHook), reinterpret_cast<void **>(&origSizeofResource));
            }
        }
    }

    static void EnsureInstalled()
    {
        Initialize();
        EnterCriticalSection(&lock);
        HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
        if (k32)
        {
            if (!origFindResourceW) origFindResourceW = reinterpret_cast<FindResourceWFn>(GetProcAddress(k32, "FindResourceW"));
            if (!origFindResourceExW) origFindResourceExW = reinterpret_cast<FindResourceExWFn>(GetProcAddress(k32, "FindResourceExW"));
            if (!origLoadResource) origLoadResource = reinterpret_cast<LoadResourceFn>(GetProcAddress(k32, "LoadResource"));
            if (!origLockResource) origLockResource = reinterpret_cast<LockResourceFn>(GetProcAddress(k32, "LockResource"));
            if (!origSizeofResource) origSizeofResource = reinterpret_cast<SizeofResourceFn>(GetProcAddress(k32, "SizeofResource"));
        }
        PatchModule(GetModuleHandleW(L"DUI70.dll"));
        PatchModule(GetModuleHandleW(L"shell32.dll"));
        LeaveCriticalSection(&lock);
    }

    static void Shutdown()
    {
        if (!lockReady) return;
        EnterCriticalSection(&lock);
        for (size_t i = 0; i < slotCount; ++i)
        {
            if (slots[i].slot && slots[i].original && slots[i].replacement)
                WriteIatSlot(slots[i].slot, slots[i].original, slots[i].replacement);
        }
        slotCount = 0;
        for (size_t i = 0; i < entryCount; ++i)
        {
            entries[i].magic = 0;
            entries[i].module = nullptr;
            entries[i].resId = 0;
            entries[i].xml.clear();
        }
        entryCount = 0;
        LeaveCriticalSection(&lock);
        DeleteCriticalSection(&lock);
        lockReady = false;
    }
};
} // namespace TharaNav
