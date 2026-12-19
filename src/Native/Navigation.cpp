#include "NavCommon.h"
#include "CaptionPlacement.h"
#include "ClassicTravelControls.h"
#include "ClassicTallNav.h"
#include "ClassicNavGlass.h"
#include "ControlPanelFix.h"
#include "DetailsPaneBottom.h"
#include <shlobj.h>
#include <shlguid.h>
#include <shldisp.h>
#include <ocidl.h>
#include <servprov.h>
#include <exdisp.h>
#include <cwchar>
#include <cstdlib>
#include <new>

namespace TharaNav
{
LONG locks = 0;
const CLSID clsid = {0x9e2f7198, 0x4575, 0x4569, {0xb4, 0xc6, 0xa5, 0x69, 0x05, 0xee, 0xaf, 0x86}};
constexpr wchar_t statusProp[] = L"TharaThemeExplorer.Navigation.1";
constexpr DWORD Attached = 1, Classic = 2, UpApplied = 4, SearchApplied = 8, AddressApplied = 16,
                ToolbarApplied = 32, ToolbarNotApplicable = 64, CaptionApplied = 128,
                BackApplied = 256, ForwardApplied = 512, HistoryApplied = 1024, TravelNotApplicable = 2048,
                TravelOrderApplied = 4096, TallNavApplied = 8192, DetailsBottomApplied = 16384, NavGlassApplied = 32768;
static constexpr UINT_PTR subclassId = 0x544e3175;
static UINT UpdateMessage()
{
    static const UINT message = RegisterWindowMessageW(L"TharaThemeExplorer.Navigation.Update");
    return message;
}
static constexpr UINT initialIntervalMs = 50;
static constexpr UINT idleIntervalMs = 1200;
static constexpr ULONGLONG initialSearchMs = 3000;
static constexpr ULONGLONG toolbarStartupDelayMs = 500;
static constexpr ULONGLONG visibleViewReadyDelayMs = 100;

bool IsClass(HWND hwnd, const wchar_t *expected)
{
    wchar_t name[100]{};
    return hwnd && GetClassNameW(hwnd, name, 100) && !wcscmp(name, expected);
}

static bool IsExplorer()
{
    wchar_t image[MAX_PATH]{}, system[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(nullptr, image, MAX_PATH);
    UINT m = GetWindowsDirectoryW(system, MAX_PATH);
    if (!n || n >= MAX_PATH || !m || m + 14 >= MAX_PATH)
        return false;
    wcscat_s(system, MAX_PATH, L"\\explorer.exe");
    return CompareStringOrdinal(image, -1, system, -1, TRUE) == CSTR_EQUAL;
}

DWORD Options()
{
    DWORD flags{}, size = sizeof(flags);
    constexpr DWORD SupportedFlags = HideUp | HideSearch | HideAddress | HideBack | HideForward | HideHistory |
                                     TravelReorder | FileToolbarFlag | CaptionLeftFlag | TallNavBarFlag |
                                     DetailsBottomFlag | NavGlassFlag;
    if (RegGetValueW(HKEY_CURRENT_USER, Settings, L"Options", RRF_RT_REG_DWORD, nullptr, &flags, &size) !=
            ERROR_SUCCESS ||
        !(flags & SupportedFlags))
        return 0;
    wchar_t owner[40]{};
    DWORD bytes = sizeof(owner);
    const wchar_t *registration = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Browser Helper "
                                  L"Objects\\{9E2F7198-4575-4569-B4C6-A56905EEAF86}";
    return RegGetValueW(HKEY_LOCAL_MACHINE, registration, L"TharaNavigationOwner", RRF_RT_REG_SZ, nullptr, owner,
                        &bytes) == ERROR_SUCCESS &&
                   !wcscmp(owner, L"Thara.NavigationStyle.1")
               ? flags & SupportedFlags
               : 0;
}

static DWORD TravelHideFlags()
{
    ToolbarSettings config = ReadToolbarSettings();
    DWORD hide = 0;
    if (config.travelMask & 1u) hide |= HideBack;
    if (config.travelMask & 2u) hide |= HideForward;
    return hide;
}
static DWORD TravelButtonAvailability(HWND rebar, const ToolbarSettings &config)
{
    if (!config.travelMask || !rebar) return 0;
    HWND travel = FindWindowExW(rebar, nullptr, L"TravelBand", nullptr);
    HWND tb = travel ? FindWindowExW(travel, nullptr, TOOLBARCLASSNAMEW, nullptr) : nullptr;
    if (!tb) return 0;
    DWORD available = 0;
    if ((config.travelMask & 1u) && (SendMessageW(tb, TB_GETSTATE, 256, 0) & TBSTATE_ENABLED))
        available |= 1u << ToolbarCount;
    if ((config.travelMask & 2u) && (SendMessageW(tb, TB_GETSTATE, 257, 0) & TBSTATE_ENABLED))
        available |= 1u << (ToolbarCount + 1);
    return available;
}

void InvalidateToolbarState(HWND frame);

struct ViewEvents final : public IDispatch
{
    LONG refs = 1;
    HWND frame{};
    IShellView *trackedView{};
    HWND trackedViewWindow{};
    ComPtr<IConnectionPoint> point;
    DWORD cookie{};

    explicit ViewEvents(HWND frameWindow) : frame(frameWindow) { InterlockedIncrement(&locks); }
    ~ViewEvents() { Detach(); InterlockedDecrement(&locks); }
    void Detach()
    {
        if (point && cookie) point->Unadvise(cookie);
        point.Reset();
        cookie = 0;
        trackedView = nullptr;
        trackedViewWindow = nullptr;
        frame = nullptr;
    }
    void Sync(HWND frameWindow, IShellBrowser *browser)
    {
        frame = frameWindow;
        ComPtr<IShellView> view;
        if (!browser || FAILED(browser->QueryActiveShellView(view.GetAddressOf())) || !view)
        {
            Detach();
            return;
        }
        HWND viewWindow{};
        if (FAILED(view->GetWindow(&viewWindow)) || !viewWindow || !IsWindow(viewWindow))
        {
            Detach();
            return;
        }
        if (view.Get() == trackedView && viewWindow == trackedViewWindow && point && cookie) return;
        Detach();
        frame = frameWindow;
        ComPtr<IDispatch> folderView;
        ComPtr<IConnectionPointContainer> container;
        ComPtr<IConnectionPoint> cp;
        if (SUCCEEDED(view->GetItemObject(SVGIO_BACKGROUND, IID_IDispatch,
                                          reinterpret_cast<void **>(folderView.GetAddressOf()))) &&
            folderView &&
            SUCCEEDED(folderView->QueryInterface(IID_IConnectionPointContainer,
                                                 reinterpret_cast<void **>(container.GetAddressOf()))) &&
            container &&
            SUCCEEDED(container->FindConnectionPoint(DIID_DShellFolderViewEvents, cp.GetAddressOf())) &&
            cp && SUCCEEDED(cp->Advise(this, &cookie)))
        {
            point = cp;
            trackedView = view.Get();
            trackedViewWindow = viewWindow;
            InvalidateToolbarState(frame);
        }
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override
    {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (id != IID_IUnknown && id != IID_IDispatch && id != DIID_DShellFolderViewEvents) return E_NOINTERFACE;
        *out = static_cast<IDispatch *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG n = InterlockedDecrement(&refs);
        if (!n) delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE GetTypeInfoCount(UINT *pctinfo) override
    {
        if (pctinfo) *pctinfo = 0;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetTypeInfo(UINT, LCID, ITypeInfo **) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID, LPOLESTR *, UINT, LCID, DISPID *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Invoke(DISPID dispId, REFIID, LCID, WORD, DISPPARAMS *, VARIANT *, EXCEPINFO *,
                                     UINT *) override
    {
        // React immediately to DISPID_SELECTIONCHANGED (200) and view content/verb updates.
        if (frame && (dispId == 200 || dispId == 201 || dispId == 202 || dispId == 207))
            InvalidateToolbarState(frame);
        return S_OK;
    }
};

static void SyncViewEvents(ViewEvents *&events, HWND frame, IShellBrowser *browser)
{
    if (!browser || !IsWindow(frame))
    {
        if (events) { events->Detach(); events->Release(); events = nullptr; }
        return;
    }
    if (!events)
    {
        events = new (std::nothrow) ViewEvents(frame);
        if (!events) return;
    }
    events->Sync(frame, browser);
}

static void DetachViewEvents(ViewEvents *&events)
{
    if (!events) return;
    events->Detach();
    events->Release();
    events = nullptr;
}

// Some Windows 11 builds retain a Win32 rebar even in the modern layout.
// Use the same build and classic-layout overrides as the settings app rather
// than treating the presence of a rebar alone as proof of a classic layout.
static bool IsModernExplorerLayout()
{
    wchar_t build[32]{}; DWORD bytes = sizeof(build);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                     L"CurrentBuild", RRF_RT_REG_SZ, nullptr, build, &bytes) != ERROR_SUCCESS) return false;
    wchar_t *end{};
    unsigned long number = std::wcstoul(build, &end, 10);
    if (!end || end == build || *end || number < 21996u) return false;
    const wchar_t *overrides[] = {
        L"Software\\Classes\\CLSID\\{2aa9162e-c906-4dd9-ad0b-3d24a8eef5a0}\\InProcServer32",
        L"Software\\Classes\\CLSID\\{6480100b-5a83-4d1e-9f69-8ae5a88e9a33}\\InProcServer32"};
    for (const auto path : overrides)
    {
        wchar_t value[2]{}; DWORD size = sizeof(value);
        if (RegGetValueW(HKEY_CURRENT_USER, path, nullptr, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND, nullptr, value, &size) == ERROR_SUCCESS &&
            value[0] == L'\0') return false;
    }
    return true;
}

struct Frame;
struct ModuleCallLock
{
    ModuleCallLock() { InterlockedIncrement(&locks); }
    ~ModuleCallLock() { InterlockedDecrement(&locks); }
};
struct ViewEvents;
static void SyncViewEvents(ViewEvents *&, HWND, IShellBrowser *);
static void DetachViewEvents(ViewEvents *&);
static LRESULT CALLBACK FrameMessage(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

static bool VisibleInsideFrame(HWND control, HWND frame)
{
    HWND current = control;
    while (current && current != frame)
    {
        if (!(GetWindowLongPtrW(current, GWL_STYLE) & WS_VISIBLE))
            return false;
        current = GetParent(current);
    }
    return current == frame;
}

static BOOL CALLBACK FindModernHost(HWND child, LPARAM data)
{
    if (IsClass(child, L"Microsoft.UI.Content.DesktopChildSiteBridge") ||
        IsClass(child, L"Windows.UI.Composition.DesktopWindowContentBridge") ||
        IsClass(child, L"XamlExplorerHostIslandWindow_WASDK"))
    {
        *reinterpret_cast<bool *>(data) = true;
        return FALSE;
    }
    return TRUE;
}

struct Frame
{
    HWND hwnd{}, foundBar{}, foundUp{};
    UINT_PTR timer{};
    HWINEVENTHOOK eventHook{};
    ULONGLONG started{};
    Modern *modern{};
    ClassicToolbar *toolbar{};
    ToolbarRetryGate classicToolbarRetry{};
    ClassicBand band{};
    ClassicBand search{};
    ClassicBand address{};
    ClassicTravelControls travel{};
    ClassicTallNav tallNav{};
    ClassicNavGlass navGlass{};
    CaptionPlacement caption{};
    ViewEvents *viewEvents{};
    struct BrowserSlot { IShellBrowser *value{}; unsigned owners{}; } browsers[16];
    bool updating = false, shouldClose = false, pending = false, retry = false, fast = true, wasVisible = false;
    bool captionApplied = false;
    bool availabilityDirty = true, availabilityRetry = false, availabilityConfigKnown = false;
    DWORD lastStatus = Attached;
    ULONGLONG lastAvailabilityCheck{};
    ToolbarSettings availabilityConfig{};

    void AddBrowser(IShellBrowser *browser)
    {
        availabilityDirty = true;
        if (!browser) return;
        for (auto &slot : browsers)
            if (slot.value == browser) { ++slot.owners; return; }
        for (auto &slot : browsers)
            if (!slot.value) { slot.value = browser; slot.owners = 1; return; }
    }
    void RemoveBrowser(IShellBrowser *browser)
    {
        availabilityDirty = true;
        for (auto &slot : browsers)
            if (slot.value == browser && slot.owners && --slot.owners == 0) { slot.value = nullptr; return; }
    }
    bool HasBrowser() const
    {
        for (const auto &slot : browsers) if (slot.value) return true;
        return false;
    }
    bool HasVisibleBrowserView() const
    {
        for (const auto &slot : browsers)
        {
            // Keep the browser alive across COM calls that can re-enter the
            // window and detach the original browser slot.
            ComPtr<IShellBrowser> browser;
            browser = slot.value;
            if (!browser) continue;
            ComPtr<IShellView> view;
            HWND window{};
            if (SUCCEEDED(browser->QueryActiveShellView(view.GetAddressOf())) && view &&
                SUCCEEDED(view->GetWindow(&window)) && window && IsWindow(window) && IsWindowVisible(window) &&
                GetAncestor(window, GA_ROOT) == hwnd) return true;
        }
        return false;
    }

    ComPtr<IShellBrowser> ActiveBrowser() const
    {
        ComPtr<IShellBrowser> candidates[16];
        unsigned count = 0;
        for (const auto &slot : browsers) if (slot.value) candidates[count++] = slot.value;
        ComPtr<IShellBrowser> active;
        HWND activeView{};
        for (unsigned i = 0; i < count; ++i)
        {
            ComPtr<IShellView> view;
            HWND window{};
            if (FAILED(candidates[i]->QueryActiveShellView(view.GetAddressOf())) || !view ||
                FAILED(view->GetWindow(&window)) || !window || !IsWindow(window) || !IsWindowVisible(window) ||
                GetAncestor(window, GA_ROOT) != hwnd) continue;
            if (active && window != activeView) return {};
            active = candidates[i]; activeView = window;
        }
        return active;
    }

    static BOOL CALLBACK Locate(HWND control, LPARAM param)
    {
        auto self = reinterpret_cast<Frame *>(param);
        if (!IsClass(control, L"ReBarWindow32") || !VisibleInsideFrame(control, self->hwnd))
            return TRUE;
        HWND up = FindWindowExW(control, nullptr, L"UpBand", nullptr);
        if (!up)
            return TRUE;
        if (!IsClass(GetParent(control), L"WorkerW") && !FindWindowExW(control, nullptr, L"TravelBand", nullptr) &&
            !FindWindowExW(control, nullptr, L"Address Band Root", nullptr))
            return TRUE;
        self->foundBar = control;
        self->foundUp = up;
        return FALSE;
    }

    bool Update(DWORD flags)
    {
        DWORD status = Attached;
        bool modernLayout = IsModernExplorerLayout();
        bool skipToolbar = (flags & FileToolbarFlag) && modernLayout;
        if (IsWindowVisible(hwnd)) wasVisible = true;
        bool captionLeft = (flags & CaptionLeftFlag) != 0;
        captionApplied = caption.Update(hwnd, captionLeft) && captionLeft;
        if (captionApplied)
            status |= CaptionApplied;
        ULONGLONG elapsed = GetTickCount64() - started;
        bool toolbarReady = wasVisible && elapsed >= toolbarStartupDelayMs;
        // Start sooner only after Explorer exposes a visible shell view. Keep
        // the original delay when readiness is unclear or the frame is hidden.
        if (!toolbarReady && (flags & FileToolbarFlag) && wasVisible && elapsed >= visibleViewReadyDelayMs && HasBrowser())
            toolbarReady = HasVisibleBrowserView();
        if (!IsWindow(band.rebar) || !VisibleInsideFrame(band.rebar, hwnd) || GetParent(band.up) != band.rebar)
        {
            StopClassicToolbar(toolbar);
            tallNav.Restore();
            navGlass.Restore();
            band.Restore();
            search.Restore();
            address.Restore();
            travel.Restore();
            search = {};
            address = {};
            band = {};
            foundBar = foundUp = nullptr;
            EnumChildWindows(hwnd, Locate, reinterpret_cast<LPARAM>(this));
            if (foundBar)
            {
                band.rebar = foundBar;
                band.up = foundUp;
            }
        }
        if ((flags & DetailsBottomFlag) != 0)
        {
            DetailsPaneBottom::EnsureInstalled();
            if (!modernLayout) status |= DetailsBottomApplied;
        }
        if (band.rebar)
        {
            status |= Classic;
            if (modernLayout)
            {
                travel.Restore();
                status |= TravelNotApplicable;
            }
            else
            {
                DWORD travelFlags = flags | ((flags & FileToolbarFlag) ? TravelHideFlags() : 0);
                DWORD travelApplied = travel.Apply(band.rebar, travelFlags, ReadTravelOrder());
                if (travelApplied & HideBack) status |= BackApplied;
                if (travelApplied & HideForward) status |= ForwardApplied;
                if (travelApplied & HideHistory) status |= HistoryApplied;
                if (travelApplied & TravelReorder) status |= TravelOrderApplied;
            }
            if (band.Apply((flags & HideUp) != 0) && (flags & HideUp))
                status |= UpApplied;
            HWND searchControl = FindWindowExW(band.rebar, nullptr, L"UniversalSearchBand", nullptr);
            if (search.up != searchControl || search.rebar != band.rebar)
            {
                search.Restore();
                search = {};
                search.rebar = band.rebar;
                search.up = searchControl;
                search.searchBand = true;
            }
            if (search.Apply((flags & HideSearch) != 0) && (flags & HideSearch))
                status |= SearchApplied;
            HWND addressControl = FindWindowExW(band.rebar, nullptr, L"Address Band Root", nullptr);
            if (address.up != addressControl || address.rebar != band.rebar)
            {
                address.Restore();
                address = {};
                address.rebar = band.rebar;
                address.up = addressControl;
                address.addressBand = true;
            }
            // Modern builds can keep a rebar alongside the XAML address field.
            // Prefer the active XAML field, then fall back to the classic band
            // while the modern target is unavailable.
            bool modernAddress = (flags & HideAddress) && IsModernExplorerLayout();
            if (!modernAddress && modern) { DetachModern(modern); modern = nullptr; }
            bool modernApplied = false;
            if (modernAddress)
            {
                if (!modern) modern = AttachModern(hwnd);
                ApplyModern(modern, HideAddress);
                modernApplied = (ModernApplied(modern) & HideAddress) != 0;
            }
            bool classicAddress = (flags & HideAddress) && !modernApplied;
            if ((address.Apply(classicAddress) && classicAddress) || modernApplied)
                status |= AddressApplied;
            if (skipToolbar)
            {
                DetachViewEvents(viewEvents);
                StopClassicToolbar(toolbar);
                classicToolbarRetry.Reset();
                if (!toolbar) status |= ToolbarNotApplicable;
            }
            else if ((flags & FileToolbarFlag) && HasBrowser())
            {
                if (toolbarReady)
                {
                    ToolbarSettings config = ReadToolbarSettings();
                    ULONGLONG now = GetTickCount64();
                    if (!availabilityConfigKnown || availabilityConfig != config || !toolbar)
                    {
                        availabilityConfig = config;
                        availabilityConfigKnown = true;
                        availabilityDirty = true;
                    }
                    if (classicToolbarRetry.Allow(config, band.rebar, now))
                    {
                        classicToolbarRetry.Beginning(now);
                        if (UpdateClassicToolbar(toolbar, hwnd, band.rebar, config))
                        {
                            classicToolbarRetry.Succeeded();
                            status |= ToolbarApplied;
                        }
                        else classicToolbarRetry.Failed(now);
                    }
                    else if (toolbar && classicToolbarRetry.IsActive(config, band.rebar)) status |= ToolbarApplied;
                    if (toolbar)
                    {
                        ComPtr<IShellBrowser> active = ActiveBrowser();
                        SyncViewEvents(viewEvents, hwnd, active.Get());
                        if (availabilityDirty || !lastAvailabilityCheck || now - lastAvailabilityCheck >= 1000u)
                        {
                            availabilityDirty = false;
                            lastAvailabilityCheck = now;
                            DWORD available = active ? QueryFileActionState(active.Get(), hwnd, config.enabled) : 0;
                            available |= TravelButtonAvailability(band.rebar, config);
                            if (!shouldClose && IsWindow(hwnd)) SetClassicToolbarAvailability(toolbar, available);
                        }
                    }
                    else DetachViewEvents(viewEvents);
                }
                else if (toolbar) status |= ToolbarApplied;
            }
            else
            {
                DetachViewEvents(viewEvents);
                StopClassicToolbar(toolbar);
                classicToolbarRetry.Reset();
            }
            bool wantGlass = wasVisible && !modernLayout && (flags & NavGlassFlag) != 0;
            bool wantTall = wasVisible && !modernLayout && (flags & TallNavBarFlag) != 0;
            if (tallNav.Update(hwnd, band.rebar, wantTall, wantGlass) && wantTall)
                status |= TallNavApplied;
            if (navGlass.Update(hwnd, band.rebar, wantGlass) && wantGlass)
                status |= NavGlassApplied;
        }
        else
        {
            DetachViewEvents(viewEvents);
            StopClassicToolbar(toolbar);
            tallNav.Restore();
            navGlass.Restore();
            search.Restore();
            search = {};
            address.Restore();
            address = {};
            travel.Restore();
            if (modernLayout) status |= TravelNotApplicable;
            // The modern Windows 11 layout already provides file commands.
            // Keep the setting for classic layouts, but never inject them here.
            DWORD modernFlags = flags & ~FileToolbarFlag;
            bool modernHost = false;
            if (flags & FileToolbarFlag) EnumChildWindows(hwnd, FindModernHost, reinterpret_cast<LPARAM>(&modernHost));
            if (modernHost || skipToolbar) status |= ToolbarNotApplicable;
            if (!(modernFlags & (HideUp | HideSearch | HideAddress)) && modern)
            {
                DetachModern(modern);
                modern = nullptr;
            }
            if (!modern && (modernFlags & (HideUp | HideSearch | HideAddress))) modern = AttachModern(hwnd);
            ApplyModern(modern, modernFlags);
            DWORD applied = ModernApplied(modern);
            if (applied & HideUp) status |= UpApplied;
            if (applied & HideSearch) status |= SearchApplied;
            if (applied & HideAddress) status |= AddressApplied;

        }
        lastStatus = status;
        if (IsWindow(hwnd))
        {
            SetPropW(hwnd, statusProp, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(status)));
            SetPropW(hwnd, L"TharaThemeExplorer.Navigation.Ver", reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(62)));
        }
        return (!(flags & HideUp) || (status & UpApplied)) &&
               (!(flags & HideSearch) || (status & SearchApplied)) &&
               (!(flags & HideAddress) || (status & AddressApplied)) &&
               (!(flags & HideBack) || (status & (BackApplied | TravelNotApplicable))) &&
               (!(flags & HideForward) || (status & (ForwardApplied | TravelNotApplicable))) &&
               (!(flags & HideHistory) || (status & (HistoryApplied | TravelNotApplicable))) &&
               (!(flags & TravelReorder) || (status & (TravelOrderApplied | TravelNotApplicable))) &&
               (!(flags & FileToolbarFlag) || (status & (ToolbarApplied | ToolbarNotApplicable))) &&
               (!(flags & CaptionLeftFlag) || (status & CaptionApplied)) &&
               (!(flags & TallNavBarFlag) || (status & (TallNavApplied | TravelNotApplicable))) &&
               (!(flags & DetailsBottomFlag) || (status & (DetailsBottomApplied | TravelNotApplicable))) &&
               (!(flags & NavGlassFlag) || (status & (NavGlassApplied | TravelNotApplicable)));
    }

    void ReleaseStyles()
    {
        if (eventHook)
            UnhookWinEvent(eventHook);
        if (timer)
            KillTimer(hwnd, timer);
        RemovePropW(hwnd, statusProp);
        RemovePropW(hwnd, L"TharaThemeExplorer.Navigation.Ver");
        DetachViewEvents(viewEvents);
        StopClassicToolbar(toolbar);
        // Window teardown cannot wait for a failed band removal, but must not
        // leave a subclass pointing at a released controller.
        if (toolbar) AbandonClassicToolbar(toolbar);
        tallNav.Restore();
        navGlass.Restore();
        band.Restore();
        search.Restore();
        address.Restore();
        travel.Restore();
        if (!caption.Restore()) caption.Abandon();
        DetachModern(modern);
        modern = nullptr;
    }
};

void RequestFrameUpdate(HWND frame)
{
    DWORD_PTR data{};
    if (!frame || !GetWindowSubclass(frame, FrameMessage, subclassId, &data))
        return;
    auto f = reinterpret_cast<Frame *>(data);
    if (f->updating)
    {
        f->retry = true;
        return;
    }
    UINT message = UpdateMessage();
    if (!f->pending && message)
        f->pending = PostMessageW(frame, message, 0, 0) != FALSE;
}

void InvalidateToolbarState(HWND frame)
{
    DWORD_PTR data{};
    if (!frame || !GetWindowSubclass(frame, FrameMessage, subclassId, &data)) return;
    auto f = reinterpret_cast<Frame *>(data);
    f->availabilityDirty = true;
    if (f->updating) f->availabilityRetry = true;
    RequestFrameUpdate(frame);
}

static void CALLBACK OnWindowEvent(HWINEVENTHOOK hook, DWORD event, HWND target, LONG object, LONG child, DWORD,
                                   DWORD)
{
    ModuleCallLock callLock;
    if (!target) return;
    if (event == EVENT_OBJECT_STATECHANGE)
    {
        bool travelToolbar = (object == OBJID_WINDOW || object == OBJID_CLIENT) && child == CHILDID_SELF &&
                             IsClass(target, TOOLBARCLASSNAMEW) && IsClass(GetParent(target), L"TravelBand");
        bool fileView = IsClass(target, L"DirectUIHWND") || IsClass(target, L"SysListView32") ||
                        IsClass(target, L"SHELLDLL_DefView") || IsClass(GetParent(target), L"SHELLDLL_DefView");
        if (travelToolbar || fileView)
        {
            HWND frame = GetAncestor(target, GA_ROOT);
            DWORD_PTR data{};
            if (frame && GetWindowSubclass(frame, FrameMessage, subclassId, &data) &&
                reinterpret_cast<Frame *>(data)->eventHook == hook) InvalidateToolbarState(frame);
        }
        return;
    }
    if (event == EVENT_OBJECT_FOCUS || (event >= EVENT_OBJECT_SELECTION && event <= EVENT_OBJECT_SELECTIONWITHIN))
    {
        if (IsClass(target, TOOLBARCLASSNAMEW) && IsClass(GetParent(target), L"ReBarWindow32"))
            return;
        HWND frame = GetAncestor(target, GA_ROOT);
        DWORD_PTR data{};
        if (frame && GetWindowSubclass(frame, FrameMessage, subclassId, &data) &&
            reinterpret_cast<Frame *>(data)->eventHook == hook) InvalidateToolbarState(frame);
        return;
    }
    if ((object != OBJID_WINDOW && object != OBJID_CLIENT) || child != CHILDID_SELF)
        return;
    if (event != EVENT_OBJECT_CREATE && event != EVENT_OBJECT_SHOW && event != EVENT_OBJECT_REORDER)
        return;
    if (!IsClass(target, L"UpBand") && !IsClass(target, L"UniversalSearchBand") && !IsClass(target, L"Address Band Root") &&
        !IsClass(target, L"TravelBand") && !IsClass(target, TOOLBARCLASSNAMEW) &&
        !IsClass(target, L"NamespaceTreeControl") && !IsClass(target, L"SysTreeView32") &&
        !IsClass(target, L"ReBarWindow32") && !IsClass(target, L"WorkerW") &&
        !IsClass(target, L"CabinetWClass") && !IsClass(target, L"ExploreWClass"))
        return;
    HWND frame = GetAncestor(target, GA_ROOT);
    DWORD_PTR data{};
    if (!frame || !GetWindowSubclass(frame, FrameMessage, subclassId, &data))
        return;
    auto f = reinterpret_cast<Frame *>(data);
    if (f->eventHook == hook)
        RequestFrameUpdate(frame);
}

static void DestroyFrame(HWND h, Frame *f)
{
    RemoveWindowSubclass(h, FrameMessage, subclassId);
    f->ReleaseStyles();
    delete f;
    InterlockedDecrement(&locks);
}

static LRESULT CALLBACK FrameMessage(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
{
    ModuleCallLock callLock;
    auto f = reinterpret_cast<Frame *>(data);
    if (msg == WM_ACTIVATE || msg == WM_SETFOCUS) InvalidateToolbarState(h);
    bool destroy = msg == WM_NCDESTROY;
    UINT message = UpdateMessage();
    bool update = (msg == WM_TIMER && w == f->timer) || (message && msg == message);
    if (!destroy && !update)
    {
        bool syncCaption = false;
        if (!f->updating && !f->captionApplied && IsWindowVisible(h))
        {
            if (msg == WM_ACTIVATE && (w & 0xffffu) != WA_INACTIVE)
                syncCaption = true;
            else if (msg == WM_WINDOWPOSCHANGED && l)
            {
                const auto *pos = reinterpret_cast<const WINDOWPOS *>(l);
                if ((pos->flags & SWP_SHOWWINDOW) || (!f->wasVisible && !(pos->flags & SWP_FRAMECHANGED)))
                    syncCaption = true;
            }
        }
        if (syncCaption && (Options() & CaptionLeftFlag))
        {
            f->updating = true;
            f->wasVisible = true;
            if (f->caption.Update(h, true))
            {
                f->captionApplied = true;
                f->lastStatus |= CaptionApplied;
                if (IsWindow(h))
                    SetPropW(h, statusProp, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(f->lastStatus)));
            }
            if (f->shouldClose || !IsWindow(h))
                DestroyFrame(h, f);
            else
            {
                f->updating = false;
                if ((f->retry || f->availabilityRetry) && !f->pending && message)
                    f->pending = PostMessageW(h, message, 0, 0) != FALSE;
                f->retry = false;
                f->availabilityRetry = false;
            }
        }
        return DefSubclassProc(h, msg, w, l);
    }
    if (message && msg == message)
        f->pending = false;
    if (f->updating)
    {
        if (destroy)
            f->shouldClose = true;
        else
            f->retry = true;
        return destroy ? DefSubclassProc(h, msg, w, l) : 0;
    }

    f->availabilityRetry = false;
    f->updating = true;
    DWORD flags = destroy ? 0 : Options();
    bool applied = flags ? f->Update(flags) : false;
    if (!flags || f->shouldClose || !IsWindow(h))
        DestroyFrame(h, f);
    else
    {
        if (f->fast && (applied || GetTickCount64() - f->started >= initialSearchMs))
        {
            if (SetTimer(h, f->timer, idleIntervalMs, nullptr))
                f->fast = false;
        }
        f->retry = false;
        f->updating = false;
        if (f->availabilityRetry && !f->pending && message)
            f->pending = PostMessageW(h, message, 0, 0) != FALSE;
        f->availabilityRetry = false;
        // Re-entrant layout events are handled by the existing timer. Posting
        // another immediate update here can starve Explorer's message loop.
    }
    return update ? 0 : DefSubclassProc(h, msg, w, l);
}

void RunFileAction(HWND frame, FileAction action, SelectionCycle *cycle)
{
    DWORD_PTR data{};
    if (!frame || !GetWindowSubclass(frame, FrameMessage, subclassId, &data)) return;
    auto f = reinterpret_cast<Frame *>(data);
    ComPtr<IShellBrowser> candidates[16];
    int count = 0;
    for (const auto &slot : f->browsers)
        if (slot.value) candidates[count++] = slot.value;
    ComPtr<IShellBrowser> active;
    HWND activeView{};
    for (int i = 0; i < count; ++i)
    {
        ComPtr<IShellView> view;
        HWND hwnd{};
        if (FAILED(candidates[i]->QueryActiveShellView(view.GetAddressOf())) || !view ||
            FAILED(view->GetWindow(&hwnd)) || !hwnd || !IsWindow(hwnd) || !IsWindowVisible(hwnd) ||
            GetAncestor(hwnd, GA_ROOT) != frame) continue;
        if (active && hwnd != activeView) { active.Reset(); break; }
        active = candidates[i];
        activeView = hwnd;
    }
    HRESULT result = active ? ExecuteFileAction(active.Get(), frame, action, cycle) : E_ACCESSDENIED;
    if (SUCCEEDED(result)) InvalidateToolbarState(frame);
    if (FAILED(result) && IsWindow(frame))
        MessageBoxW(frame, L"This action is unavailable for the current Explorer window or selection.",
                    L"Thara Theme Explorer", MB_OK | MB_ICONINFORMATION);
}

static void Attach(HWND frame, IShellBrowser *browser)
{
    DWORD pid{};
    if (!frame)
        return;
    frame = GetAncestor(frame, GA_ROOT);
    if ((!IsClass(frame, L"CabinetWClass") && !IsClass(frame, L"ExploreWClass")) ||
        GetWindowThreadProcessId(frame, &pid) != GetCurrentThreadId() || pid != GetCurrentProcessId())
        return;
    DWORD_PTR old{};
    if (GetWindowSubclass(frame, FrameMessage, subclassId, &old))
    {
        reinterpret_cast<Frame *>(old)->AddBrowser(browser);
        RequestFrameUpdate(frame);
        return;
    }
    Frame *f = new (std::nothrow) Frame{};
    if (!f)
        return;
    f->hwnd = frame;
    f->AddBrowser(browser);
    f->started = GetTickCount64();
    if (!SetWindowSubclass(frame, FrameMessage, subclassId, reinterpret_cast<DWORD_PTR>(f)))
    {
        delete f;
        return;
    }
    f->timer = SetTimer(frame, reinterpret_cast<UINT_PTR>(f), initialIntervalMs, nullptr);
    if (!f->timer)
    {
        RemoveWindowSubclass(frame, FrameMessage, subclassId);
        delete f;
        return;
    }
    f->eventHook = SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_STATECHANGE, nullptr, OnWindowEvent,
                                   GetCurrentProcessId(), GetCurrentThreadId(), WINEVENT_OUTOFCONTEXT);
    InterlockedIncrement(&locks);
    SetPropW(frame, statusProp, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(Attached)));
    // Check immediately, including before the frame itself becomes visible.
    UINT message = UpdateMessage();
    if (message)
        SendMessageW(frame, message, 0, 0);
}
class Site final : public IObjectWithSite
{
    LONG refs = 1;
    ComPtr<IUnknown> site;
    ComPtr<IShellBrowser> shellBrowser;
    HWND owningFrame{};

    void UnlinkBrowser()
    {
        DWORD_PTR data{};
        if (owningFrame && GetWindowSubclass(owningFrame, FrameMessage, subclassId, &data))
        {
            reinterpret_cast<Frame *>(data)->RemoveBrowser(shellBrowser.Get());
            RequestFrameUpdate(owningFrame);
        }
        owningFrame = nullptr;
        shellBrowser.Reset();
    }

  public:
    Site()
    {
        InterlockedIncrement(&locks);
    }
    ~Site()
    {
        UnlinkBrowser();
        InterlockedDecrement(&locks);
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **o) override
    {
        if (!o)
            return E_POINTER;
        *o = nullptr;
        if (id != IID_IUnknown && id != IID_IObjectWithSite)
            return E_NOINTERFACE;
        *o = static_cast<IObjectWithSite *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override
    {
        return InterlockedIncrement(&refs);
    }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG n = InterlockedDecrement(&refs);
        if (!n)
            delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE SetSite(IUnknown *value) override
    {
        UnlinkBrowser();
        site = value;
        if (value) ControlPanelFix::EnsureInstalled();
        if (!value || !Options())
            return S_OK;
        HWND hwnd{};
        ComPtr<IServiceProvider> services;
        ComPtr<IShellBrowser> browser;
        if (SUCCEEDED(
                value->QueryInterface(IID_IServiceProvider, reinterpret_cast<void **>(services.GetAddressOf()))) &&
            SUCCEEDED(services->QueryService(SID_STopLevelBrowser, IID_IShellBrowser,
                                             reinterpret_cast<void **>(browser.GetAddressOf()))))
            browser->GetWindow(&hwnd);
        if (!hwnd)
        {
            ComPtr<IWebBrowser2> web;
            if (SUCCEEDED(value->QueryInterface(IID_IWebBrowser2, reinterpret_cast<void **>(web.GetAddressOf()))))
            {
                SHANDLE_PTR handle{};
                if (SUCCEEDED(web->get_HWND(&handle)))
                    hwnd = reinterpret_cast<HWND>(handle);
            }
        }
        if (hwnd)
        {
            owningFrame = GetAncestor(hwnd, GA_ROOT);
            shellBrowser = browser;
            Attach(hwnd, shellBrowser.Get());
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSite(REFIID id, void **o) override
    {
        if (!o)
            return E_POINTER;
        *o = nullptr;
        return site ? site->QueryInterface(id, o) : E_FAIL;
    }
};
class Factory final : public IClassFactory
{
    LONG refs = 1;

  public:
    Factory()
    {
        InterlockedIncrement(&locks);
    }
    ~Factory()
    {
        InterlockedDecrement(&locks);
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **o) override
    {
        if (!o)
            return E_POINTER;
        *o = nullptr;
        if (id != IID_IUnknown && id != IID_IClassFactory)
            return E_NOINTERFACE;
        *o = static_cast<IClassFactory *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override
    {
        return InterlockedIncrement(&refs);
    }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG n = InterlockedDecrement(&refs);
        if (!n)
            delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown *outer, REFIID id, void **o) override
    {
        if (!o)
            return E_POINTER;
        *o = nullptr;
        if (outer)
            return CLASS_E_NOAGGREGATION;
        Site *s = new (std::nothrow) Site;
        if (!s)
            return E_OUTOFMEMORY;
        HRESULT hr = s->QueryInterface(id, o);
        s->Release();
        return hr;
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL b) override
    {
        if (b)
            InterlockedIncrement(&locks);
        else
            InterlockedDecrement(&locks);
        return S_OK;
    }
};
} // namespace TharaNav
extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID clsid, REFIID iid, void **out)
{
    using namespace TharaNav;
    if (!out)
        return E_POINTER;
    *out = nullptr;
    if (clsid != TharaNav::clsid || !IsExplorer() || (!Options() && !ControlPanelFix::IsSyncEnabled()))
        return CLASS_E_CLASSNOTAVAILABLE;
    ControlPanelFix::EnsureInstalled();
    DetailsPaneBottom::EnsureInstalled();
    Factory *f = new (std::nothrow) Factory;
    if (!f)
        return E_OUTOFMEMORY;
    HRESULT hr = f->QueryInterface(iid, out);
    f->Release();
    return hr;
}
extern "C" HRESULT WINAPI DllCanUnloadNow()
{
    return InterlockedCompareExchange(&TharaNav::locks, 0, 0) == 0 ? S_OK : S_FALSE;
}
extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        TharaNav::ControlPanelFix::Initialize();
        TharaNav::DetailsPaneBottom::Initialize();
    }
    else if (reason == DLL_PROCESS_DETACH && !reserved)
    {
        TharaNav::DetailsPaneBottom::Shutdown();
        TharaNav::ControlPanelFix::Shutdown();
    }
    return TRUE;
}
