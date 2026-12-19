#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <memory>
#include <string>
#include <vector>
#include "ToolbarPalette.h"

#define CALLBACK
#define WINAPI
#define FALSE 0
#define TRUE 1
#define TOOLBARCLASSNAMEW L"ToolbarWindow32"
using BYTE = uint8_t;
using LONG = long;
using BOOL = int;
using UINT = unsigned;
using DWORD = unsigned;
using COLORREF = unsigned;
using ULONGLONG = uint64_t;
using UINT_PTR = uintptr_t;
using DWORD_PTR = uintptr_t;
using WPARAM = uintptr_t;
using LPARAM = intptr_t;
using LRESULT = intptr_t;
using HMODULE = void*;
using HDC = void*;
using HBRUSH = void*;

struct Window;
using HWND = Window*;
using Subclass = LRESULT(*)(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
struct POINT { LONG x{}, y{}; };
struct RECT { LONG left{}, top{}, right{}, bottom{}; };
struct WINDOWPOS { HWND hwnd{}, hwndInsertAfter{}; int x{}, y{}, cx{}, cy{}; UINT flags{}; };

constexpr HWND HWND_DESKTOP = nullptr;
constexpr UINT SWP_NOSIZE = 1, SWP_NOMOVE = 2, SWP_NOZORDER = 4, SWP_NOACTIVATE = 16;
constexpr UINT WM_NCDESTROY = 0x82, WM_ERASEBKGND = 0x14, WM_PAINT = 0x0f,
               WM_WINDOWPOSCHANGING = 0x46, WM_WINDOWPOSCHANGED = 0x47,
               WM_THEMECHANGED = 0x31a, WM_SYSCOLORCHANGE = 0x15, WM_SETTINGCHANGE = 0x1a, WM_DPICHANGED = 0x2e0;
constexpr UINT RB_GETBANDCOUNT = 0x040C, RB_GETBANDINFOW = 0x041C, RB_SETBANDINFOW = 0x040B, RB_GETBARHEIGHT = 0x041B;
constexpr UINT RBBIM_CHILD = 0x10, RBBIM_CHILDSIZE = 0x20;
constexpr DWORD CLR_INVALID = 0xffffffffu;
constexpr int LOGPIXELSX = 88, COLOR_3DFACE = 15, BLACK_BRUSH = 4;
constexpr UINT GA_ROOT = 2;

struct REBARBANDINFOW {
    UINT cbSize, fMask, fStyle;
    COLORREF clrFore, clrBack;
    wchar_t* lpText;
    UINT cch;
    int iImage;
    HWND hwndChild;
    UINT cxMinChild, cyMinChild, cx;
    HBRUSH hbmBack;
    UINT wID, cyChild, cyMaxChild, cyIntegral;
    UINT cxIdeal;
    LPARAM lParam;
    UINT cxHeader;
};

int MulDiv(int v, int n, int d) { return (v * n + d / 2) / d; }

struct Window {
    std::wstring cls;
    HWND parent{};
    RECT rc{}; // In parent/client coordinates; host top-left is (0,0)
    bool alive = true, visible = true, dirty = false;
    RECT dirtyRect{};
    Subclass subclass{};
    UINT_PTR subclassId{};
    DWORD_PTR data{};
};

struct MockBand {
    HWND child{};
    UINT cyMin{}, cyChild{}, cyMax{};
};

std::vector<std::unique_ptr<Window>> allWindows;
std::vector<MockBand> mockBands;
HWND mockRebarHandle{};
DWORD mockThread = 9, mockPid = 45;
UINT mockDpi = 96;
COLORREF mockSamplePixel = 0x00322b23u;
COLORREF mockSysFace = 0x00f0f0f0u;
int defEraseResult = 0;
struct FilledRect { RECT rc; COLORREF color; };
std::vector<FilledRect> filledRects;
struct BrushObj { COLORREF color; };
static BrushObj stockBlackBrush{0u};

HWND MakeWin(const wchar_t* cls, HWND parent, RECT rc) {
    auto p = std::make_unique<Window>();
    p->cls = cls; p->parent = parent; p->rc = rc;
    HWND h = p.get();
    allWindows.push_back(std::move(p));
    return h;
}
HWND GetParent(HWND h) { return h ? h->parent : nullptr; }
BOOL IsWindow(HWND h) { return h && h->alive; }
BOOL IsWindowVisible(HWND h) { return h && h->alive && h->visible; }
BOOL IsIconic(HWND) { return FALSE; }
HWND GetAncestor(HWND h, UINT) { while (h && h->parent) h = h->parent; return h; }
DWORD GetWindowThreadProcessId(HWND, DWORD* pid) { if (pid) *pid = mockPid; return mockThread; }
DWORD GetCurrentThreadId() { return mockThread; }
DWORD GetCurrentProcessId() { return mockPid; }
ULONGLONG GetTickCount64() { return 5000; }
HMODULE GetModuleHandleW(const wchar_t*) { return nullptr; }
typedef UINT (*GetDpiFn)(HWND);
void* GetProcAddress(HMODULE, const char*) { return reinterpret_cast<void*>(+[](HWND) -> UINT { return mockDpi; }); }
int GetDeviceCaps(HDC, int) { return static_cast<int>(mockDpi); }
HDC GetDC(HWND h) { return h ? reinterpret_cast<HDC>(1) : nullptr; }
int ReleaseDC(HWND, HDC) { return 1; }
COLORREF GetPixel(HDC, int, int) { return mockSamplePixel; }
COLORREF GetSysColor(int) { return mockSysFace; }
HBRUSH GetStockObject(int id) { return id == BLACK_BRUSH ? &stockBlackBrush : nullptr; }
HBRUSH CreateSolidBrush(COLORREF c) { return new BrushObj{c}; }
int DeleteObject(HBRUSH b) { if (b && b != &stockBlackBrush) delete static_cast<BrushObj*>(b); return 1; }
int FillRect(HDC, const RECT* r, HBRUSH b) {
    filledRects.push_back({*r, static_cast<BrushObj*>(b)->color});
    return 1;
}
BOOL InvalidateRect(HWND h, const RECT*, BOOL) { if (h) h->dirty = true; return TRUE; }
BOOL GetUpdateRect(HWND h, RECT* r, BOOL) { if (!h || !h->dirty) return FALSE; *r = h->dirtyRect; return TRUE; }
BOOL IntersectRect(RECT* out, const RECT* a, const RECT* b) {
    out->left = std::max(a->left, b->left); out->top = std::max(a->top, b->top);
    out->right = std::min(a->right, b->right); out->bottom = std::min(a->bottom, b->bottom);
    return out->right > out->left && out->bottom > out->top;
}
BOOL GetClientRect(HWND h, RECT* r) {
    if (!h || !r) return FALSE;
    *r = {0, 0, h->rc.right - h->rc.left, h->rc.bottom - h->rc.top};
    return TRUE;
}
void ScreenOffset(HWND h, POINT& pt) {
    while (h && h->parent) { pt.x += h->rc.left; pt.y += h->rc.top; h = h->parent; }
}
BOOL GetWindowRect(HWND h, RECT* r) {
    if (!h || !r) return FALSE;
    POINT off{};
    ScreenOffset(h->parent, off);
    *r = {h->rc.left + off.x, h->rc.top + off.y, h->rc.right + off.x, h->rc.bottom + off.y};
    return TRUE;
}
int MapWindowPoints(HWND from, HWND to, POINT* pts, UINT count) {
    POINT fo{}, toOff{};
    if (from) ScreenOffset(from, fo);
    if (to) ScreenOffset(to, toOff);
    for (UINT i = 0; i < count; ++i) {
        pts[i].x += fo.x - toOff.x;
        pts[i].y += fo.y - toOff.y;
    }
    return 0;
}
HWND FindWindowExW(HWND parent, HWND after, const wchar_t*, const wchar_t*) {
    bool seen = !after;
    for (auto& p : allWindows) {
        if (p->parent != parent || !p->alive) continue;
        if (!seen) { if (p.get() == after) seen = true; continue; }
        return p.get();
    }
    return nullptr;
}
BOOL SetWindowSubclass(HWND h, Subclass s, UINT_PTR id, DWORD_PTR data) {
    if (!h) return FALSE;
    h->subclass = s; h->subclassId = id; h->data = data; return TRUE;
}
BOOL RemoveWindowSubclass(HWND h, Subclass s, UINT_PTR id) {
    if (h && h->subclass == s && h->subclassId == id) { h->subclass = nullptr; h->data = 0; }
    return TRUE;
}
LRESULT DefSubclassProc(HWND, UINT msg, WPARAM, LPARAM) {
    return msg == WM_ERASEBKGND ? defEraseResult : 0;
}
BOOL SetWindowPos(HWND h, HWND, int x, int y, int cx, int cy, UINT flags) {
    if (!h || !h->alive) return FALSE;
    WINDOWPOS wp{h, nullptr, (flags & SWP_NOMOVE) ? h->rc.left : x, (flags & SWP_NOMOVE) ? h->rc.top : y,
                 (flags & SWP_NOSIZE) ? (h->rc.right - h->rc.left) : cx, (flags & SWP_NOSIZE) ? (h->rc.bottom - h->rc.top) : cy, flags};
    if (h->subclass) h->subclass(h, WM_WINDOWPOSCHANGING, 0, reinterpret_cast<LPARAM>(&wp), h->subclassId, h->data);
    int nx = (wp.flags & SWP_NOMOVE) ? h->rc.left : wp.x;
    int ny = (wp.flags & SWP_NOMOVE) ? h->rc.top : wp.y;
    int nw = (wp.flags & SWP_NOSIZE) ? (h->rc.right - h->rc.left) : wp.cx;
    int nh = (wp.flags & SWP_NOSIZE) ? (h->rc.bottom - h->rc.top) : wp.cy;
    h->rc = {nx, ny, nx + nw, ny + nh};
    if (h->subclass) h->subclass(h, WM_WINDOWPOSCHANGED, 0, reinterpret_cast<LPARAM>(&wp), h->subclassId, h->data);
    return TRUE;
}
LRESULT SendMessageW(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (h != mockRebarHandle) return 0;
    if (msg == RB_GETBANDCOUNT) return static_cast<LRESULT>(mockBands.size());
    if (msg == RB_GETBARHEIGHT) {
        int rowH = 0;
        for (const auto& b : mockBands) rowH = std::max(rowH, static_cast<int>(b.cyMin));
        return rowH;
    }
    if (msg == RB_GETBANDINFOW && l && w < mockBands.size()) {
        auto* info = reinterpret_cast<REBARBANDINFOW*>(l);
        if (info->fMask & RBBIM_CHILD) info->hwndChild = mockBands[w].child;
        if (info->fMask & RBBIM_CHILDSIZE) {
            info->cyMinChild = mockBands[w].cyMin;
            info->cyChild = mockBands[w].cyChild;
            info->cyMaxChild = mockBands[w].cyMax;
        }
        return TRUE;
    }
    if (msg == RB_SETBANDINFOW && l && w < mockBands.size()) {
        auto* info = reinterpret_cast<const REBARBANDINFOW*>(l);
        if (info->fMask & RBBIM_CHILDSIZE) {
            mockBands[w].cyMin = info->cyMinChild;
            mockBands[w].cyChild = info->cyChild;
            mockBands[w].cyMax = info->cyMaxChild;
            int rowH = 0;
            for (const auto& b : mockBands) rowH = std::max(rowH, static_cast<int>(b.cyMin));
            for (const auto& b : mockBands) {
                if (b.child && b.child->alive) {
                    int cw = b.child->rc.right - b.child->rc.left;
                    int ch = static_cast<int>(b.cyChild);
                    int cy = std::max(0, (rowH - ch) / 2);
                    SetWindowPos(b.child, nullptr, b.child->rc.left, cy, cw, ch, SWP_NOZORDER | SWP_NOACTIVATE);
                }
            }
        }
        return TRUE;
    }
    return 0;
}
LONG locks = 0;
LONG InterlockedIncrement(LONG* p) { return ++*p; }
LONG InterlockedDecrement(LONG* p) { return --*p; }
namespace TharaNav {
bool IsClass(HWND h, const wchar_t* expected) { return h && h->cls == expected; }
}

#include "ClassicTallNavImpl.inc"

int main() {
    using namespace TharaNav;
    HWND frame = MakeWin(L"CabinetWClass", nullptr, {0, 0, 1024, 700});
    HWND tab = MakeWin(L"ShellTabWindowClass", frame, {0, 32, 1024, 700});
    HWND worker = MakeWin(L"WorkerW", tab, {0, 0, 1024, 29});
    HWND rebar = MakeWin(L"ReBarWindow32", worker, {0, 0, 1024, 29});
    mockRebarHandle = rebar;
    HWND travel = MakeWin(L"TravelBand", rebar, {0, 0, 72, 29});
    HWND addr = MakeWin(L"Address Band Root", rebar, {74, 2, 700, 26});
    HWND search = MakeWin(L"UniversalSearchBand", rebar, {776, 2, 1020, 26});
    mockBands = {
        {travel, 29, 29, 29},
        {addr, 24, 24, 29},
        {search, 24, 24, 29}
    };
    HWND pane = MakeWin(L"DUIViewWndClassName", tab, {0, 29, 1024, 668});

    ClassicTallNav tall;
    assert(tall.Update(frame, rebar, true));
    assert(tall.workerSubclassed && tall.rebarSubclassed && tall.paneSubclassed);
    assert(tall.extraPx == 12 && tall.centerShift == 6 && tall.bandCount == 3);
    assert(rebar->rc.top == 0 && rebar->rc.bottom == 41);
    assert(worker->rc.top == 0 && worker->rc.bottom == 41);
    assert(pane->rc.top == 41 && pane->rc.bottom == 668);

    // Every band height increased by +12px, while every band child kept its exact original height centered (+6px).
    assert(mockBands[0].cyMin == 41 && mockBands[0].cyChild == 41 && mockBands[0].cyMax == 41);
    assert(mockBands[1].cyMin == 36 && mockBands[1].cyChild == 36 && mockBands[1].cyMax == 41);
    assert(mockBands[2].cyMin == 36 && mockBands[2].cyChild == 36 && mockBands[2].cyMax == 41);
    assert(travel->rc.top == 6 && travel->rc.bottom == 35);
    assert(addr->rc.top == 8 && addr->rc.bottom == 32);
    assert(search->rc.top == 8 && search->rc.bottom == 32);

    // Horizontal resize of addr stays vertically centered while allowing width change.
    SetWindowPos(addr, nullptr, 74, 0, 500, 36, SWP_NOZORDER | SWP_NOACTIVATE);
    assert(addr->rc.top == 8 && addr->rc.bottom == 32 && (addr->rc.right - addr->rc.left) == 500);

    // Newly inserted custom toolbar band is detected, expanded (+12px), and centered (+6px).
    HWND custom = MakeWin(TOOLBARCLASSNAMEW, rebar, {72, 2, 140, 26});
    mockBands.push_back({custom, 24, 24, 24});
    assert(tall.Update(frame, rebar, true));
    assert(tall.bandCount == 4 && mockBands[3].cyMin == 36);
    assert(custom->rc.top == 8 && custom->rc.bottom == 32);

    // Explorer re-layout attempts (29px or intermediate 35px worker/rebar, 29..668 pane) stay at 41 without compounding.
    SetWindowPos(rebar, nullptr, 0, 0, 1024, 29, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    assert(rebar->rc.bottom == 41);
    SetWindowPos(rebar, nullptr, 0, 0, 1024, 35, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    assert(rebar->rc.bottom == 41);
    SetWindowPos(worker, nullptr, 0, 0, 1024, 29, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    assert(worker->rc.bottom == 41);
    SetWindowPos(worker, nullptr, 0, 0, 1024, 35, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    assert(worker->rc.bottom == 41);
    SetWindowPos(pane, nullptr, 0, 29, 1024, 639, SWP_NOZORDER | SWP_NOACTIVATE);
    assert(pane->rc.top == 41 && pane->rc.bottom == 668);

    // DPI increase scales height (+18px) and vertical center (+9px) cleanly without compounding.
    mockDpi = 144;
    assert(tall.Update(frame, rebar, true));
    assert(tall.extraPx == 18 && tall.centerShift == 9);
    assert(rebar->rc.bottom == 47 && worker->rc.bottom == 47 && pane->rc.top == 47);
    assert(mockBands[0].cyMin == 47 && mockBands[1].cyMin == 42);
    assert(travel->rc.top == 9 && travel->rc.bottom == 38);
    assert(addr->rc.top == 11 && addr->rc.bottom == 35);

    // Restore cleanly unsubclasses rebar, worker, pane, and children, and restores original band metrics & geometry.
    tall.Restore();
    assert(!tall.workerSubclassed && !tall.rebarSubclassed && !tall.paneSubclassed && tall.bandCount == 0);
    assert(!worker->subclass && !rebar->subclass && !pane->subclass);
    assert(!travel->subclass && !addr->subclass && !search->subclass && !custom->subclass);
    assert(mockBands[0].cyMin == 29 && mockBands[1].cyMin == 24 && mockBands[2].cyMin == 24 && mockBands[3].cyMin == 24);
    assert(rebar->rc.bottom == 29 && worker->rc.bottom == 29 && pane->rc.top == 29 && pane->rc.bottom == 668);
    assert(travel->rc.top == 0 && travel->rc.bottom == 29);
    assert(addr->rc.top == 2 && addr->rc.bottom == 26);
    assert(locks == 0);
    puts("PASS ClassicTallNav adds DPI-scaled Windows 11 bar height, vertically centers items, shifts pane, and restores");
    return 0;
}
