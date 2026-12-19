#pragma once
#include <uxtheme.h>

namespace TharaNav
{
// Controls only the original Explorer travel toolbar.  The exact signature is
// checked before touching anything because command IDs are shell internals.
struct ClassicTravelControls
{
    HWND rebar{}, travel{}, toolbar{};
    DWORD changed{};
    DWORD originalOrder{};
    bool orderChanged{};
    ULONGLONG nextOrderAttempt{};
    DWORD lastDesiredOrder{};
    UINT originalBandCx{}, originalBandMin{}, originalBandCyMin{};
    int originalTravelWidth{}, originalToolbarWidth{}, targetToolbarWidth{};
    ULONGLONG nextBandSizeAttempt{};
    int lastBandSizeWidth{};
    bool bandSized{}, bandHidden{}, toolbarSubclassed{};
    static constexpr UINT_PTR travelToolbarSubclassId = 0x544e3258u;
    static constexpr UINT ids[3] = { 256, 257, 258 };
    static constexpr DWORD flags[3] = { HideBack, HideForward, HideHistory };

    static int TravelBandIndex(HWND targetRebar, HWND targetTravel)
    {
        if (!IsWindow(targetRebar) || !IsWindow(targetTravel)) return -1;
        int count = static_cast<int>(SendMessageW(targetRebar, RB_GETBANDCOUNT, 0, 0));
        for (int i = 0; i < count && i < 128; ++i)
        {
            REBARBANDINFOW info{}; info.cbSize = sizeof(info); info.fMask = RBBIM_CHILD;
            if (SendMessageW(targetRebar, RB_GETBANDINFOW, i, reinterpret_cast<LPARAM>(&info)) && info.hwndChild == targetTravel)
                return i;
        }
        return -1;
    }
    static bool IsCustomMsstylesTheme()
    {
        wchar_t name[MAX_PATH]{};
        if (FAILED(GetCurrentThemeName(name, MAX_PATH, nullptr, 0, nullptr, 0)) || !name[0]) return false;
        static const wchar_t suffix[] = L"\\aero.msstyles";
        size_t len = 0;
        while (len < MAX_PATH && name[len]) ++len;
        const size_t slen = (sizeof(suffix) / sizeof(suffix[0])) - 1;
        if (len < slen) return true;
        for (size_t i = 0; i < slen; ++i)
        {
            wchar_t a = name[len - slen + i];
            if (a >= L'A' && a <= L'Z') a = static_cast<wchar_t>(a - L'A' + L'a');
            if (a != suffix[i]) return true;
        }
        return false;
    }
    static void DrawHistoryChevron(HWND hwnd, HDC dc, const RECT &rect, LRESULT hState)
    {
        if (!dc || rect.right <= rect.left || rect.bottom <= rect.top) return;
        if (IsCustomMsstylesTheme())
        {
            HTHEME nav = OpenThemeData(hwnd, L"Navigation");
            if (nav)
            {
                int navState = 1;
                if (!(hState & TBSTATE_ENABLED)) navState = 4;
                else if (hState & TBSTATE_PRESSED) navState = 3;
                else
                {
                    LRESULT idx = SendMessageW(hwnd, TB_COMMANDTOINDEX, ids[2], 0);
                    LRESULT hot = SendMessageW(hwnd, TB_GETHOTITEM, 0, 0);
                    if (idx >= 0 && hot == idx) navState = 2;
                }
                bool drawn = (IsThemePartDefined(nav, 3, 0) || IsThemePartDefined(nav, 3, navState)) &&
                             SUCCEEDED(DrawThemeBackground(nav, dc, 3, navState, &rect, nullptr));
                CloseThemeData(nav);
                if (drawn) return;
            }
        }
        const bool enabled = (hState & TBSTATE_ENABLED) != 0;
        const int cx = (rect.left + rect.right) / 2;
        const int cy = (rect.top + rect.bottom) / 2;
        COLORREF bg = GetPixel(dc, rect.left + 2, rect.top + 2);
        if (bg == CLR_INVALID) bg = GetPixel(dc, cx, cy);
        if (bg == CLR_INVALID) bg = RGB(255, 255, 255);
        int bgR = GetRValue(bg), bgG = GetGValue(bg), bgB = GetBValue(bg);
        int luma = (bgR * 299 + bgG * 587 + bgB * 114) / 1000;
        COLORREF ink = luma < 128 ? RGB(240, 240, 240) : RGB(32, 32, 32);
        if (!enabled)
        {
            int iR = GetRValue(ink), iG = GetGValue(ink), iB = GetBValue(ink);
            ink = RGB((bgR * 55 + iR * 45) / 100, (bgG * 55 + iG * 45) / 100, (bgB * 55 + iB * 45) / 100);
        }
        int dpi = 96;
        HDC screen = GetDC(nullptr);
        if (screen)
        {
            int px = GetDeviceCaps(screen, LOGPIXELSX);
            if (px >= 48 && px <= 768) dpi = px;
            ReleaseDC(nullptr, screen);
        }
        const int fontPx = (9 * dpi + 48) / 96;
        HFONT font = CreateFontW(-fontPx, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                                 L"Segoe Fluent Icons");
        if (!font)
            font = CreateFontW(-fontPx, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                               L"Segoe MDL2 Assets");
        if (font)
        {
            HGDIOBJ oldFont = SelectObject(dc, font);
            int oldMode = SetBkMode(dc, TRANSPARENT);
            COLORREF oldColor = SetTextColor(dc, ink);
            RECT drawRc = rect;
            const wchar_t glyph[2] = {0xE70D, 0};
            DrawTextW(dc, glyph, 1, &drawRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SetTextColor(dc, oldColor);
            SetBkMode(dc, oldMode);
            SelectObject(dc, oldFont);
            DeleteObject(font);
        }
        else
        {
            const int arm = (3 * dpi + 48) / 96;
            HPEN pen = CreatePen(PS_SOLID, 1, ink);
            if (pen)
            {
                HGDIOBJ oldPen = SelectObject(dc, pen);
                MoveToEx(dc, cx - arm, cy - arm / 2, nullptr);
                LineTo(dc, cx, cy + (arm + 1) / 2);
                LineTo(dc, cx + arm + 1, cy - arm / 2 - 1);
                SelectObject(dc, oldPen);
                DeleteObject(pen);
            }
        }
    }
    struct TravelCallLock
    {
        TravelCallLock() { InterlockedIncrement(&locks); }
        ~TravelCallLock() { InterlockedDecrement(&locks); }
    };
    static LRESULT CALLBACK TravelToolbarProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
    {
        TravelCallLock callLock;
        auto self = reinterpret_cast<ClassicTravelControls *>(data);
        if (msg == WM_NCDESTROY && self)
        {
            if (self->toolbar == hwnd) self->toolbarSubclassed = false;
            RemoveWindowSubclass(hwnd, TravelToolbarProc, travelToolbarSubclassId);
        }
        else if (msg == WM_WINDOWPOSCHANGING && self && self->bandSized && self->targetToolbarWidth > 0 && l)
        {
            auto pos = reinterpret_cast<WINDOWPOS *>(l);
            if (!(pos->flags & SWP_NOSIZE) && pos->cx != self->targetToolbarWidth)
                pos->cx = self->targetToolbarWidth;
        }
        else if (msg == WM_PAINT && self && self->bandSized)
        {
            RECT dirty{};
            bool hasDirty = GetUpdateRect(hwnd, &dirty, FALSE) != FALSE;
            LRESULT res = DefSubclassProc(hwnd, msg, w, l);
            LRESULT hState = SendMessageW(hwnd, TB_GETSTATE, ids[2], 0);
            if (hState >= 0 && !(hState & TBSTATE_HIDDEN))
            {
                RECT r258{};
                if (SendMessageW(hwnd, TB_GETRECT, ids[2], reinterpret_cast<LPARAM>(&r258)) &&
                    r258.right > r258.left && self->originalToolbarWidth > 0 &&
                    r258.right <= self->originalToolbarWidth - 4)
                {
                    if (!hasDirty || (dirty.right > r258.left && dirty.left < r258.right &&
                                      dirty.bottom > r258.top && dirty.top < r258.bottom))
                    {
                        HDC dc = GetDC(hwnd);
                        if (dc)
                        {
                            DrawHistoryChevron(hwnd, dc, r258, hState);
                            ReleaseDC(hwnd, dc);
                        }
                    }
                }
            }
            return res;
        }
        return DefSubclassProc(hwnd, msg, w, l);
    }
    void DetachToolbarSubclass()
    {
        if (toolbarSubclassed && IsWindow(toolbar)) RemoveWindowSubclass(toolbar, TravelToolbarProc, travelToolbarSubclassId);
        toolbarSubclassed = false;
    }
    void SyncBandSize(bool anyHidden, bool allHidden)
    {
        int index = TravelBandIndex(rebar, travel);
        if (index < 0) return;
        if (!anyHidden && !allHidden)
        {
            DetachToolbarSubclass();
            targetToolbarWidth = 0;
            if (bandHidden)
            {
                SendMessageW(rebar, RB_SHOWBAND, index, TRUE);
                bandHidden = false;
            }
            if (bandSized)
            {
                REBARBANDINFOW restore{}; restore.cbSize = sizeof(restore);
                restore.fMask = RBBIM_SIZE | RBBIM_CHILDSIZE;
                restore.cx = originalBandCx; restore.cxMinChild = originalBandMin; restore.cyMinChild = originalBandCyMin;
                SendMessageW(rebar, RB_SETBANDINFOW, index, reinterpret_cast<LPARAM>(&restore));
                RECT tr{}, br{};
                if (originalTravelWidth > 0 && GetWindowRect(travel, &tr))
                    SetWindowPos(travel, nullptr, 0, 0, originalTravelWidth, tr.bottom - tr.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                if (originalToolbarWidth > 0 && GetWindowRect(toolbar, &br))
                    SetWindowPos(toolbar, nullptr, 0, 0, originalToolbarWidth, br.bottom - br.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                bandSized = false;
            }
            return;
        }
        if (!bandSized && !bandHidden)
        {
            REBARBANDINFOW current{}; current.cbSize = sizeof(current);
            current.fMask = RBBIM_SIZE | RBBIM_CHILDSIZE;
            if (SendMessageW(rebar, RB_GETBANDINFOW, index, reinterpret_cast<LPARAM>(&current)))
            {
                originalBandCx = current.cx; originalBandMin = current.cxMinChild; originalBandCyMin = current.cyMinChild;
            }
            RECT tr{}, br{};
            if (GetWindowRect(travel, &tr)) originalTravelWidth = tr.right - tr.left;
            if (GetWindowRect(toolbar, &br)) originalToolbarWidth = br.right - br.left;
        }
        SIZE max{};
        SendMessageW(toolbar, TB_GETMAXSIZE, 0, reinterpret_cast<LPARAM>(&max));
        if (allHidden || max.cx <= 0)
        {
            DetachToolbarSubclass();
            targetToolbarWidth = 0;
            bandSized = false;
            if (!bandHidden)
            {
                SendMessageW(rebar, RB_SHOWBAND, index, FALSE);
                bandHidden = true;
            }
            return;
        }
        if (bandHidden)
        {
            SendMessageW(rebar, RB_SHOWBAND, index, TRUE);
            bandHidden = false;
        }
        int inset = originalTravelWidth > originalToolbarWidth ? (originalTravelWidth - originalToolbarWidth) : 0;
        int nextToolbarW = max.cx;
        int nextTravelW = nextToolbarW + inset;
        if (nextTravelW != lastBandSizeWidth) { lastBandSizeWidth = nextTravelW; nextBandSizeAttempt = 0; }
        targetToolbarWidth = nextToolbarW;
        bandSized = true;
        if (!toolbarSubclassed)
            toolbarSubclassed = SetWindowSubclass(toolbar, TravelToolbarProc, travelToolbarSubclassId, reinterpret_cast<DWORD_PTR>(this)) != FALSE;
        RECT tr{}, br{};
        REBARBANDINFOW current{}; current.cbSize = sizeof(current); current.fMask = RBBIM_SIZE | RBBIM_CHILDSIZE;
        bool needToolbar = GetWindowRect(toolbar, &br) && (br.right - br.left) != nextToolbarW;
        bool needTravel = GetWindowRect(travel, &tr) && (tr.right - tr.left) != nextTravelW;
        bool needBand = SendMessageW(rebar, RB_GETBANDINFOW, index, reinterpret_cast<LPARAM>(&current)) &&
                        (current.cx != static_cast<UINT>(nextTravelW) || current.cxMinChild != static_cast<UINT>(nextTravelW));
        if (needToolbar || needTravel || needBand)
        {
            ULONGLONG now = GetTickCount64();
            if (now < nextBandSizeAttempt) return;
            // Cooldown avoids a resize loop if Explorer snaps TravelBand back.
            nextBandSizeAttempt = now + 500u;
            if (needToolbar)
                SetWindowPos(toolbar, nullptr, 0, 0, nextToolbarW, br.bottom - br.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            if (needTravel)
                SetWindowPos(travel, nullptr, 0, 0, nextTravelW, tr.bottom - tr.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            if (needBand)
            {
                REBARBANDINFOW set{}; set.cbSize = sizeof(set); set.fMask = RBBIM_SIZE | RBBIM_CHILDSIZE;
                set.cx = static_cast<UINT>(nextTravelW);
                set.cxMinChild = static_cast<UINT>(nextTravelW);
                set.cyMinChild = originalBandCyMin;
                SendMessageW(rebar, RB_SETBANDINFOW, index, reinterpret_cast<LPARAM>(&set));
            }
        }
        else nextBandSizeAttempt = 0;
    }

    bool ValidWindow() const
    {
        if (!IsWindow(rebar) || !IsClass(rebar, L"ReBarWindow32") ||
            !IsWindow(travel) || !IsClass(travel, L"TravelBand") || GetParent(travel) != rebar ||
            !IsWindow(toolbar) || !IsClass(toolbar, TOOLBARCLASSNAMEW) || GetParent(toolbar) != travel)
            return false;
        DWORD pid{};
        return GetWindowThreadProcessId(toolbar, &pid) == GetCurrentThreadId() && pid == GetCurrentProcessId();
    }
    bool Signature() const
    {
        if (!ValidWindow() || SendMessageW(toolbar, TB_BUTTONCOUNT, 0, 0) != 3) return false;
        bool seen[3]{};
        for (int i = 0; i < 3; ++i)
        {
            TBBUTTON button{};
            if (!SendMessageW(toolbar, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&button))) return false;
            int slot = -1;
            for (int j = 0; j < 3; ++j) if (button.idCommand == static_cast<int>(ids[j])) slot = j;
            if (slot < 0 || seen[slot] || (button.fsStyle & BTNS_SEP)) return false;
            if (slot == 2 && !(button.fsStyle & BTNS_WHOLEDROPDOWN)) return false;
            if (slot != 2 && (button.fsStyle & BTNS_WHOLEDROPDOWN)) return false;
            seen[slot] = true;
        }
        return seen[0] && seen[1] && seen[2];
    }
    bool CurrentOrder(DWORD &value) const
    {
        if (!Signature()) return false;
        value = 0;
        for (int i = 0; i < 3; ++i)
        {
            TBBUTTON button{};
            if (!SendMessageW(toolbar, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&button))) return false;
            value |= static_cast<DWORD>(button.idCommand - 256) << (i * 8);
        }
        return true;
    }
    static bool ValidOrder(DWORD value)
    {
        if (value & 0xff000000u) return false;
        unsigned seen = 0;
        for (unsigned i = 0; i < 3; ++i)
        {
            unsigned id = (value >> (8 * i)) & 0xffu;
            if (id > 2 || (seen & (1u << id))) return false;
            seen |= 1u << id;
        }
        return seen == 7;
    }
    bool MoveOrder(DWORD desired)
    {
        if (!ValidOrder(desired)) return false;
        for (int target = 0; target < 3; ++target)
        {
            DWORD current{};
            if (!CurrentOrder(current)) return false;
            unsigned wanted = (desired >> (target * 8)) & 0xffu;
            int source = -1;
            for (int i = 0; i < 3; ++i) if (((current >> (i * 8)) & 0xffu) == wanted) source = i;
            if (source < 0) return false;
            if (source != target && !SendMessageW(toolbar, TB_MOVEBUTTON, source, target)) return false;
        }
        DWORD final{};
        return CurrentOrder(final) && final == desired;
    }
    bool Restore()
    {
        if (!changed && !orderChanged && !bandSized && !bandHidden)
        { DetachToolbarSubclass(); rebar = travel = toolbar = nullptr; nextOrderAttempt = 0; return true; }
        if (!IsWindow(toolbar) || !IsWindow(rebar) || !IsWindow(travel))
        { DetachToolbarSubclass(); changed = 0; orderChanged = false; bandSized = false; bandHidden = false; targetToolbarWidth = 0; rebar = travel = toolbar = nullptr; nextOrderAttempt = 0; return true; }
        DetachToolbarSubclass();
        targetToolbarWidth = 0;
        if (!Signature()) return false;
        bool refreshed = false;
        for (int i = 0; i < 3; ++i)
        {
            DWORD bit = flags[i];
            if (!(changed & bit)) continue;
            LRESULT state = SendMessageW(toolbar, TB_GETSTATE, ids[i], 0);
            if (state < 0) continue;
            if (state & TBSTATE_HIDDEN)
            {
                SendMessageW(toolbar, TB_HIDEBUTTON, ids[i], MAKELONG(FALSE, 0));
                refreshed = true;
                state = SendMessageW(toolbar, TB_GETSTATE, ids[i], 0);
            }
            if (state >= 0 && !(state & TBSTATE_HIDDEN)) changed &= ~bit;
        }
        if (refreshed) SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);
        SyncBandSize(false, false);
        if (orderChanged && MoveOrder(originalOrder)) orderChanged = false;
        if (changed || orderChanged || bandSized || bandHidden) return false;
        rebar = travel = toolbar = nullptr;
        nextOrderAttempt = 0;
        nextBandSizeAttempt = 0;
        lastBandSizeWidth = 0;
        return true;
    }
    DWORD Apply(HWND targetRebar, DWORD requested, DWORD desiredOrder = 0x020100u)
    {
        HWND nextTravel = targetRebar ? FindWindowExW(targetRebar, nullptr, L"TravelBand", nullptr) : nullptr;
        HWND nextToolbar = nextTravel ? FindWindowExW(nextTravel, nullptr, TOOLBARCLASSNAMEW, nullptr) : nullptr;
        if (rebar != targetRebar || travel != nextTravel || toolbar != nextToolbar)
        {
            if (!Restore()) return 0;
            rebar = targetRebar; travel = nextTravel; toolbar = nextToolbar;
        }
        if (!(requested & (HideBack | HideForward | HideHistory | TravelReorder)) && !changed && !orderChanged && !bandSized && !bandHidden) return 0;
        if (!Signature()) return 0;
        DWORD applied = 0;
        if (requested & TravelReorder)
        {
            DWORD before{};
            if (ValidOrder(desiredOrder) && CurrentOrder(before))
            {
                if (desiredOrder != lastDesiredOrder) { lastDesiredOrder = desiredOrder; nextOrderAttempt = 0; }
                ULONGLONG now = GetTickCount64();
                if (before == desiredOrder) { applied |= TravelReorder; nextOrderAttempt = 0; }
                else if (now >= nextOrderAttempt)
                {
                    if (!orderChanged) { originalOrder = before; orderChanged = true; }
                    if (MoveOrder(desiredOrder)) { applied |= TravelReorder; nextOrderAttempt = 0; }
                    else
                    {
                        MoveOrder(before); // Best-effort rollback; retain the original snapshot for Restore().
                        nextOrderAttempt = now + 2000u;
                    }
                }
            }
        }
        else if (orderChanged && MoveOrder(originalOrder)) orderChanged = false;
        bool refreshed = false;
        for (int i = 0; i < 3; ++i)
        {
            DWORD bit = flags[i];
            LRESULT state = SendMessageW(toolbar, TB_GETSTATE, ids[i], 0);
            if (state < 0) continue;
            bool hidden = (state & TBSTATE_HIDDEN) != 0;
            if ((requested & bit) && !hidden)
            {
                // Mark ownership before sending, so restoration is attempted even
                // if a reentrant Explorer update causes an ambiguous return value.
                changed |= bit;
                SendMessageW(toolbar, TB_HIDEBUTTON, ids[i], MAKELONG(TRUE, 0));
                refreshed = true;
                state = SendMessageW(toolbar, TB_GETSTATE, ids[i], 0);
                if (state >= 0 && !(state & TBSTATE_HIDDEN)) changed &= ~bit;
            }
            else if (!(requested & bit) && (changed & bit))
            {
                if (hidden)
                {
                    SendMessageW(toolbar, TB_HIDEBUTTON, ids[i], MAKELONG(FALSE, 0));
                    refreshed = true;
                    state = SendMessageW(toolbar, TB_GETSTATE, ids[i], 0);
                }
                if (state >= 0 && !(state & TBSTATE_HIDDEN)) changed &= ~bit;
            }
            if ((requested & bit) && state >= 0 && (state & TBSTATE_HIDDEN)) applied |= bit;
        }
        if (refreshed) SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);
        bool anyHiddenNow = false;
        bool allHiddenNow = true;
        for (int i = 0; i < 3; ++i)
        {
            LRESULT st = SendMessageW(toolbar, TB_GETSTATE, ids[i], 0);
            if (st >= 0 && (st & TBSTATE_HIDDEN)) anyHiddenNow = true;
            if (st >= 0 && !(st & TBSTATE_HIDDEN)) allHiddenNow = false;
        }
        SyncBandSize(anyHiddenNow, allHiddenNow);
        return applied;
    }
};
} // namespace TharaNav
