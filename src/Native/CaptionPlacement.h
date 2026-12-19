#pragma once
#ifndef THARA_CAPTION_TEST
#include <windows.h>
#include <dwmapi.h>
#endif

namespace TharaNav
{
// This is deliberately limited to the non-client area of an Explorer frame.
// Changing WS_EX_LAYOUTRTL would also mirror Explorer's content.
struct CaptionPlacement
{
    HWND frame{};
    bool owned = false, failed = false;
    static constexpr wchar_t ownerProp[] = L"TharaThemeExplorer.CaptionPlacement.Owner.1";

    static void Recalculate(HWND h)
    {
        SetWindowPos(h, nullptr, 0, 0, 0, 0,
                     SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
    }

    bool Restore()
    {
        HWND h = frame;
        if (owned && IsWindow(h) && GetPropW(h, ownerProp) == this)
        {
            BOOL rtl = FALSE;
            if (FAILED(DwmSetWindowAttribute(h, DWMWA_NONCLIENT_RTL_LAYOUT, &rtl, sizeof(rtl)))) return false;
            Recalculate(h);
            if (IsWindow(h) && GetPropW(h, ownerProp) == this) RemovePropW(h, ownerProp);
        }
        frame = nullptr;
        owned = false;
        failed = false;
        return true;
    }

    void Abandon()
    {
        // A teardown cannot retain a pointer to a controller being destroyed.
        if (IsWindow(frame) && GetPropW(frame, ownerProp) == this) RemovePropW(frame, ownerProp);
        frame = nullptr;
        owned = false;
    }

    static bool Bounds(HWND h, RECT &window, RECT &buttons)
    {
        if (!GetWindowRect(h, &window) ||
            FAILED(DwmGetWindowAttribute(h, DWMWA_CAPTION_BUTTON_BOUNDS, &buttons, sizeof(buttons)))) return false;
        LONG w = window.right - window.left, height = window.bottom - window.top;
        return w > 0 && height > 0 && buttons.left >= 0 && buttons.top >= 0 &&
               buttons.right > buttons.left && buttons.bottom > buttons.top &&
               buttons.right <= w && buttons.bottom <= height;
    }

    static bool IsLeft(const RECT &window, const RECT &buttons)
    {
        return buttons.left + buttons.right < window.right - window.left;
    }

    struct Intersection { RECT rect; bool found = false; };
    static BOOL CALLBACK FindOverlappingHost(HWND h, LPARAM value)
    {
        auto item = reinterpret_cast<Intersection *>(value);
        if (!IsWindowVisible(h)) return TRUE;
        wchar_t name[100]{};
        if (!GetClassNameW(h, name, 100)) return TRUE;
        // Modern Explorer can put the tab island over the system caption
        // buttons. Leave that layout untouched unless it already reserves
        // space for the controls; otherwise they may become unclickable.
        if (lstrcmpW(name, L"Microsoft.UI.Content.DesktopChildSiteBridge") &&
            lstrcmpW(name, L"Windows.UI.Composition.DesktopWindowContentBridge") &&
            lstrcmpW(name, L"XamlExplorerHostIslandWindow_WASDK")) return TRUE;
        RECT r{}, overlap{};
        if (GetWindowRect(h, &r) && IntersectRect(&overlap, &r, &item->rect))
        {
            item->found = true;
            return FALSE;
        }
        return TRUE;
    }

    static bool HostOverlaps(HWND h, const RECT &window, const RECT &buttons)
    {
        Intersection item{};
        item.rect = {window.left + buttons.left, window.top + buttons.top,
                     window.left + buttons.right, window.top + buttons.bottom};
        EnumChildWindows(h, FindOverlappingHost, reinterpret_cast<LPARAM>(&item));
        return item.found;
    }

    bool Update(HWND h, bool enabled)
    {
        if (!enabled) return Restore();
        if (frame && frame != h && !Restore()) return false;
        frame = h;
        if (!IsWindow(h) || failed) return false;
        if (owned)
        {
            if (GetPropW(h, ownerProp) != this) { owned = false; failed = true; return false; }
            // Explorer and custom themes do not necessarily report caption
            // rectangles or hit-test results in the same coordinates as DWM's
            // mirrored drawing. A working layout must not be undone merely
            // because those checks disagree. Retain it until disabled.
            return true;
        }
        // DWM says caption bounds are undefined while hidden or minimized.
        if (!IsWindowVisible(h) || IsIconic(h)) return false;

        RECT window{}, buttons{};
        bool valid = Bounds(h, window, buttons);
        if (!valid) return false;
        if (IsLeft(window, buttons)) return true;
        if (GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_LAYOUTRTL) { failed = true; return false; }

        // Reject a tab island before changing the frame so controls cannot be
        // placed underneath an interactive Explorer title bar.
        RECT expected = buttons;
        LONG width = window.right - window.left;
        expected.left = width - buttons.right;
        expected.right = width - buttons.left;
        if (HostOverlaps(h, window, expected)) return false;
        HANDLE owner = GetPropW(h, ownerProp);
        if (owner || !SetPropW(h, ownerProp, this)) { failed = true; return false; }
        BOOL rtl = TRUE;
        if (FAILED(DwmSetWindowAttribute(h, DWMWA_NONCLIENT_RTL_LAYOUT, &rtl, sizeof(rtl))))
        {
            RemovePropW(h, ownerProp);
            failed = true;
            return false;
        }
        owned = true;
        Recalculate(h);
        return true;
    }
};
} // namespace TharaNav
