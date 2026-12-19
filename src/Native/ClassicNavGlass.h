#pragma once
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <algorithm>
#include <cwchar>

namespace TharaNav
{
// Extends DWM frame glass into the classic Explorer navigation bar (WorkerW / ReBarWindow32)
// and clears the rebar/worker backdrop to transparent glass pixels (RGB 0,0,0, alpha 0).
struct ClassicNavGlass
{
    using DwmExtendFn = HRESULT(WINAPI *)(HWND, const MARGINS *);
    using DwmSetAttrFn = HRESULT(WINAPI *)(HWND, DWORD, LPCVOID, DWORD);
    using DwmGetAttrFn = HRESULT(WINAPI *)(HWND, DWORD, PVOID, DWORD);

    struct ChildSlot
    {
        ClassicNavGlass *owner{};
        HWND hwnd{};
        bool toolbarOnly{};
        bool subclassed{};
    };

    HWND frame{}, worker{}, rebar{};
    bool active{};
    bool backdropApplied{};
    bool frameSubclassed{}, workerSubclassed{}, rebarSubclassed{};
    int baseCaptionTop{};
    int lastExtendedBottom{};
    static constexpr size_t maxGlassChildren = 24;
    ChildSlot children[maxGlassChildren]{};
    size_t childCount{};

    static constexpr UINT_PTR frameSubclassId = 0x544e4746u;
    static constexpr UINT_PTR workerSubclassId = 0x544e4757u;
    static constexpr UINT_PTR rebarSubclassId = 0x544e4752u;
    static constexpr UINT_PTR childSubclassId = 0x544e4743u;
    static constexpr DWORD backdropAttr = 38u; // DWMWA_SYSTEMBACKDROP_TYPE
    static constexpr int backdropAuto = 0;     // DWMSBT_AUTO
    static constexpr int backdropMica = 2;     // DWMSBT_MAINWINDOW

    static DwmExtendFn ExtendApi()
    {
        static DwmExtendFn cached = []() -> DwmExtendFn {
            HMODULE dwm = GetModuleHandleW(L"dwmapi.dll");
            if (!dwm) dwm = LoadLibraryW(L"dwmapi.dll");
            return dwm ? reinterpret_cast<DwmExtendFn>(GetProcAddress(dwm, "DwmExtendFrameIntoClientArea")) : nullptr;
        }();
        return cached;
    }

    static DwmSetAttrFn SetAttrApi()
    {
        static DwmSetAttrFn cached = []() -> DwmSetAttrFn {
            HMODULE dwm = GetModuleHandleW(L"dwmapi.dll");
            if (!dwm) dwm = LoadLibraryW(L"dwmapi.dll");
            return dwm ? reinterpret_cast<DwmSetAttrFn>(GetProcAddress(dwm, "DwmSetWindowAttribute")) : nullptr;
        }();
        return cached;
    }

    static DwmGetAttrFn GetAttrApi()
    {
        static DwmGetAttrFn cached = []() -> DwmGetAttrFn {
            HMODULE dwm = GetModuleHandleW(L"dwmapi.dll");
            if (!dwm) dwm = LoadLibraryW(L"dwmapi.dll");
            return dwm ? reinterpret_cast<DwmGetAttrFn>(GetProcAddress(dwm, "DwmGetWindowAttribute")) : nullptr;
        }();
        return cached;
    }

    static bool IsMicaBuildSupported()
    {
        static const bool supported = []() -> bool {
            wchar_t build[32]{};
            DWORD bytes = sizeof(build);
            if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                             L"CurrentBuild", RRF_RT_REG_SZ, nullptr, build, &bytes) != ERROR_SUCCESS)
                return false;
            wchar_t *end{};
            unsigned long num = std::wcstoul(build, &end, 10);
            return end && end != build && !*end && num >= 22621u;
        }();
        return supported;
    }

    static bool IsMicaDisabledByUser()
    {
        DWORD val = 0, size = sizeof(val);
        return RegGetValueW(HKEY_CURRENT_USER, L"Software\\TharaThemeExplorer", L"DisableMica",
                            RRF_RT_REG_DWORD, nullptr, &val, &size) == ERROR_SUCCESS &&
               val == 1u;
    }

    static int DesiredBackdropType(bool glassEnabled, bool buildSupported, bool micaDisabled)
    {
        return (glassEnabled && buildSupported && !micaDisabled) ? backdropMica : backdropAuto;
    }

    void ApplyBackdrop(bool enable)
    {
        if (!frame || !IsWindow(frame)) return;
        DwmSetAttrFn setFn = SetAttrApi();
        if (!setFn) return;
        const bool micaDisabled = IsMicaDisabledByUser();
        const int want = DesiredBackdropType(enable, IsMicaBuildSupported(), micaDisabled);
        if (want == backdropMica)
        {
            int cur = -1;
            DwmGetAttrFn getFn = GetAttrApi();
            if (!getFn || FAILED(getFn(frame, backdropAttr, &cur, sizeof(cur))) || cur != backdropMica)
            {
                if (SUCCEEDED(setFn(frame, backdropAttr, &want, sizeof(want))))
                    backdropApplied = true;
            }
            else
            {
                backdropApplied = true;
            }
        }
        else if (backdropApplied)
        {
            if (!micaDisabled)
            {
                int reset = backdropAuto;
                setFn(frame, backdropAttr, &reset, sizeof(reset));
            }
            backdropApplied = false;
        }
    }

    static bool RectInParent(HWND child, HWND parent, RECT &out)
    {
        if (!child || !parent || !GetWindowRect(child, &out)) return false;
        MapWindowPoints(HWND_DESKTOP, parent, reinterpret_cast<POINT *>(&out), 2);
        return true;
    }

    static bool ComputeGlassMargins(int workerBottom, MARGINS &out)
    {
        if (workerBottom <= 0) return false;
        out = MARGINS{0, 0, workerBottom, 0};
        return true;
    }

    void ApplyMargins(bool enable)
    {
        if (!frame || !IsWindow(frame)) return;
        ApplyBackdrop(enable);
        DwmExtendFn fn = ExtendApi();
        if (!fn) return;
        if (enable && worker && IsWindow(worker) && IsWindowVisible(worker))
        {
            RECT wr{};
            if (RectInParent(worker, frame, wr) && wr.bottom > 0)
            {
                baseCaptionTop = std::max<int>(0, wr.top);
                MARGINS m{};
                if (ComputeGlassMargins(wr.bottom, m) && lastExtendedBottom != wr.bottom)
                {
                    if (SUCCEEDED(fn(frame, &m))) lastExtendedBottom = wr.bottom;
                }
            }
        }
        else if (!enable && lastExtendedBottom > 0)
        {
            MARGINS m{0, 0, baseCaptionTop, 0};
            fn(frame, &m);
            lastExtendedBottom = 0;
        }
    }

    static bool IsGlassContainerBand(HWND h)
    {
        return h && (IsClass(h, L"Address Band Root") || IsClass(h, L"UniversalSearchBand") ||
                     IsClass(h, L"TravelBand") || IsClass(h, L"UpBand") || IsClass(h, L"SeparatorBand"));
    }

    static bool IsGlassToolbarBand(HWND h)
    {
        return h && IsClass(h, TOOLBARCLASSNAMEW);
    }

    void TrackGlassChild(HWND target, bool toolbarOnly)
    {
        if (!target || !IsWindow(target)) return;
        for (size_t i = 0; i < childCount; ++i)
            if (children[i].hwnd == target) return;
        if (childCount >= maxGlassChildren) return;
        ChildSlot &slot = children[childCount];
        slot = {};
        slot.owner = this;
        slot.hwnd = target;
        slot.toolbarOnly = toolbarOnly;
        slot.subclassed = SetWindowSubclass(target, ChildGlassProc, childSubclassId, reinterpret_cast<DWORD_PTR>(&slot)) != FALSE;
        if (slot.subclassed)
        {
            ++childCount;
            RedrawWindow(target, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        }
        else
        {
            slot = {};
        }
    }

    void SyncChildren()
    {
        // Prune destroyed children before registering any new bands.
        size_t write = 0;
        for (size_t i = 0; i < childCount; ++i)
        {
            if (children[i].hwnd && IsWindow(children[i].hwnd) && children[i].subclassed)
            {
                if (write != i) children[write] = children[i];
                ++write;
            }
            else if (children[i].subclassed && children[i].hwnd && IsWindow(children[i].hwnd))
            {
                RemoveWindowSubclass(children[i].hwnd, ChildGlassProc, childSubclassId);
            }
        }
        for (size_t i = write; i < childCount; ++i) children[i] = {};
        childCount = write;
        if (!rebar || !IsWindow(rebar)) return;

        HWND child = nullptr;
        while ((child = FindWindowExW(rebar, child, nullptr, nullptr)) != nullptr)
        {
            if (IsGlassContainerBand(child))
            {
                TrackGlassChild(child, false);
                if (IsClass(child, L"TravelBand") || IsClass(child, L"UpBand"))
                {
                    HWND tb = nullptr;
                    while ((tb = FindWindowExW(child, tb, TOOLBARCLASSNAMEW, nullptr)) != nullptr)
                        TrackGlassChild(tb, true);
                }
            }
            else if (IsGlassToolbarBand(child))
            {
                TrackGlassChild(child, true);
            }
        }
    }

    void DetachSubclasses()
    {
        for (size_t i = 0; i < childCount; ++i)
        {
            HWND h = children[i].hwnd;
            if (children[i].subclassed && h && IsWindow(h))
            {
                RemoveWindowSubclass(h, ChildGlassProc, childSubclassId);
                RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
            }
            children[i] = {};
        }
        childCount = 0;
        if (rebarSubclassed && rebar && IsWindow(rebar)) RemoveWindowSubclass(rebar, RebarGlassProc, rebarSubclassId);
        if (workerSubclassed && worker && IsWindow(worker)) RemoveWindowSubclass(worker, WorkerGlassProc, workerSubclassId);
        if (frameSubclassed && frame && IsWindow(frame)) RemoveWindowSubclass(frame, FrameGlassProc, frameSubclassId);
        rebarSubclassed = workerSubclassed = frameSubclassed = false;
    }

    void Restore()
    {
        if (!active && !frame && !worker && !rebar && !frameSubclassed && !workerSubclassed && !rebarSubclassed)
            return;
        HWND oldFrame = frame, oldWorker = worker, oldRebar = rebar;
        DetachSubclasses();
        ApplyMargins(false);
        active = false;
        frame = worker = rebar = nullptr;
        baseCaptionTop = lastExtendedBottom = 0;
        if (oldWorker && IsWindow(oldWorker)) RedrawWindow(oldWorker, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        if (oldRebar && IsWindow(oldRebar)) RedrawWindow(oldRebar, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        if (oldFrame && IsWindow(oldFrame)) RedrawWindow(oldFrame, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
    }

    bool Update(HWND parentFrame, HWND navRebar, bool wantGlass)
    {
        if (!wantGlass || !parentFrame || !navRebar || !IsWindow(parentFrame) || !IsWindow(navRebar))
        {
            Restore();
            return false;
        }
        HWND nextWorker = GetParent(navRebar);
        if (!nextWorker || !IsClass(nextWorker, L"WorkerW") || !IsWindowVisible(nextWorker))
        {
            Restore();
            return false;
        }
        DWORD pid{};
        if (GetWindowThreadProcessId(nextWorker, &pid) != GetCurrentThreadId() || pid != GetCurrentProcessId())
        {
            Restore();
            return false;
        }
        if (frame != parentFrame || worker != nextWorker || rebar != navRebar)
        {
            Restore();
            frame = parentFrame;
            worker = nextWorker;
            rebar = navRebar;
            frameSubclassed = SetWindowSubclass(frame, FrameGlassProc, frameSubclassId, reinterpret_cast<DWORD_PTR>(this)) != FALSE;
            workerSubclassed = SetWindowSubclass(worker, WorkerGlassProc, workerSubclassId, reinterpret_cast<DWORD_PTR>(this)) != FALSE;
            rebarSubclassed = SetWindowSubclass(rebar, RebarGlassProc, rebarSubclassId, reinterpret_cast<DWORD_PTR>(this)) != FALSE;
            if (!frameSubclassed || !workerSubclassed || !rebarSubclassed)
            {
                Restore();
                return false;
            }
            active = true;
            ApplyMargins(true);
            SyncChildren();
            RedrawWindow(worker, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
            RedrawWindow(rebar, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        }
        else
        {
            active = true;
            ApplyMargins(true);
            SyncChildren();
        }
        return active;
    }

    static void FillGlassHole(HDC dc, const RECT &rc)
    {
        if (!dc || rc.right <= rc.left || rc.bottom <= rc.top) return;
        FillRect(dc, &rc, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    }

    static LRESULT CALLBACK FrameGlassProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
    {
        InterlockedIncrement(&locks);
        auto *self = reinterpret_cast<ClassicNavGlass *>(data);
        if (self && self->frame == hwnd && msg == WM_NCDESTROY)
        {
            self->DetachSubclasses();
            self->active = false;
            self->frame = self->worker = self->rebar = nullptr;
            self->lastExtendedBottom = 0;
        }
        LRESULT out = DefSubclassProc(hwnd, msg, w, l);
        if (self && self->frame == hwnd && self->active &&
            (msg == WM_DWMCOMPOSITIONCHANGED || msg == WM_THEMECHANGED || msg == WM_SIZE ||
             msg == WM_WINDOWPOSCHANGED || msg == WM_ACTIVATE))
        {
            if (msg == WM_DWMCOMPOSITIONCHANGED || msg == WM_THEMECHANGED) self->lastExtendedBottom = 0;
            self->ApplyMargins(true);
        }
        InterlockedDecrement(&locks);
        return out;
    }

    static LRESULT CALLBACK WorkerGlassProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
    {
        InterlockedIncrement(&locks);
        auto *self = reinterpret_cast<ClassicNavGlass *>(data);
        if (self && self->worker == hwnd && self->active)
        {
            if ((msg == WM_ERASEBKGND || msg == WM_PRINTCLIENT) && w)
            {
                RECT rc{};
                GetClientRect(hwnd, &rc);
                FillGlassHole(reinterpret_cast<HDC>(w), rc);
                InterlockedDecrement(&locks);
                return 1;
            }
            if (msg == WM_PAINT)
            {
                PAINTSTRUCT ps{};
                HDC dc = BeginPaint(hwnd, &ps);
                if (dc) FillGlassHole(dc, ps.rcPaint);
                EndPaint(hwnd, &ps);
                InterlockedDecrement(&locks);
                return 0;
            }
            if (msg == WM_WINDOWPOSCHANGED)
            {
                LRESULT out = DefSubclassProc(hwnd, msg, w, l);
                self->ApplyMargins(true);
                InterlockedDecrement(&locks);
                return out;
            }
            if (msg == WM_NCDESTROY)
            {
                self->DetachSubclasses();
                self->active = false;
                self->worker = self->rebar = nullptr;
            }
        }
        LRESULT out = DefSubclassProc(hwnd, msg, w, l);
        InterlockedDecrement(&locks);
        return out;
    }

    static LRESULT CALLBACK RebarGlassProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
    {
        InterlockedIncrement(&locks);
        auto *self = reinterpret_cast<ClassicNavGlass *>(data);
        if (self && self->rebar == hwnd && self->active)
        {
            if ((msg == WM_ERASEBKGND || msg == WM_PRINTCLIENT) && w)
            {
                RECT rc{};
                GetClientRect(hwnd, &rc);
                FillGlassHole(reinterpret_cast<HDC>(w), rc);
                InterlockedDecrement(&locks);
                return 1;
            }
            if (msg == WM_NCPAINT)
            {
                InterlockedDecrement(&locks);
                return 0;
            }
            if (msg == WM_PAINT)
            {
                PAINTSTRUCT ps{};
                HDC dc = BeginPaint(hwnd, &ps);
                if (dc) FillGlassHole(dc, ps.rcPaint);
                EndPaint(hwnd, &ps);
                InterlockedDecrement(&locks);
                return 0;
            }
            if (msg == WM_NCDESTROY)
            {
                self->DetachSubclasses();
                self->active = false;
                self->rebar = nullptr;
            }
        }
        LRESULT out = DefSubclassProc(hwnd, msg, w, l);
        InterlockedDecrement(&locks);
        return out;
    }

    static LRESULT CALLBACK ChildGlassProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
    {
        InterlockedIncrement(&locks);
        auto *slot = reinterpret_cast<ChildSlot *>(data);
        ClassicNavGlass *owner = slot ? slot->owner : nullptr;
        if (slot && slot->hwnd == hwnd)
        {
            if (msg == WM_NCDESTROY)
            {
                RemoveWindowSubclass(hwnd, ChildGlassProc, childSubclassId);
                slot->subclassed = false;
                slot->hwnd = nullptr;
                slot->owner = nullptr;
            }
            else if (owner && owner->active)
            {
                if ((msg == WM_ERASEBKGND || msg == WM_PRINTCLIENT) && w)
                {
                    RECT rc{};
                    GetClientRect(hwnd, &rc);
                    FillGlassHole(reinterpret_cast<HDC>(w), rc);
                    InterlockedDecrement(&locks);
                    return 1;
                }
                if (msg == WM_PAINT && !slot->toolbarOnly)
                {
                    PAINTSTRUCT ps{};
                    HDC dc = BeginPaint(hwnd, &ps);
                    if (dc) FillGlassHole(dc, ps.rcPaint);
                    EndPaint(hwnd, &ps);
                    InterlockedDecrement(&locks);
                    return 0;
                }
            }
        }
        LRESULT out = DefSubclassProc(hwnd, msg, w, l);
        InterlockedDecrement(&locks);
        return out;
    }
};
} // namespace TharaNav
