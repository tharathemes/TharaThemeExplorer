#pragma once
#include "ToolbarPalette.h"
#include <algorithm>

namespace TharaNav
{
// Expands classic Windows 10 ReBarWindow32 bands by +12px (96 DPI, scaled by DPI)
// while keeping each band child at its original height centered vertically inside
// the taller bar, then matches WorkerW and shifts the content pane flush below it.
struct ClassicTallNav
{
    static constexpr size_t maxBands = 16;
    struct BandCenter
    {
        ClassicTallNav *owner{};
        HWND child{};
        int origY{};
        int origH{};
        UINT origCyMin{};
        UINT origCyChild{};
        UINT origCyMax{};
        bool childSubclassed{};
    };

    HWND rebar{}, worker{}, host{}, pane{};
    bool workerSubclassed{}, rebarSubclassed{}, paneSubclassed{};
    bool internalMove{};
    bool glassMode{};
    int extraPx{}, centerShift{}, baseWorkerY{}, baseWorkerH{}, baseRebarH{};
    int targetRebarH{}, targetWorkerH{};
    BandCenter bands[maxBands]{};
    size_t bandCount{};
    COLORREF bgColor{};
    bool hasBgColor{};
    ULONGLONG lastBgSample{};
    static constexpr UINT_PTR workerSubclassId = 0x544e5457u;
    static constexpr UINT_PTR rebarSubclassId = 0x544e5452u;
    static constexpr UINT_PTR paneSubclassId = 0x544e5450u;
    static constexpr UINT_PTR centerSubclassId = 0x544e5443u;

    static UINT WindowDpi(HWND hwnd)
    {
        typedef UINT(WINAPI *GetDpiFn)(HWND);
        HMODULE user = GetModuleHandleW(L"user32.dll");
        auto getDpi = user ? reinterpret_cast<GetDpiFn>(GetProcAddress(user, "GetDpiForWindow")) : nullptr;
        UINT dpi = (getDpi && hwnd) ? getDpi(hwnd) : 0;
        if (!dpi)
        {
            HDC screen = GetDC(hwnd);
            if (screen)
            {
                int value = GetDeviceCaps(screen, LOGPIXELSX);
                if (value > 0) dpi = static_cast<UINT>(value);
                ReleaseDC(hwnd, screen);
            }
        }
        return dpi >= 48 && dpi <= 768 ? dpi : 96;
    }

    static bool RectInParent(HWND child, HWND parent, RECT &out)
    {
        if (!child || !parent || !GetWindowRect(child, &out)) return false;
        MapWindowPoints(HWND_DESKTOP, parent, reinterpret_cast<POINT *>(&out), 2);
        return true;
    }

    static HWND FindContentPane(HWND parent, HWND navWorker)
    {
        if (!parent || !navWorker) return nullptr;
        RECT wr{};
        if (!RectInParent(navWorker, parent, wr)) return nullptr;
        HWND best = nullptr;
        LONG bestDist = 0x7fffffff;
        for (HWND child = FindWindowExW(parent, nullptr, nullptr, nullptr); child;
             child = FindWindowExW(parent, child, nullptr, nullptr))
        {
            if (child == navWorker || !IsWindowVisible(child)) continue;
            RECT cr{};
            if (!RectInParent(child, parent, cr) || cr.bottom <= cr.top || cr.right <= cr.left) continue;
            if (IsClass(child, L"DUIViewWndClassName") || IsClass(child, L"ShellTabWindowClass"))
                return child;
            if (cr.top >= wr.top + 16)
            {
                LONG dist = std::abs(cr.top - wr.bottom);
                if (dist < bestDist) { bestDist = dist; best = child; }
            }
        }
        return best;
    }

    static bool SampleNavBackground(HWND bar, HWND navWorker, COLORREF &color)
    {
        auto sampleHwnd = [&](HWND source, COLORREF &out) -> bool {
            if (!source || !IsWindowVisible(source) || IsIconic(GetAncestor(source, GA_ROOT))) return false;
            RECT rc{};
            if (!GetClientRect(source, &rc) || rc.right - rc.left < 16 || rc.bottom - rc.top < 12) return false;
            HDC dc = GetDC(source);
            if (!dc) return false;
            const int w = rc.right - rc.left, h = rc.bottom - rc.top;
            const int xs[6] = {1, 4, w / 4, w / 2, w - 5, w - 2};
            const int ys[4] = {1, 2, h / 2, std::max(2, h - 5)};
            uint32_t samples[24]{};
            size_t count = 0;
            for (int row = 0; row < 4 && count < 24; ++row)
                for (int col = 0; col < 6 && count < 24; ++col)
                {
                    COLORREF px = GetPixel(dc, xs[col], ys[row]);
                    if (px != CLR_INVALID) samples[count++] = static_cast<uint32_t>(px);
                }
            ReleaseDC(source, dc);
            uint32_t median{};
            if (!MedianBackgroundColor(samples, count, median)) return false;
            out = static_cast<COLORREF>(median);
            return true;
        };
        if (sampleHwnd(bar, color)) return true;
        if (bar && IsWindow(bar))
        {
            for (HWND child = FindWindowExW(bar, nullptr, nullptr, nullptr); child;
                 child = FindWindowExW(bar, child, nullptr, nullptr))
            {
                if (IsClass(child, TOOLBARCLASSNAMEW) && sampleHwnd(child, color)) return true;
            }
        }
        return sampleHwnd(navWorker, color);
    }

    COLORREF BottomStripColor()
    {
        ULONGLONG now = GetTickCount64();
        if (!hasBgColor || !lastBgSample || now - lastBgSample >= 2000u)
        {
            COLORREF sampled{};
            if (SampleNavBackground(rebar, worker, sampled))
            {
                bgColor = sampled;
                hasBgColor = true;
            }
            lastBgSample = now;
        }
        return hasBgColor ? bgColor : GetSysColor(COLOR_3DFACE);
    }

    void PaintBottomStrip(HDC dc, const RECT *dirtyClip = nullptr)
    {
        if (!dc || !worker || !IsWindow(worker) || extraPx <= 0 || baseWorkerH <= 0) return;
        RECT wc{};
        if (!GetClientRect(worker, &wc) || wc.right <= wc.left || wc.bottom <= wc.top) return;
        LONG stripTop = baseWorkerH;
        RECT rr{};
        if (rebar && IsWindow(rebar) && RectInParent(rebar, worker, rr) && rr.bottom > 0)
            stripTop = std::min<LONG>(wc.bottom, rr.bottom);
        if (stripTop >= wc.bottom) return;
        RECT strip{0, stripTop, wc.right, wc.bottom};
        if (dirtyClip)
        {
            RECT clipped{};
            if (!IntersectRect(&clipped, &strip, dirtyClip)) return;
            strip = clipped;
        }
        HBRUSH brush = glassMode ? static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)) : CreateSolidBrush(BottomStripColor());
        if (brush)
        {
            FillRect(dc, &strip, brush);
            if (!glassMode) DeleteObject(brush);
        }
    }

    bool BandsNeedSync() const
    {
        if (!rebar || !IsWindow(rebar)) return false;
        int rawCount = static_cast<int>(SendMessageW(rebar, RB_GETBANDCOUNT, 0, 0));
        if (rawCount <= 0) return bandCount > 0;
        size_t expected = static_cast<size_t>(std::min<int>(rawCount, static_cast<int>(maxBands)));
        if (bandCount != expected) return true;
        for (int i = 0; i < static_cast<int>(expected); ++i)
        {
            REBARBANDINFOW probe{};
            probe.cbSize = sizeof(probe);
            probe.fMask = RBBIM_CHILD;
            if (!SendMessageW(rebar, RB_GETBANDINFOW, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&probe)))
                return true;
            bool found = false;
            for (size_t k = 0; k < bandCount; ++k)
                if (bands[k].child == probe.hwndChild) { found = true; break; }
            if (!found) return true;
        }
        return false;
    }

    void CenterBandChildren()
    {
        if (!rebar || !IsWindow(rebar)) return;
        for (size_t i = 0; i < bandCount; ++i)
        {
            const BandCenter &entry = bands[i];
            if (!entry.child || !IsWindow(entry.child) || entry.origH <= 0) continue;
            RECT cr{};
            if (!RectInParent(entry.child, rebar, cr)) continue;
            int wantY = entry.origY + centerShift;
            if (cr.top != wantY || (cr.bottom - cr.top) != entry.origH)
            {
                SetWindowPos(entry.child, nullptr, cr.left, wantY, cr.right - cr.left, entry.origH,
                             SWP_NOZORDER | SWP_NOACTIVATE);
            }
        }
    }

    void ApplyBandExpansion()
    {
        if (!rebar || !IsWindow(rebar) || extraPx <= 0) return;
        int extraWorker = std::max(0, baseWorkerH - baseRebarH);
        int wantRebar = baseRebarH + extraPx;
        centerShift = extraPx / 2;

        if (bandCount == 0)
        {
            int rawCount = static_cast<int>(SendMessageW(rebar, RB_GETBANDCOUNT, 0, 0));
            if (rawCount > 0)
            {
                int count = std::min<int>(rawCount, static_cast<int>(maxBands));
                for (int i = 0; i < count; ++i)
                {
                    REBARBANDINFOW info{};
                    info.cbSize = sizeof(info);
                    info.fMask = RBBIM_CHILD | RBBIM_CHILDSIZE;
                    if (!SendMessageW(rebar, RB_GETBANDINFOW, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&info)))
                        continue;
                    BandCenter &entry = bands[bandCount];
                    entry = {};
                    entry.owner = this;
                    entry.child = info.hwndChild;
                    entry.origCyMin = info.cyMinChild;
                    entry.origCyChild = info.cyChild;
                    entry.origCyMax = info.cyMaxChild;
                    if (entry.child && IsWindow(entry.child))
                    {
                        RECT cr{};
                        if (RectInParent(entry.child, rebar, cr))
                        {
                            entry.origY = cr.top;
                            entry.origH = cr.bottom - cr.top;
                        }
                        entry.childSubclassed = SetWindowSubclass(entry.child, CenterProc, centerSubclassId, reinterpret_cast<DWORD_PTR>(&entry)) != FALSE;
                    }
                    ++bandCount;
                }

                auto setBandHeights = [&](UINT addPx) {
                    for (size_t i = 0; i < bandCount; ++i)
                    {
                        const BandCenter &entry = bands[i];
                        int curCount = std::min<int>(static_cast<int>(SendMessageW(rebar, RB_GETBANDCOUNT, 0, 0)), 32);
                        int liveIndex = -1;
                        for (int j = 0; j < curCount; ++j)
                        {
                            REBARBANDINFOW probe{};
                            probe.cbSize = sizeof(probe);
                            probe.fMask = RBBIM_CHILD;
                            if (SendMessageW(rebar, RB_GETBANDINFOW, static_cast<WPARAM>(j), reinterpret_cast<LPARAM>(&probe)) &&
                                probe.hwndChild == entry.child)
                            {
                                liveIndex = j;
                                break;
                            }
                        }
                        if (liveIndex < 0) continue;
                        REBARBANDINFOW info{};
                        info.cbSize = sizeof(info);
                        info.fMask = RBBIM_CHILDSIZE;
                        if (SendMessageW(rebar, RB_GETBANDINFOW, static_cast<WPARAM>(liveIndex), reinterpret_cast<LPARAM>(&info)))
                        {
                            info.cyMinChild = entry.origCyMin + addPx;
                            info.cyChild = (entry.origCyChild > 0 ? entry.origCyChild : entry.origCyMin) + addPx;
                            if (entry.origCyMax > 0)
                                info.cyMaxChild = std::max(entry.origCyMax + addPx, info.cyMinChild);
                            SendMessageW(rebar, RB_SETBANDINFOW, static_cast<WPARAM>(liveIndex), reinterpret_cast<LPARAM>(&info));
                        }
                    }
                };

                setBandHeights(static_cast<UINT>(extraPx));

                int barH = static_cast<int>(SendMessageW(rebar, RB_GETBARHEIGHT, 0, 0));
                if (barH > 0 && barH < wantRebar)
                {
                    int deficit = wantRebar - barH;
                    setBandHeights(static_cast<UINT>(extraPx + deficit));
                    barH = static_cast<int>(SendMessageW(rebar, RB_GETBARHEIGHT, 0, 0));
                }
                if (barH >= baseRebarH)
                    wantRebar = barH;
            }
        }

        targetRebarH = wantRebar;
        targetWorkerH = targetRebarH + extraWorker;
        centerShift = std::max(0, targetRebarH - baseRebarH) / 2;
        CenterBandChildren();
    }

    void RestoreBands(HWND targetRebar)
    {
        for (size_t i = 0; i < bandCount; ++i)
        {
            BandCenter &entry = bands[i];
            if (entry.childSubclassed && entry.child && IsWindow(entry.child))
                RemoveWindowSubclass(entry.child, CenterProc, centerSubclassId);
            entry.childSubclassed = false;
        }
        if (targetRebar && IsWindow(targetRebar) && bandCount > 0)
        {
            int count = std::min<int>(static_cast<int>(SendMessageW(targetRebar, RB_GETBANDCOUNT, 0, 0)), 32);
            for (size_t i = 0; i < bandCount; ++i)
            {
                const BandCenter &entry = bands[i];
                for (int j = 0; j < count; ++j)
                {
                    REBARBANDINFOW info{};
                    info.cbSize = sizeof(info);
                    info.fMask = RBBIM_CHILD | RBBIM_CHILDSIZE;
                    if (SendMessageW(targetRebar, RB_GETBANDINFOW, static_cast<WPARAM>(j), reinterpret_cast<LPARAM>(&info)) &&
                        info.hwndChild == entry.child)
                    {
                        info.fMask = RBBIM_CHILDSIZE;
                        info.cyMinChild = entry.origCyMin;
                        info.cyChild = entry.origCyChild;
                        info.cyMaxChild = entry.origCyMax;
                        SendMessageW(targetRebar, RB_SETBANDINFOW, static_cast<WPARAM>(j), reinterpret_cast<LPARAM>(&info));
                        if (entry.child && IsWindow(entry.child) && entry.origH > 0)
                        {
                            RECT cr{};
                            if (RectInParent(entry.child, targetRebar, cr) &&
                                (cr.top != entry.origY || (cr.bottom - cr.top) != entry.origH))
                            {
                                SetWindowPos(entry.child, nullptr, cr.left, entry.origY, cr.right - cr.left, entry.origH,
                                             SWP_NOZORDER | SWP_NOACTIVATE);
                            }
                        }
                        break;
                    }
                }
            }
        }
        bandCount = 0;
        for (size_t i = 0; i < maxBands; ++i) bands[i] = {};
    }

    void SyncLayout()
    {
        if (!worker || !pane || !host || !IsWindow(worker) || !IsWindow(pane) || !IsWindow(host)) return;
        if (!IsWindowVisible(worker) || !IsWindowVisible(pane) || extraPx <= 0 || targetWorkerH < 16) return;
        RECT wr{}, pr{}, hc{}, rr{};
        if (!RectInParent(worker, host, wr) || !RectInParent(pane, host, pr) || !GetClientRect(host, &hc)) return;
        baseWorkerY = wr.top;
        int wantPaneY = baseWorkerY + targetWorkerH;
        internalMove = true;
        if (rebar && IsWindow(rebar) && GetWindowRect(rebar, &rr) && targetRebarH > 0)
        {
            if ((rr.bottom - rr.top) != targetRebarH)
            {
                SetWindowPos(rebar, nullptr, 0, 0, rr.right - rr.left, targetRebarH,
                             SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                InvalidateRect(rebar, nullptr, TRUE);
            }
        }
        CenterBandChildren();
        if ((wr.bottom - wr.top) != targetWorkerH)
        {
            SetWindowPos(worker, nullptr, 0, 0, wr.right - wr.left, targetWorkerH,
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            InvalidateRect(worker, nullptr, TRUE);
        }
        int curPaneH = pr.bottom - pr.top;
        int shift = wantPaneY - pr.top;
        if (shift > 0 || pr.bottom > hc.bottom)
        {
            int newTop = wantPaneY;
            int newH = std::max<int>(0, curPaneH - std::max<int>(0, shift));
            if (newTop + newH > hc.bottom) newH = std::max<int>(0, hc.bottom - newTop);
            SetWindowPos(pane, nullptr, pr.left, newTop, pr.right - pr.left, newH,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        internalMove = false;
    }

    void DetachSubclasses()
    {
        for (size_t i = 0; i < bandCount; ++i)
        {
            if (bands[i].childSubclassed && bands[i].child && IsWindow(bands[i].child))
                RemoveWindowSubclass(bands[i].child, CenterProc, centerSubclassId);
            bands[i].childSubclassed = false;
        }
        if (workerSubclassed && worker && IsWindow(worker))
            RemoveWindowSubclass(worker, WorkerProc, workerSubclassId);
        if (rebarSubclassed && rebar && IsWindow(rebar))
            RemoveWindowSubclass(rebar, RebarProc, rebarSubclassId);
        if (paneSubclassed && pane && IsWindow(pane))
            RemoveWindowSubclass(pane, PaneProc, paneSubclassId);
        workerSubclassed = false;
        rebarSubclassed = false;
        paneSubclassed = false;
    }

    void Restore()
    {
        if (!worker && !rebar && !pane && !workerSubclassed && !rebarSubclassed && !paneSubclassed && bandCount == 0)
            return;
        HWND oldWorker = worker, oldRebar = rebar, oldPane = pane, oldHost = host;
        int oldBaseY = baseWorkerY, oldBaseH = baseWorkerH, oldBaseRebarH = baseRebarH;
        int oldTargetRebarH = targetRebarH, oldTargetWorkerH = targetWorkerH;
        DetachSubclasses();
        internalMove = true;
        RestoreBands(oldRebar);
        worker = host = pane = rebar = nullptr;
        extraPx = centerShift = baseWorkerY = baseWorkerH = baseRebarH = targetRebarH = targetWorkerH = 0;
        hasBgColor = false;
        lastBgSample = 0;
        if (oldTargetRebarH > oldBaseRebarH && oldBaseRebarH >= 16 && oldRebar && IsWindow(oldRebar))
        {
            RECT rr{};
            if (GetWindowRect(oldRebar, &rr) && (rr.bottom - rr.top) == oldTargetRebarH)
            {
                SetWindowPos(oldRebar, nullptr, 0, 0, rr.right - rr.left, oldBaseRebarH,
                             SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                InvalidateRect(oldRebar, nullptr, TRUE);
            }
        }
        if (oldTargetWorkerH <= oldBaseH || oldBaseH < 16 || !oldHost || !IsWindow(oldHost)) { internalMove = false; return; }
        RECT hc{}, wr{}, pr{};
        if (!GetClientRect(oldHost, &hc)) { internalMove = false; return; }
        int deltaH = oldTargetWorkerH - oldBaseH;
        if (oldWorker && IsWindow(oldWorker) && RectInParent(oldWorker, oldHost, wr) &&
            (wr.bottom - wr.top) == oldTargetWorkerH)
        {
            SetWindowPos(oldWorker, nullptr, 0, 0, wr.right - wr.left, oldBaseH,
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            InvalidateRect(oldWorker, nullptr, TRUE);
        }
        if (oldPane && IsWindow(oldPane) && RectInParent(oldPane, oldHost, pr) &&
            pr.top == oldBaseY + oldTargetWorkerH)
        {
            int newTop = oldBaseY + oldBaseH;
            int newH = std::min<int>(hc.bottom - newTop, (pr.bottom - pr.top) + deltaH);
            SetWindowPos(oldPane, nullptr, pr.left, newTop, pr.right - pr.left, std::max<int>(0, newH),
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        internalMove = false;
    }

    bool Update(HWND frame, HWND nextRebar, bool enable, bool wantGlass = false)
    {
        glassMode = wantGlass;
        if (!enable || !frame || !nextRebar || !IsWindow(nextRebar))
        {
            Restore();
            return false;
        }
        HWND nextWorker = GetParent(nextRebar);
        HWND nextHost = nextWorker ? GetParent(nextWorker) : nullptr;
        if (!nextWorker || !IsWindow(nextWorker) || !IsWindowVisible(nextWorker) ||
            !IsClass(nextWorker, L"WorkerW") || !nextHost || !IsWindow(nextHost))
        {
            Restore();
            return false;
        }
        HWND nextPane = FindContentPane(nextHost, nextWorker);
        if (!nextPane)
        {
            Restore();
            return false;
        }
        int wantExtra = std::max(8, MulDiv(12, static_cast<int>(WindowDpi(frame)), 96));
        if (rebar != nextRebar || worker != nextWorker || host != nextHost || pane != nextPane)
        {
            Restore();
            RECT wr{}, rr{};
            if (!RectInParent(nextWorker, nextHost, wr) || !GetWindowRect(nextRebar, &rr)) return false;
            int wh = wr.bottom - wr.top, rh = rr.bottom - rr.top;
            if (wh < 16 || rh < 16) return false;
            DWORD pid{};
            if (GetWindowThreadProcessId(nextWorker, &pid) != GetCurrentThreadId() || pid != GetCurrentProcessId())
                return false;
            rebar = nextRebar;
            worker = nextWorker;
            host = nextHost;
            pane = nextPane;
            baseWorkerY = wr.top;
            baseWorkerH = wh;
            baseRebarH = rh;
            extraPx = wantExtra;
            ApplyBandExpansion();
            workerSubclassed = SetWindowSubclass(worker, WorkerProc, workerSubclassId, reinterpret_cast<DWORD_PTR>(this)) != FALSE;
            rebarSubclassed = SetWindowSubclass(rebar, RebarProc, rebarSubclassId, reinterpret_cast<DWORD_PTR>(this)) != FALSE;
            paneSubclassed = SetWindowSubclass(pane, PaneProc, paneSubclassId, reinterpret_cast<DWORD_PTR>(this)) != FALSE;
            if (!workerSubclassed || !rebarSubclassed || !paneSubclassed)
            {
                Restore();
                return false;
            }
        }
        else if (extraPx != wantExtra || BandsNeedSync())
        {
            internalMove = true;
            RestoreBands(rebar);
            extraPx = wantExtra;
            hasBgColor = false;
            ApplyBandExpansion();
            internalMove = false;
        }
        SyncLayout();
        return workerSubclassed && rebarSubclassed && paneSubclassed && extraPx > 0;
    }

    static LRESULT CALLBACK CenterProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
    {
        InterlockedIncrement(&locks);
        auto *entry = reinterpret_cast<BandCenter *>(data);
        if (entry && entry->child == hwnd)
        {
            if (msg == WM_WINDOWPOSCHANGING && l && entry->owner && entry->owner->extraPx > 0)
            {
                auto *pos = reinterpret_cast<WINDOWPOS *>(l);
                if (!(pos->flags & SWP_NOMOVE)) pos->y = entry->origY + entry->owner->centerShift;
                if (!(pos->flags & SWP_NOSIZE) && entry->origH > 0) pos->cy = entry->origH;
            }
            else if (msg == WM_NCDESTROY)
            {
                RemoveWindowSubclass(hwnd, CenterProc, centerSubclassId);
                entry->childSubclassed = false;
                entry->child = nullptr;
            }
        }
        LRESULT out = DefSubclassProc(hwnd, msg, w, l);
        InterlockedDecrement(&locks);
        return out;
    }

    static LRESULT CALLBACK RebarProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
    {
        InterlockedIncrement(&locks);
        auto *self = reinterpret_cast<ClassicTallNav *>(data);
        if (self && self->rebar == hwnd)
        {
            if (msg == WM_WINDOWPOSCHANGING && !self->internalMove && l && self->targetRebarH >= 16)
            {
                auto *pos = reinterpret_cast<WINDOWPOS *>(l);
                if (!(pos->flags & SWP_NOSIZE) && pos->cy >= 16)
                    pos->cy = self->targetRebarH;
            }
            else if (msg == WM_THEMECHANGED || msg == WM_SYSCOLORCHANGE || msg == WM_SETTINGCHANGE || msg == WM_DPICHANGED)
            {
                self->hasBgColor = false;
                self->lastBgSample = 0;
            }
            else if (msg == WM_NCDESTROY)
            {
                self->DetachSubclasses();
                self->rebar = self->worker = self->host = self->pane = nullptr;
                self->extraPx = self->centerShift = self->baseWorkerY = self->baseWorkerH = self->baseRebarH = self->targetRebarH = self->targetWorkerH = 0;
                self->bandCount = 0;
                self->hasBgColor = false;
            }
        }
        LRESULT out = DefSubclassProc(hwnd, msg, w, l);
        InterlockedDecrement(&locks);
        return out;
    }

    static LRESULT CALLBACK WorkerProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
    {
        InterlockedIncrement(&locks);
        auto *self = reinterpret_cast<ClassicTallNav *>(data);
        LRESULT out = 0;
        bool handledErase = false;
        if (self && self->worker == hwnd)
        {
            if (msg == WM_WINDOWPOSCHANGING && !self->internalMove && l && self->targetWorkerH >= 16)
            {
                auto *pos = reinterpret_cast<WINDOWPOS *>(l);
                if (!(pos->flags & SWP_NOMOVE)) self->baseWorkerY = pos->y;
                if (!(pos->flags & SWP_NOSIZE) && pos->cy >= 16)
                    pos->cy = self->targetWorkerH;
            }
            else if (msg == WM_WINDOWPOSCHANGED && !self->internalMove && self->targetWorkerH > 0 && self->pane && self->host)
            {
                RECT wr{}, pr{};
                if (RectInParent(hwnd, self->host, wr) && RectInParent(self->pane, self->host, pr) &&
                    pr.top < wr.bottom)
                {
                    self->SyncLayout();
                }
            }
            else if (msg == WM_THEMECHANGED || msg == WM_SYSCOLORCHANGE || msg == WM_SETTINGCHANGE || msg == WM_DPICHANGED)
            {
                self->hasBgColor = false;
                self->lastBgSample = 0;
            }
            else if (msg == WM_ERASEBKGND && w)
            {
                LRESULT def = DefSubclassProc(hwnd, msg, w, l);
                self->PaintBottomStrip(reinterpret_cast<HDC>(w));
                out = def ? def : 1;
                handledErase = true;
            }
            else if (msg == WM_PAINT)
            {
                RECT dirty{};
                bool hasDirty = GetUpdateRect(hwnd, &dirty, FALSE) != FALSE;
                out = DefSubclassProc(hwnd, msg, w, l);
                if (hasDirty)
                {
                    HDC dc = GetDC(hwnd);
                    if (dc) { self->PaintBottomStrip(dc, &dirty); ReleaseDC(hwnd, dc); }
                }
                InterlockedDecrement(&locks);
                return out;
            }
            else if (msg == WM_NCDESTROY)
            {
                self->DetachSubclasses();
                self->rebar = self->worker = self->host = self->pane = nullptr;
                self->extraPx = self->centerShift = self->baseWorkerY = self->baseWorkerH = self->baseRebarH = self->targetRebarH = self->targetWorkerH = 0;
                self->bandCount = 0;
                self->hasBgColor = false;
            }
        }
        if (!handledErase) out = DefSubclassProc(hwnd, msg, w, l);
        InterlockedDecrement(&locks);
        return out;
    }

    static LRESULT CALLBACK PaneProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
    {
        InterlockedIncrement(&locks);
        auto *self = reinterpret_cast<ClassicTallNav *>(data);
        if (self && self->pane == hwnd)
        {
            if (msg == WM_WINDOWPOSCHANGING && !self->internalMove && l && self->targetWorkerH >= 16)
            {
                auto *pos = reinterpret_cast<WINDOWPOS *>(l);
                int wantY = self->baseWorkerY + self->targetWorkerH;
                if (!(pos->flags & SWP_NOMOVE))
                {
                    if (pos->y >= self->baseWorkerY + self->baseWorkerH - 2 && pos->y < wantY)
                    {
                        int shift = wantY - pos->y;
                        pos->y = wantY;
                        if (!(pos->flags & SWP_NOSIZE) && pos->cy > shift) pos->cy -= shift;
                    }
                }
                else if (!(pos->flags & SWP_NOSIZE) && self->host && IsWindow(self->host))
                {
                    RECT hc{}, pr{};
                    if (GetClientRect(self->host, &hc) && RectInParent(hwnd, self->host, pr) &&
                        pr.top >= wantY - 2 && pr.top + pos->cy > hc.bottom)
                    {
                        pos->cy = std::max<int>(0, hc.bottom - pr.top);
                    }
                }
            }
            else if (msg == WM_NCDESTROY)
            {
                self->DetachSubclasses();
                self->pane = nullptr;
            }
        }
        LRESULT out = DefSubclassProc(hwnd, msg, w, l);
        InterlockedDecrement(&locks);
        return out;
    }
};
} // namespace TharaNav
