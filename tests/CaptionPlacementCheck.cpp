#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <vector>

#define THARA_CAPTION_TEST
#define CALLBACK
#define TRUE 1
#define FALSE 0
using BOOL = int; using LONG = int; using DWORD = unsigned; using UINT = unsigned;
using LPARAM = intptr_t; using HANDLE = void *; using HRESULT = int;
struct RECT { LONG left{}, top{}, right{}, bottom{}; };
struct Window;
using HWND = Window *;
struct Window {
    bool alive = true, visible = true, minimized = false, left = false;
    bool reportStaleBounds = false, failSet = false, invalidBounds = false, rtlStyle = false;
    int trueCalls = 0, falseCalls = 0, refreshes = 0, boundsQueries = 0;
    RECT rect{100, 100, 1100, 800};
    const wchar_t *name = L"CabinetWClass";
    HANDLE owner{};
    std::vector<HWND> children;
};
constexpr int DWMWA_CAPTION_BUTTON_BOUNDS = 5, DWMWA_NONCLIENT_RTL_LAYOUT = 6;
constexpr int GWL_EXSTYLE = -20, WS_EX_LAYOUTRTL = 0x400000;
constexpr int SWP_FRAMECHANGED = 1, SWP_NOACTIVATE = 2, SWP_NOMOVE = 4, SWP_NOSIZE = 8, SWP_NOZORDER = 16;
#define FAILED(x) ((x) < 0)
BOOL IsWindow(HWND h) { return h && h->alive; }
BOOL IsWindowVisible(HWND h) { return h && h->visible; }
BOOL IsIconic(HWND h) { return h->minimized; }
int GetClassNameW(HWND h, wchar_t *s, int n) { std::wcsncpy(s, h->name, n); s[n - 1] = 0; return static_cast<int>(std::wcslen(s)); }
int lstrcmpW(const wchar_t *a, const wchar_t *b) { return std::wcscmp(a, b); }
BOOL GetWindowRect(HWND h, RECT *r) { if (!IsWindow(h)) return FALSE; *r = h->rect; return TRUE; }
LONG GetWindowLongPtrW(HWND h, int) { return h->rtlStyle ? WS_EX_LAYOUTRTL : 0; }
HANDLE GetPropW(HWND h, const wchar_t *) { return h->owner; }
BOOL SetPropW(HWND h, const wchar_t *, HANDLE owner) { h->owner = owner; return TRUE; }
HANDLE RemovePropW(HWND h, const wchar_t *) { HANDLE p = h->owner; h->owner = nullptr; return p; }
BOOL SetWindowPos(HWND h, HWND, int, int, int, int, UINT) { ++h->refreshes; return TRUE; }
HRESULT DwmGetWindowAttribute(HWND h, int, void *p, int) {
    ++h->boundsQueries;
    bool reportedLeft = h->left && !h->reportStaleBounds;
    *static_cast<RECT *>(p) = h->invalidBounds ? RECT{} : reportedLeft ? RECT{0, 0, 135, 30} : RECT{865, 0, 1000, 30};
    return 0;
}
HRESULT DwmSetWindowAttribute(HWND h, int, const void *p, int) {
    bool left = *static_cast<const BOOL *>(p) != FALSE;
    if (left) ++h->trueCalls; else ++h->falseCalls;
    if (h->failSet) return -1;
    h->left = left;
    return 0;
}
BOOL IntersectRect(RECT *out, const RECT *a, const RECT *b) {
    *out = {std::max(a->left, b->left), std::max(a->top, b->top),
            std::min(a->right, b->right), std::min(a->bottom, b->bottom)};
    return out->left < out->right && out->top < out->bottom;
}
using EnumProc = BOOL (*)(HWND, LPARAM);
BOOL EnumChildWindows(HWND h, EnumProc cb, LPARAM p) {
    for (HWND child : h->children) if (!cb(child, p)) return FALSE;
    return TRUE;
}
#include "CaptionPlacement.h"

int main() {
    using TharaNav::CaptionPlacement;
    {
        Window h; CaptionPlacement c;
        h.visible = false;
        assert(!c.Update(&h, true) && h.trueCalls == 0);
        h.visible = true;
        assert(c.Update(&h, true) && h.trueCalls == 1 && h.left && h.owner == &c);
        for (int i = 0; i < 100; ++i) assert(c.Update(&h, true));
        assert(h.trueCalls == 1 && h.falseCalls == 0 && h.boundsQueries == 1);
        h.visible = false; h.minimized = true;
        assert(c.Update(&h, true) && h.falseCalls == 0);
        assert(c.Update(&h, false) && !h.left && h.falseCalls == 1 && !h.owner);
        assert(c.Restore() && h.falseCalls == 1);
        h.visible = true; h.minimized = false;
        assert(c.Update(&h, true) && h.trueCalls == 2 && h.left);
        assert(c.Restore() && h.falseCalls == 2 && !h.left);
    }
    {
        // Regression: DWM can paint working left-side controls while a
        // geometry query still describes the original right-side position.
        Window h; h.reportStaleBounds = true; CaptionPlacement c;
        assert(c.Update(&h, true) && h.left);
        for (int i = 0; i < 100; ++i) assert(c.Update(&h, true));
        assert(h.left && h.boundsQueries == 1 && h.falseCalls == 0 && h.owner == &c);
        assert(c.Update(&h, false) && !h.left && h.falseCalls == 1);
    }
    {
        Window h; h.left = true; CaptionPlacement c;
        assert(c.Update(&h, true));
        assert(c.Restore() && h.left && h.trueCalls == 0 && h.falseCalls == 0);
    }
    {
        Window h, child; CaptionPlacement c;
        child.name = L"Microsoft.UI.Content.DesktopChildSiteBridge";
        child.rect = {100, 100, 400, 145}; h.children.push_back(&child);
        assert(!c.Update(&h, true) && h.trueCalls == 0 && !h.owner);
        child.visible = false;
        assert(c.Update(&h, true) && h.trueCalls == 1 && h.left);
        assert(c.Restore() && !h.left);
    }
    {
        Window h; h.failSet = true; CaptionPlacement c;
        assert(!c.Update(&h, true) && !h.owner && h.trueCalls == 1);
        assert(!c.Update(&h, true) && h.trueCalls == 1);
    }
    {
        Window h; CaptionPlacement c;
        h.invalidBounds = true; assert(!c.Update(&h, true) && h.trueCalls == 0);
        h.invalidBounds = false; h.minimized = true; assert(!c.Update(&h, true) && h.trueCalls == 0);
        h.minimized = false; h.rtlStyle = true; assert(!c.Update(&h, true) && h.trueCalls == 0);
    }
    {
        Window h; int other; h.owner = &other; CaptionPlacement c;
        assert(!c.Update(&h, true) && h.owner == &other && h.trueCalls == 0);
        assert(c.Restore() && h.owner == &other);
    }
    {
        Window h; CaptionPlacement c;
        assert(c.Update(&h, true));
        h.failSet = true; assert(!c.Update(&h, false) && h.owner == &c && h.left);
        h.failSet = false; assert(c.Update(&h, false) && !h.owner && !h.left);
    }
    {
        Window h; CaptionPlacement c;
        assert(c.Update(&h, true));
        int other; h.owner = &other;
        assert(!c.Update(&h, true));
        assert(c.Restore() && h.owner == &other && h.falseCalls == 0);
    }
    std::puts("PASS caption placement remains applied across updates and restores only on request");
}
