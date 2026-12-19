#pragma once
#include <windows.h>
#include <uxtheme.h>
#include <cstdint>
#include <cstring>
#include <cwchar>

namespace TharaNav
{
// Replaces shell32.dll's hardcoded white banner bitmaps (#633 for ControlPanelNavPane,
// #635 for HomePageHeader in UIFILE 23/24) with the active custom theme's
// COLOR_WINDOW background (dark or tinted light) when custom theme color sync is enabled.
struct ControlPanelFix
{
    using LoadImageWFn = HANDLE(WINAPI *)(HINSTANCE, LPCWSTR, UINT, int, int, UINT);

    struct PatchedSlot
    {
        void **slot;
        void *original;
    };

    static inline CRITICAL_SECTION lock{};
    static inline bool lockReady = false;
    static inline LoadImageWFn origLoadImageW = nullptr;
    static inline PatchedSlot slots[4]{};
    static inline size_t slotCount = 0;
    static inline HMODULE cachedShell32 = nullptr;
    static inline HMODULE cachedShell32Mun = nullptr;
    static inline HBITMAP sharedBanner = nullptr;
    static inline COLORREF sharedBannerColor = CLR_INVALID;
    static inline int sharedBannerW = 0;
    static inline int sharedBannerH = 0;

    static void Initialize()
    {
        if (!lockReady)
        {
            InitializeCriticalSectionAndSpinCount(&lock, 400);
            lockReady = true;
        }
    }

    static bool IsCustomWindowColor(COLORREF c)
    {
        return (c & 0x00FFFFFFu) != 0x00FFFFFFu;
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

    static bool IsSyncEnabled()
    {
        DWORD val{}, size = sizeof(val);
        if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\TharaThemeExplorer", L"SyncThemeColors", RRF_RT_REG_DWORD,
                         nullptr, &val, &size) == ERROR_SUCCESS &&
            val == 1u)
            return true;
        val = 0; size = sizeof(val);
        return RegGetValueW(HKEY_CURRENT_USER, L"Software\\TharaThemeExplorer", L"ExtendedThemeSync", RRF_RT_REG_DWORD,
                            nullptr, &val, &size) == ERROR_SUCCESS &&
               val == 1u;
    }

    static bool IsHighContrastOn()
    {
        HIGHCONTRASTW hc{};
        hc.cbSize = sizeof(hc);
        return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
    }

    static bool QueryCustomThemeWindowColor(COLORREF &outColor)
    {
        if (!IsThemeActive() || IsHighContrastOn()) return false;
        HTHEME theme = OpenThemeData(nullptr, L"Globals");
        if (!theme) return false;
        COLORREF winColor = GetThemeSysColor(theme, COLOR_WINDOW);
        CloseThemeData(theme);
        if (!IsCustomWindowColor(winColor)) return false;
        outColor = winColor;
        return true;
    }

    static bool IsBannerBitmapId(LPCWSTR name, UINT type, ULONG_PTR &outId)
    {
        if (type != IMAGE_BITMAP || !IS_INTRESOURCE(name)) return false;
        const ULONG_PTR id = reinterpret_cast<ULONG_PTR>(name);
        if (id != 633u && id != 635u) return false;
        outId = id;
        return true;
    }

    static bool ShouldReplaceResource(const wchar_t *modulePath, LPCWSTR name, UINT type, COLORREF themeWindowColor,
                                      bool highContrast, bool syncEnabled)
    {
        ULONG_PTR id = 0;
        if (!syncEnabled || highContrast || !IsCustomWindowColor(themeWindowColor)) return false;
        if (!IsBannerBitmapId(name, type, id)) return false;
        return EndsWithInsensitive(modulePath, L"\\shell32.dll") ||
               EndsWithInsensitive(modulePath, L"\\shell32.dll.mun");
    }

    static bool IsShell32Module(HINSTANCE inst)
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

    static HBITMAP CreateSolidDIBSection(int width, int height, COLORREF color, void **outBits = nullptr)
    {
        const int w = width > 0 ? width : 64;
        const int h = height > 0 ? height : 60;
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void *bits = nullptr;
        HBITMAP bmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!bmp || !bits)
        {
            if (bmp) DeleteObject(bmp);
            return nullptr;
        }
        const uint32_t bgra = 0xFF000000u | (static_cast<uint32_t>(GetRValue(color)) << 16) |
                              (static_cast<uint32_t>(GetGValue(color)) << 8) | static_cast<uint32_t>(GetBValue(color));
        uint32_t *px = static_cast<uint32_t *>(bits);
        const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
        for (size_t i = 0; i < total; ++i) px[i] = bgra;
        if (outBits) *outBits = bits;
        return bmp;
    }

    static HANDLE WINAPI LoadImageWHook(HINSTANCE inst, LPCWSTR name, UINT type, int cx, int cy, UINT fuLoad)
    {
        ULONG_PTR resId = 0;
        if (IsBannerBitmapId(name, type, resId) && IsSyncEnabled() && IsShell32Module(inst))
        {
            COLORREF bgColor = 0;
            if (QueryCustomThemeWindowColor(bgColor))
            {
                const int defW = (resId == 633u) ? 1 : 64;
                const int defH = (resId == 633u) ? 1 : 60;
                const int w = cx > 0 ? cx : defW;
                const int h = cy > 0 ? cy : defH;
                if (fuLoad & LR_SHARED)
                {
                    if (lockReady) EnterCriticalSection(&lock);
                    if (!sharedBanner || sharedBannerColor != bgColor || sharedBannerW != w || sharedBannerH != h)
                    {
                        HBITMAP next = CreateSolidDIBSection(w, h, bgColor);
                        if (next)
                        {
                            if (sharedBanner) DeleteObject(sharedBanner);
                            sharedBanner = next;
                            sharedBannerColor = bgColor;
                            sharedBannerW = w;
                            sharedBannerH = h;
                        }
                    }
                    HBITMAP ret = sharedBanner;
                    if (lockReady) LeaveCriticalSection(&lock);
                    if (ret) return ret;
                }
                else
                {
                    HBITMAP bmp = CreateSolidDIBSection(w, h, bgColor);
                    if (bmp) return bmp;
                }
            }
        }
        return origLoadImageW ? origLoadImageW(inst, name, type, cx, cy, fuLoad) : nullptr;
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

    static void PatchModule(HMODULE mod)
    {
        if (!mod || slotCount >= sizeof(slots) / sizeof(slots[0])) return;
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
            if (_stricmp(dllName, "USER32.dll") != 0) continue;
            const ULONG_PTR origRva = desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk;
            const auto *origThunk = reinterpret_cast<const IMAGE_THUNK_DATA *>(base + origRva);
            auto *iatThunk = reinterpret_cast<IMAGE_THUNK_DATA *>(const_cast<uint8_t *>(base) + desc->FirstThunk);
            for (; origThunk->u1.AddressOfData; ++origThunk, ++iatThunk)
            {
                if (IMAGE_SNAP_BY_ORDINAL(origThunk->u1.Ordinal)) continue;
                const auto *byName =
                    reinterpret_cast<const IMAGE_IMPORT_BY_NAME *>(base + origThunk->u1.AddressOfData);
                if (std::strcmp(reinterpret_cast<const char *>(byName->Name), "LoadImageW") != 0) continue;
                void **slot = reinterpret_cast<void **>(&iatThunk->u1.Function);
                void *hookPtr = reinterpret_cast<void *>(&LoadImageWHook);
                for (size_t i = 0; i < slotCount; ++i)
                {
                    if (slots[i].slot == slot) return;
                }
                void *current = *slot;
                if (current == hookPtr) return;
                if (!origLoadImageW) origLoadImageW = reinterpret_cast<LoadImageWFn>(current);
                if (WriteIatSlot(slot, hookPtr, current))
                {
                    slots[slotCount++] = PatchedSlot{slot, current};
                }
                return;
            }
        }
    }

    static void EnsureInstalled()
    {
        Initialize();
        EnterCriticalSection(&lock);
        if (!origLoadImageW)
        {
            HMODULE user32 = GetModuleHandleW(L"user32.dll");
            if (user32) origLoadImageW = reinterpret_cast<LoadImageWFn>(GetProcAddress(user32, "LoadImageW"));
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
            if (slots[i].slot && slots[i].original)
            {
                WriteIatSlot(slots[i].slot, slots[i].original, reinterpret_cast<void *>(&LoadImageWHook));
            }
        }
        slotCount = 0;
        if (sharedBanner)
        {
            DeleteObject(sharedBanner);
            sharedBanner = nullptr;
            sharedBannerColor = CLR_INVALID;
        }
        LeaveCriticalSection(&lock);
        DeleteCriticalSection(&lock);
        lockReady = false;
    }
};
} // namespace TharaNav
