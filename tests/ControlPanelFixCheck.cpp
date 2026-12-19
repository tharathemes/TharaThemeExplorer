#include <cassert>
#include <cstdio>
#include <windows.h>
#include "ControlPanelFix.h"

int main()
{
    using namespace TharaNav;

    // Resource 633 (left nav pane) and 635 (header banner) bitmaps from shell32.dll / shell32.dll.mun
    // are replaced when sync is on, high contrast is off, and COLOR_WINDOW differs from #FFFFFF
    // (supporting both dark and tinted light custom themes).
    const LPCWSTR res635 = MAKEINTRESOURCEW(635);
    const LPCWSTR res633 = MAKEINTRESOURCEW(633);
    const LPCWSTR res650 = MAKEINTRESOURCEW(650);

    assert(ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\System32\\shell32.dll", res635, IMAGE_BITMAP,
                                                  RGB(40, 40, 40), false, true));
    assert(ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\System32\\shell32.dll", res633, IMAGE_BITMAP,
                                                  RGB(40, 40, 40), false, true));
    assert(ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\System32\\shell32.dll", res635, IMAGE_BITMAP,
                                                  RGB(251, 241, 199), false, true));
    assert(ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\SystemResources\\shell32.dll.mun", res635, IMAGE_BITMAP,
                                                  RGB(40, 40, 40), false, true));
    assert(ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\SystemResources\\shell32.dll.mun", res633, IMAGE_BITMAP,
                                                  RGB(251, 241, 199), false, true));
    assert(!ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\System32\\shell32.dll", res635, IMAGE_BITMAP,
                                                   RGB(255, 255, 255), false, true));
    assert(!ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\System32\\shell32.dll", res635, IMAGE_BITMAP,
                                                   RGB(40, 40, 40), true, true));
    assert(!ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\System32\\shell32.dll", res635, IMAGE_BITMAP,
                                                   RGB(40, 40, 40), false, false));
    assert(!ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\System32\\shell32.dll", res650, IMAGE_BITMAP,
                                                   RGB(40, 40, 40), false, true));
    assert(!ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\System32\\shell32.dll", res635, IMAGE_ICON,
                                                   RGB(40, 40, 40), false, true));
    assert(!ControlPanelFix::ShouldReplaceResource(L"C:\\Windows\\System32\\imageres.dll", res635, IMAGE_BITMAP,
                                                   RGB(40, 40, 40), false, true));

    void *bits = nullptr;
    HBITMAP bmp = ControlPanelFix::CreateSolidDIBSection(64, 60, RGB(40, 40, 40), &bits);
    assert(bmp != nullptr && bits != nullptr);
    BITMAP info{};
    assert(GetObjectW(bmp, sizeof(info), &info) == sizeof(info));
    assert(info.bmWidth == 64 && info.bmHeight == 60);
    const uint32_t *px = static_cast<const uint32_t *>(bits);
    assert(px[0] == 0xFF282828u);
    assert(px[64 * 60 - 1] == 0xFF282828u);
    DeleteObject(bmp);

    puts("PASS ControlPanelFix replaces shell32 #635 only for dark synced themes and produces solid DIB pixels");
    return 0;
}
