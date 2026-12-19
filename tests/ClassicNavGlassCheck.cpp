#include <cassert>
#include <cstdint>
#include <cstdio>
#include <windows.h>
#include <commctrl.h>
#include "NavCommon.h"
#include "ClassicNavGlass.h"

namespace TharaNav
{
LONG locks = 0;

bool IsClass(HWND hwnd, const wchar_t *expected)
{
    if (!hwnd || !expected) return false;
    wchar_t cls[128]{};
    int len = GetClassNameW(hwnd, cls, 128);
    return len > 0 && CompareStringOrdinal(cls, len, expected, -1, TRUE) == CSTR_EQUAL;
}

static ATOM RegisterDummyClass(const wchar_t *name)
{
    WNDCLASSW wc{};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = name;
    return RegisterClassW(&wc);
}
} // namespace TharaNav

int main()
{
    using namespace TharaNav;

    MARGINS m{};
    assert(!ClassicNavGlass::ComputeGlassMargins(0, m));
    assert(!ClassicNavGlass::ComputeGlassMargins(-18, m));

    assert(ClassicNavGlass::ComputeGlassMargins(54, m));
    assert(m.cxLeftWidth == 0 && m.cxRightWidth == 0 && m.cyTopHeight == 54 && m.cyBottomHeight == 0);

    assert(ClassicNavGlass::ComputeGlassMargins(82, m));
    assert(m.cxLeftWidth == 0 && m.cxRightWidth == 0 && m.cyTopHeight == 82 && m.cyBottomHeight == 0);

    assert(ClassicNavGlass::DesiredBackdropType(true, true, false) == ClassicNavGlass::backdropMica);
    assert(ClassicNavGlass::DesiredBackdropType(true, true, true) == ClassicNavGlass::backdropAuto);
    assert(ClassicNavGlass::DesiredBackdropType(true, false, false) == ClassicNavGlass::backdropAuto);
    assert(ClassicNavGlass::DesiredBackdropType(false, true, false) == ClassicNavGlass::backdropAuto);

    RegisterDummyClass(L"CabinetWClass");
    RegisterDummyClass(L"WorkerW");
    RegisterDummyClass(L"Address Band Root");
    RegisterDummyClass(L"UniversalSearchBand");
    RegisterDummyClass(L"SeparatorBand");
    RegisterDummyClass(L"TravelBand");
    RegisterDummyClass(L"UpBand");
    RegisterDummyClass(L"msctls_progress32");

    HWND frame = CreateWindowExW(0, L"CabinetWClass", L"", WS_OVERLAPPEDWINDOW | WS_VISIBLE, -3000, -3000, 600, 400, nullptr, nullptr, nullptr, nullptr);
    HWND worker = CreateWindowExW(0, L"WorkerW", L"", WS_CHILD | WS_VISIBLE, 0, 0, 600, 50, frame, nullptr, nullptr, nullptr);
    HWND rebar = CreateWindowExW(0, REBARCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | CCS_NORESIZE | CCS_NOPARENTALIGN, 0, 0, 600, 50, worker, nullptr, nullptr, nullptr);
    HWND addr = CreateWindowExW(0, L"Address Band Root", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 10, 0, 300, 50, rebar, nullptr, nullptr, nullptr);
    HWND pill = CreateWindowExW(0, L"msctls_progress32", L"", WS_CHILD | WS_VISIBLE, 4, 10, 290, 28, addr, nullptr, nullptr, nullptr);
    HWND sep = CreateWindowExW(0, L"SeparatorBand", L"", WS_CHILD | WS_VISIBLE, 312, 24, 6, 1, rebar, nullptr, nullptr, nullptr);
    HWND tb = CreateWindowExW(0, TOOLBARCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE, 320, 10, 80, 30, rebar, nullptr, nullptr, nullptr);
    assert(frame && worker && rebar && addr && pill && sep && tb);

    assert(ClassicNavGlass::IsGlassContainerBand(addr));
    assert(ClassicNavGlass::IsGlassContainerBand(sep));
    assert(!ClassicNavGlass::IsGlassContainerBand(pill));
    assert(!ClassicNavGlass::IsGlassContainerBand(tb));
    assert(ClassicNavGlass::IsGlassToolbarBand(tb));
    assert(!ClassicNavGlass::IsGlassToolbarBand(pill));

    ClassicNavGlass glass;
    assert(glass.Update(frame, rebar, true));
    assert(glass.active && glass.frameSubclassed && glass.workerSubclassed && glass.rebarSubclassed);
    assert(glass.childCount == 3); // addr, sep, tb (inner pill must not be cleared)

    // Verify WM_PRINTCLIENT fills black transparent pixel on both rebar and container/toolbar bands.
    HDC mem = CreateCompatibleDC(nullptr);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = 16;
    bi.bmiHeader.biHeight = -16;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = nullptr;
    HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    assert(mem && bmp && bits);
    HGDIOBJ prev = SelectObject(mem, bmp);

    auto *px = static_cast<uint32_t *>(bits);
    px[0] = 0xFF2D353Bu;
    assert(SendMessageW(rebar, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(mem), PRF_CLIENT) == 1);
    assert(px[0] == 0x00000000u);

    px[0] = 0xFF2D353Bu;
    assert(SendMessageW(addr, WM_ERASEBKGND, reinterpret_cast<WPARAM>(mem), 0) == 1);
    assert(px[0] == 0x00000000u);

    px[0] = 0xFF2C343Au;
    assert(SendMessageW(sep, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(mem), PRF_CLIENT) == 1);
    assert(px[0] == 0x00000000u);

    px[0] = 0xFF2D353Bu;
    assert(SendMessageW(tb, WM_ERASEBKGND, reinterpret_cast<WPARAM>(mem), 0) == 1);
    assert(px[0] == 0x00000000u);

    SelectObject(mem, prev);
    DeleteObject(bmp);
    DeleteDC(mem);

    glass.Restore();
    assert(!glass.active && glass.childCount == 0);
    DestroyWindow(frame);
    assert(locks == 0);

    puts("PASS ClassicNavGlass clears rebar/child WM_PRINTCLIENT, SeparatorBand, and restores cleanly");
    return 0;
}
