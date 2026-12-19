#include "NavCommon.h"
#include "XamlAbi.h"
#include <roapi.h>
#include <new>
#include <cwchar>

namespace TharaNav
{
using namespace Xaml;
template <class T> static ComPtr<T> As(IUnknown *p, const GUID &iid)
{
    ComPtr<T> result;
    if (p)
        p->QueryInterface(iid, reinterpret_cast<void **>(result.GetAddressOf()));
    return result;
}

class StringRef
{
    HSTRING_HEADER header{};

  public:
    HSTRING value{};
    explicit StringRef(const wchar_t *text)
    {
        WindowsCreateStringReference(text, static_cast<UINT32>(wcslen(text)), &header, &value);
    }
};
template <class T> static ComPtr<T> Factory(const wchar_t *name, const GUID &iid)
{
    // Use only the WinUI instance that the shell has already loaded.
    HMODULE module = GetModuleHandleW(L"Microsoft.UI.Xaml.dll");
    if (!module)
        return {};
    StringRef className(name);
    ComPtr<T> result;
    if (SUCCEEDED(RoGetActivationFactory(className.value, iid, reinterpret_cast<void **>(result.GetAddressOf()))))
        return result;
    typedef HRESULT(WINAPI * GetFactory)(HSTRING, IActivationFactory **);
    auto get = reinterpret_cast<GetFactory>(GetProcAddress(module, "DllGetActivationFactory"));
    ComPtr<IActivationFactory> factory;
    if (get && SUCCEEDED(get(className.value, factory.GetAddressOf())))
        return As<T>(factory.Get(), iid);
    return {};
}
static bool Loaded(IUnknown *p)
{
    auto f = As<IFrameworkElement>(p, iid_IFrameworkElement);
    boolean value{};
    return f && SUCCEEDED(f->get_IsLoaded(&value)) && value;
}
static bool Named(IFrameworkElement *f, const wchar_t *name)
{
    HSTRING actual{};
    if (FAILED(f->get_Name(&actual)))
        return false;
    const wchar_t *p = WindowsGetStringRawBuffer(actual, nullptr);
    bool same = p && !wcscmp(p, name);
    WindowsDeleteString(actual);
    return same;
}
struct Targets
{
    bool needAddress{};
    ComPtr<IDependencyObject> bar, up, search, address, commands;
    int budget = 1600;
    void Visit(IVisualTreeHelperStatics *tree, IDependencyObject *node, bool inBar, int depth)
    {
        if (!node || --budget < 0 || depth > 65 || (bar && up && search && (!needAddress || address) && commands))
            return;
        if (!inBar)
        {
            int state = 0;
            auto visual = As<IUIElement>(node, iid_IUIElement);
            if (visual && SUCCEEDED(visual->get_Visibility(&state)) && state == 1)
                return;
        }
        auto framework = As<IFrameworkElement>(node, iid_IFrameworkElement);
        if (framework)
        {
            if (Named(framework.Get(), L"NavigationBarControlGrid") && As<IGrid>(node, iid_IGrid))
            {
                inBar = true;
                if (!bar)
                    bar = node;
            }
            if (inBar && Named(framework.Get(), L"upButton") && As<IAppBarButton>(node, iid_IAppBarButton))
                up = node;
            if (inBar && Named(framework.Get(), L"FileExplorerSearchBox") && As<IUIElement>(node, iid_IUIElement))
                search = node;
            if (inBar && needAddress && Named(framework.Get(), L"FileExplorerAddressBarGrid") &&
                As<IUIElement>(node, iid_IUIElement))
                address = node;
            if (inBar && Named(framework.Get(), L"NavigationCommands") && As<ICommandBar>(node, iid_ICommandBar))
                commands = node;
        }
        int count = 0;
        if (FAILED(tree->GetChildrenCount(node, &count)))
            return;
        for (int i = 0; i < count && budget > 0 && !(bar && up && search && (!needAddress || address) && commands); ++i)
        {
            ComPtr<IInspectable> child;
            if (SUCCEEDED(tree->GetChild(node, i, child.GetAddressOf())))
            {
                auto next = As<IDependencyObject>(child.Get(), iid_IDependencyObject);
                Visit(tree, next.Get(), inBar, depth + 1);
            }
        }
    }
};
static const wchar_t *const hidden =
    L"<Storyboard xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation'>"
    L"<ObjectAnimationUsingKeyFrames Storyboard.TargetProperty='Visibility' Duration='0:0:0'>"
    L"<DiscreteObjectKeyFrame KeyTime='0:0:0' Value='Collapsed'/></ObjectAnimationUsingKeyFrames></Storyboard>";
// An animation can be stopped without overwriting Explorer's binding, local value or theme resource.
struct Style
{
    ComPtr<IStoryboard> story;
    void Stop()
    {
        if (story)
            story->Stop();
        story.Reset();
    }
    bool Start(IDependencyObject *element, const wchar_t *markup)
    {
        if (story)
            return true;
        auto reader = Factory<IXamlReaderStatics>(L"Microsoft.UI.Xaml.Markup.XamlReader", iid_IXamlReaderStatics);
        auto statics =
            Factory<IStoryboardStatics>(L"Microsoft.UI.Xaml.Media.Animation.Storyboard", iid_IStoryboardStatics);
        if (!reader || !statics || !element)
            return false;
        StringRef xaml(markup);
        ComPtr<IInspectable> obj, children, first;
        if (FAILED(reader->Load(xaml.value, obj.GetAddressOf())))
            return false;
        auto sb = As<IStoryboard>(obj.Get(), iid_IStoryboard);
        if (!sb || FAILED(sb->get_Children(children.GetAddressOf())))
            return false;
        auto list = As<TimelineVector>(children.Get(), iid_TimelineVector);
        if (!list || FAILED(list->GetAt(0, first.GetAddressOf())))
            return false;
        auto timeline = As<ITimeline>(first.Get(), iid_ITimeline);
        if (!timeline || FAILED(statics->SetTarget(timeline.Get(), element)) || FAILED(sb->Begin()))
            return false;
        story = sb;
        return true;
    }
};

class ToolbarClick final : public RoutedEvent
{
    LONG refs = 1;
    HWND frame;
    FileAction action;
  public:
    ToolbarClick(HWND owner, FileAction command) : frame(owner), action(command) { InterlockedIncrement(&locks); }
    ~ToolbarClick() { InterlockedDecrement(&locks); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override
    {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (id != IID_IUnknown && id != iid_RoutedEvent) return E_NOINTERFACE;
        *out = static_cast<RoutedEvent *>(this);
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
    HRESULT STDMETHODCALLTYPE Invoke(IInspectable *, IInspectable *) override
    {
        AddRef();
        HWND owner = frame;
        FileAction command = action;
        RunFileAction(owner, command);
        Release();
        return S_OK;
    }
};

struct ModernToolbar
{
    struct Slot
    {
        ComPtr<ICommandBarElement> element;
        ComPtr<IButtonBase> button;
        ComPtr<CommandVector> vector;
        INT64 token{};
        bool listening{}, appended{};
    } slots[ToolbarCount];
    ComPtr<CommandVector> left, right;
    ComPtr<ObjectVector> children, columns;
    ComPtr<IControl> navigationButton;
    ComPtr<IInspectable> foreground, background;
    ComPtr<IUIElement> rightElement;
    ComPtr<IColumnDefinition> rightColumn;
    UINT32 rightColumnIndex{};
    bool childAdded{}, columnAdded{};
    ToolbarSettings applied{};
    ToolbarRetryGate retry{};
    HWND ownerFrame{};

    ~ModernToolbar() { AbandonToolbarOwner(ownerFrame, this); }

    // IndexOf can fail or report not found even while an element is still in
    // a WinUI collection. Check COM identity by enumeration before deciding
    // that it is safe to add another button.
    static bool Find(ObjectVector *vector, IInspectable *object, UINT32 &index, bool &found)
    {
        found = false;
        if (!vector || !object) return false;
        auto identity = As<IUnknown>(object, IID_IUnknown);
        if (!identity) return false;
        boolean match{};
        if (SUCCEEDED(vector->IndexOf(object, &index, &match)) && match)
        {
            ComPtr<IInspectable> candidate;
            if (FAILED(vector->GetAt(index, candidate.GetAddressOf())) || !candidate) return false;
            auto candidateIdentity = As<IUnknown>(candidate.Get(), IID_IUnknown);
            if (!candidateIdentity) return false;
            if (candidateIdentity.Get() == identity.Get())
            {
                found = true;
                return true;
            }
        }
        UINT32 size{};
        if (FAILED(vector->get_Size(&size)) || size > 4096) return false;
        for (UINT32 i = 0; i < size; ++i)
        {
            ComPtr<IInspectable> candidate;
            if (FAILED(vector->GetAt(i, candidate.GetAddressOf())) || !candidate) return false;
            auto candidateIdentity = As<IUnknown>(candidate.Get(), IID_IUnknown);
            if (!candidateIdentity) return false;
            if (candidateIdentity.Get() == identity.Get())
            {
                index = i;
                found = true;
                break;
            }
        }
        return true;
    }
    static bool Remove(ObjectVector *vector, IInspectable *object)
    {
        UINT32 index{}; bool found{};
        return Find(vector, object, index, found) && (!found || SUCCEEDED(vector->RemoveAt(index)));
    }
    bool Stop()
    {
        bool allRemoved = true;
        for (auto &slot : slots)
        {
            if (slot.appended && !Remove(slot.vector.Get(), slot.element.Get()))
            {
                allRemoved = false;
                continue;
            }
            slot.appended = false;
            if (slot.listening && slot.button) slot.button->remove_Click(slot.token);
            slot.listening = false;
            slot.vector.Reset(); slot.button.Reset(); slot.element.Reset();
        }
        applied = {};
        // Keep references and ownership while removal is uncertain. Rebuilding
        // at this point can leave an old button visible beside the new one.
        if (!allRemoved) return false;
        if (childAdded && !Remove(children.Get(), rightElement.Get())) return false;
        childAdded = false;
        // Remove the added column only when it is still last; removing a middle column
        // could change the meaning of Explorer's own attached Grid.Column values.
        if (columnAdded)
        {
            UINT32 index{}, count{}; bool found{};
            if (!Find(columns.Get(), rightColumn.Get(), index, found)) return false;
            if (found && (FAILED(columns->get_Size(&count)) || index + 1 != count ||
                          FAILED(columns->RemoveAt(index)))) return false;
        }
        columnAdded = false;
        left.Reset(); right.Reset();
        navigationButton.Reset(); foreground.Reset(); background.Reset();
        rightElement.Reset(); rightColumn.Reset(); children.Reset(); columns.Reset();
        ReleaseToolbarOwner(ownerFrame, this);
        ownerFrame = {};
        return true;
    }
    bool Present(const ToolbarSettings &settings) const
    {
        if (!settings.enabled || settings != applied) return false;
        if (settings.enabled & settings.right)
        {
            UINT32 index{}; bool found{};
            if (!Find(children.Get(), rightElement.Get(), index, found) || !found)
                return false;
            found = false;
            if (!Find(columns.Get(), rightColumn.Get(), index, found) || !found || index != rightColumnIndex) return false;
        }
        for (unsigned i = 0; i < ToolbarCount; ++i)
        {
            if (!(settings.enabled & (1u << i))) continue;
            const Slot &slot = slots[i];
            UINT32 index{}; bool found{};
            if (!slot.appended || !slot.vector || !slot.element ||
                !Find(slot.vector.Get(), slot.element.Get(), index, found) || !found) return false;
        }
        return true;
    }
    static std::wstring Escape(const std::wstring &value)
    {
        std::wstring out;
        for (wchar_t c : value)
        {
            switch (c)
            {
            case L'&': out += L"&amp;"; break;
            case L'\'': out += L"&apos;"; break;
            case L'<': out += L"&lt;"; break;
            case L'>': out += L"&gt;"; break;
            case L'\"': out += L"&quot;"; break;
            default: out += c; break;
            }
        }
        return out;
    }
    static std::wstring Markup(unsigned i, bool altBackground)
    {
        static const wchar_t *const labels[] = {L"Copy", L"Paste", L"Cut", L"Delete", L"Rename", L"Refresh", L"New folder"};
        static const wchar_t glyphs[] = {0xE8C8,0xE77F,0xE8C6,0xE74D,0xE8AC,0xE72C,0xE8F4};
        std::wstring result = L"<AppBarButton xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' LabelPosition='Collapsed' AutomationProperties.Name='";
        result += labels[i];
        result += L"' ToolTipService.ToolTip='";
        result += labels[i];
        result += L"'>";
        if (altBackground)
        {
            // Folder-style hover and press brushes; if these resources are not
            // available, Start falls back to the original button template.
            result += L"<AppBarButton.Style><Style TargetType='AppBarButton'>"
                      L"<Setter Property='Template'><Setter.Value><ControlTemplate TargetType='AppBarButton'>"
                      L"<Grid MinWidth='32' MinHeight='32' Background='Transparent'>"
                      L"<VisualStateManager.VisualStateGroups><VisualStateGroup x:Name='CommonStates' xmlns:x='http://schemas.microsoft.com/winfx/2006/xaml'>"
                      L"<VisualState x:Name='Normal'/><VisualState x:Name='PointerOver'><VisualState.Setters>"
                      L"<Setter Target='AltBackground.Background' Value='{ThemeResource ListViewItemBackgroundPointerOver}'/>"
                      L"</VisualState.Setters></VisualState><VisualState x:Name='Pressed'><VisualState.Setters>"
                      L"<Setter Target='AltBackground.Background' Value='{ThemeResource ListViewItemBackgroundPressed}'/>"
                      L"</VisualState.Setters></VisualState><VisualState x:Name='Disabled'/></VisualStateGroup>"
                      L"</VisualStateManager.VisualStateGroups>"
                      L"<Border x:Name='AltBackground' xmlns:x='http://schemas.microsoft.com/winfx/2006/xaml' Background='{TemplateBinding Background}' CornerRadius='4'/>"
                      L"<ContentPresenter Content='{TemplateBinding Icon}' Foreground='{TemplateBinding Foreground}' HorizontalAlignment='Center' VerticalAlignment='Center'/>"
                      L"</Grid></ControlTemplate></Setter.Value></Setter></Style></AppBarButton.Style>";
        }
        result += L"<AppBarButton.Icon>";
        std::wstring path = ReadToolbarIcon(i, false), uri = ReadToolbarIcon(i, true);
        DWORD attr = path.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(path.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY) && !uri.empty())
        {
            result += L"<ImageIcon Width='16' Height='16'><ImageIcon.Source><BitmapImage UriSource='";
            result += Escape(uri);
            result += L"'/></ImageIcon.Source></ImageIcon>";
        }
        else
        {
            // FontIcon defaults to Windows' symbol theme font (Fluent on
            // Windows 11, MDL2 on older systems) and inherits theme colors.
            result += L"<FontIcon Glyph='";
            result += glyphs[i];
            result += L"' FontSize='16' Width='16' Height='16'/>";
        }
        result += L"</AppBarButton.Icon></AppBarButton>";
        return result;
    }
    bool PrepareRight(IDependencyObject *bar, IXamlReaderStatics *reader)
    {
        auto grid = As<IGrid>(bar, iid_IGrid);
        auto panel = As<IPanel>(bar, iid_IPanel);
        auto gridStatics = Factory<IGridStatics>(L"Microsoft.UI.Xaml.Controls.Grid", iid_IGridStatics);
        ComPtr<IInspectable> defs, kids, objColumn, objBar, collection;
        if (!grid || !panel || !gridStatics ||
            FAILED(grid->get_ColumnDefinitions(defs.GetAddressOf())) ||
            FAILED(panel->get_Children(kids.GetAddressOf()))) return false;
        columns = As<ObjectVector>(defs.Get(), iid_ColumnVector);
        children = As<ObjectVector>(kids.Get(), iid_ElementVector);
        UINT32 count{};
        if (!columns || !children || FAILED(columns->get_Size(&count)) || count == 0 || count > 1000) return false;
        StringRef columnXaml(L"<ColumnDefinition xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' Width='Auto'/>");
        StringRef barXaml(L"<CommandBar xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' DefaultLabelPosition='Collapsed' HorizontalAlignment='Right' Margin='0,0,8,0' Background='Transparent' IsDynamicOverflowEnabled='True' OverflowButtonVisibility='Auto'/>");
        if (FAILED(reader->Load(columnXaml.value, objColumn.GetAddressOf())) ||
            FAILED(reader->Load(barXaml.value, objBar.GetAddressOf()))) return false;
        rightColumn = As<IColumnDefinition>(objColumn.Get(), iid_IColumnDefinition);
        rightElement = As<IUIElement>(objBar.Get(), iid_IUIElement);
        auto command = As<ICommandBar>(objBar.Get(), iid_ICommandBar);
        if (!rightColumn || !rightElement || !command ||
            FAILED(command->get_PrimaryCommands(collection.GetAddressOf()))) return false;
        right = As<CommandVector>(collection.Get(), iid_CommandVector);
        if (!right) return false;
        // A failed WinUI call can still have changed its collection during
        // re-entrant layout. Record ownership before each mutation so Stop()
        // verifies and removes anything already inserted.
        columnAdded = true;
        rightColumnIndex = count;
        if (FAILED(columns->Append(rightColumn.Get()))) return false;
        if (FAILED(gridStatics->SetColumn(rightElement.Get(), static_cast<int>(count)))) return false;
        childAdded = true;
        if (FAILED(children->Append(rightElement.Get()))) return false;
        return true;
    }
    // Read Explorer's actual navigation colors when its buttons are exposed.
    // Keep the ordinary command-button template so the glyphs stay distinct.
    static ComPtr<IControl> NavigationButton(IDependencyObject *target)
    {
        auto bar = As<ICommandBar>(target, iid_ICommandBar);
        ComPtr<IInspectable> collection;
        if (!bar || FAILED(bar->get_PrimaryCommands(collection.GetAddressOf()))) return {};
        auto vector = As<CommandVector>(collection.Get(), iid_CommandVector);
        UINT32 count{};
        if (!vector || FAILED(vector->get_Size(&count)) || count > 128) return {};
        ComPtr<IControl> fallback;
        for (UINT32 i = 0; i < count; ++i)
        {
            ComPtr<IInspectable> item;
            if (FAILED(vector->GetAt(i, item.GetAddressOf())) || !item ||
                !As<IAppBarButton>(item.Get(), iid_IAppBarButton)) continue;
            auto element = As<IFrameworkElement>(item.Get(), iid_IFrameworkElement);
            if (!element || (!Named(element.Get(), L"backButton") &&
                             !Named(element.Get(), L"forwardButton") &&
                             !Named(element.Get(), L"upButton"))) continue;
            auto control = As<IControl>(item.Get(), iid_IControl);
            if (!control) continue;
            if (Named(element.Get(), L"backButton")) return control;
            if (!fallback) fallback = control;
        }
        return fallback;
    }
    static bool SameObject(IInspectable *a, IInspectable *b)
    {
        if (!a || !b) return a == b;
        auto first = As<IUnknown>(a, IID_IUnknown), second = As<IUnknown>(b, IID_IUnknown);
        return first && second && first.Get() == second.Get();
    }
    void SyncAppearance()
    {
        if (!navigationButton) return;
        ComPtr<IInspectable> nextForeground, nextBackground;
        bool haveForeground = SUCCEEDED(navigationButton->get_Foreground(nextForeground.GetAddressOf()));
        bool haveBackground = SUCCEEDED(navigationButton->get_Background(nextBackground.GetAddressOf()));
        bool changeForeground = haveForeground && !SameObject(foreground.Get(), nextForeground.Get());
        bool changeBackground = haveBackground && !SameObject(background.Get(), nextBackground.Get());
        if (!changeForeground && !changeBackground) return;
        bool foregroundApplied = true, backgroundApplied = true;
        for (auto &slot : slots)
        {
            if (!slot.appended || !slot.element) continue;
            auto control = As<IControl>(slot.element.Get(), iid_IControl);
            if (!control) { foregroundApplied = backgroundApplied = false; continue; }
            if (changeForeground && FAILED(control->put_Foreground(nextForeground.Get()))) foregroundApplied = false;
            if (changeBackground && FAILED(control->put_Background(nextBackground.Get()))) backgroundApplied = false;
        }
        if (changeForeground && foregroundApplied) foreground = nextForeground;
        if (changeBackground && backgroundApplied) background = nextBackground;
    }
    bool Start(HWND frame, IDependencyObject *target, IDependencyObject *bar, const ToolbarSettings &settings)
    {
        if (Present(settings)) { SyncAppearance(); retry.Succeeded(); return true; }
        ULONGLONG now = GetTickCount64();
        if (!retry.Allow(settings, bar, now)) return false;
        retry.Beginning(now);
        if (!Stop()) { retry.Failed(now); return false; }
        if (!settings.enabled || !bar) return Fail(now);
        if (!ClaimToolbarOwner(frame, this)) return Fail(now);
        ownerFrame = frame;
        auto reader = Factory<IXamlReaderStatics>(L"Microsoft.UI.Xaml.Markup.XamlReader", iid_IXamlReaderStatics);
        if (!reader) return Fail(now);
        navigationButton = NavigationButton(target);
        if (settings.enabled & ~settings.right)
        {
            auto commandBar = As<ICommandBar>(target, iid_ICommandBar);
            ComPtr<IInspectable> collection;
            if (!commandBar || FAILED(commandBar->get_PrimaryCommands(collection.GetAddressOf()))) return Fail(now);
            left = As<CommandVector>(collection.Get(), iid_CommandVector);
            if (!left) return Fail(now);
        }
        if ((settings.enabled & settings.right) && !PrepareRight(bar, reader.Get())) return Fail(now);
        static const FileAction actions[] = {FileAction::Copy, FileAction::Paste, FileAction::Cut, FileAction::Delete,
                                             FileAction::Rename, FileAction::Refresh, FileAction::NewFolder};
        for (unsigned i = 0; i < ToolbarCount; ++i)
        {
            if (!(settings.enabled & (1u << i))) continue;
            std::wstring markup = Markup(i, settings.altBackground);
            StringRef xaml(markup.c_str());
            ComPtr<IInspectable> object;
            HRESULT loaded = reader->Load(xaml.value, object.GetAddressOf());
            if (FAILED(loaded) && settings.altBackground)
            {
                object.Reset();
                std::wstring fallback = Markup(i, false);
                StringRef fallbackXaml(fallback.c_str());
                loaded = reader->Load(fallbackXaml.value, object.GetAddressOf());
            }
            if (FAILED(loaded)) return Fail(now);
            slots[i].element = As<ICommandBarElement>(object.Get(), iid_ICommandBarElement);
            slots[i].button = As<IButtonBase>(object.Get(), iid_IButtonBase);
            slots[i].vector = (settings.right & (1u << i)) ? right : left;
            ComPtr<ToolbarClick> listener;
            listener.Attach(new (std::nothrow) ToolbarClick(frame, actions[i]));
            if (!slots[i].element || !slots[i].button || !slots[i].vector || !listener ||
                FAILED(slots[i].button->add_Click(listener.Get(), &slots[i].token))) return Fail(now);
            slots[i].listening = true;
            slots[i].appended = true;
            if (FAILED(slots[i].vector->Append(slots[i].element.Get()))) return Fail(now);
        }
        applied = settings;
        SyncAppearance();
        retry.Succeeded();
        return true;
    }
    bool Fail(ULONGLONG now)
    {
        Stop();
        retry.Failed(now);
        return false;
    }
};
struct Modern;
class FocusListener final : public FocusEvent
{
    LONG refs = 1;

  public:
    Modern *owner;
    explicit FocusListener(Modern *value) : owner(value)
    {
        InterlockedIncrement(&locks);
    }
    ~FocusListener()
    {
        InterlockedDecrement(&locks);
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override
    {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (id != IID_IUnknown && id != iid_FocusEvent)
            return E_NOINTERFACE;
        *out = static_cast<FocusEvent *>(this);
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
    HRESULT STDMETHODCALLTYPE Invoke(IInspectable *, IInspectable *) override;
};
struct Modern
{
    HWND frame{};
    DWORD thread{}, flags{};
    bool attached{}, visiting{};
    ComPtr<IFocusManagerStatics> focus;
    ComPtr<FocusListener> listener;
    INT64 token{};
    ComPtr<IXamlRoot> root;
    ComPtr<IInspectable> pendingFocus;
    ComPtr<IDependencyObject> bar, button, search, address, commands;
    Style hide, hideSearch, hideAddress;
    ModernToolbar toolbar;
    ULONGLONG lastScan{};
    void Stop()
    {
        toolbar.Stop();
        hide.Stop();
        hideSearch.Stop();
        hideAddress.Stop();
        button.Reset();
        search.Reset();
        address.Reset();
        commands.Reset();
        bar.Reset();
        root.Reset();
    }
    void Discover(IInspectable *element)
    {
        if (!element || visiting || GetCurrentThreadId() != thread || !flags)
            return;
        HWND current = GetFocus();
        if ((current ? GetAncestor(current, GA_ROOT) : GetForegroundWindow()) != frame)
            return;
        auto ui = As<IUIElement>(element, iid_IUIElement);
        ComPtr<IInspectable> r;
        if (!ui || FAILED(ui->get_XamlRoot(r.GetAddressOf())))
            return;
        auto candidate = As<IXamlRoot>(r.Get(), iid_IXamlRoot);
        if (!candidate)
            return;
        ToolbarSettings toolbarSettings = (flags & FileToolbarFlag) ? ReadToolbarSettings() : ToolbarSettings{};
        bool needsLeft = (toolbarSettings.enabled & ~toolbarSettings.right & ToolbarMask) != 0;
        if (candidate.Get() == root.Get() && Loaded(bar.Get()) && (!(flags & HideUp) || Loaded(button.Get())) &&
            (!(flags & HideSearch) || Loaded(search.Get())) &&
            (!(flags & HideAddress) || Loaded(address.Get())) &&
            (!(flags & FileToolbarFlag) || !needsLeft || Loaded(commands.Get())))
            return;
        ULONGLONG now = GetTickCount64();
        if (lastScan && now - lastScan < 100u)
            return;
        lastScan = now;
        auto tree = Factory<IVisualTreeHelperStatics>(L"Microsoft.UI.Xaml.Media.VisualTreeHelper",
                                                      iid_IVisualTreeHelperStatics);
        ComPtr<IInspectable> content;
        if (!tree || FAILED(candidate->get_Content(content.GetAddressOf())))
            return;
        auto start = As<IDependencyObject>(content.Get(), iid_IDependencyObject);
        Targets targets;
        targets.needAddress = (flags & HideAddress) != 0;
        visiting = true;
        targets.Visit(tree.Get(), start.Get(), false, 0);
        visiting = false;
        if (!targets.bar)
            return;
        if (bar.Get() != targets.bar.Get() || commands.Get() != targets.commands.Get())
        {
            toolbar.retry.Reset();
            Stop();
        }
        else
        {
            if (button.Get() != targets.up.Get()) hide.Stop();
            if (search.Get() != targets.search.Get()) hideSearch.Stop();
            if (address.Get() != targets.address.Get()) hideAddress.Stop();
        }
        root = candidate;
        bar = targets.bar;
        button = targets.up;
        search = targets.search;
        address = targets.address;
        commands = targets.commands;
    }
    void Update(DWORD next)
    {
        flags = next;
        ToolbarSettings toolbarSettings = (flags & FileToolbarFlag) ? ReadToolbarSettings() : ToolbarSettings{};
        bool needsLeft = (toolbarSettings.enabled & ~toolbarSettings.right & ToolbarMask) != 0;
        if (!(flags & HideUp))
            hide.Stop();
        if (!(flags & HideSearch))
            hideSearch.Stop();
        if (!(flags & HideAddress))
            hideAddress.Stop();
        if (!(flags & FileToolbarFlag))
            toolbar.Stop();
        if (!flags)
        {
            pendingFocus.Reset();
            Stop();
            return;
        }
        if (pendingFocus)
        {
            ComPtr<IInspectable> item;
            item.Swap(pendingFocus);
            Discover(item.Get());
        }
        if (bar && !Loaded(bar.Get()))
            Stop();
        if (!bar || ((flags & HideUp) && !Loaded(button.Get())) || ((flags & HideSearch) && !Loaded(search.Get())) ||
            ((flags & HideAddress) && !Loaded(address.Get())) ||
            ((flags & FileToolbarFlag) && needsLeft && !Loaded(commands.Get())))
        {
            ComPtr<IInspectable> current;
            if (focus && SUCCEEDED(focus->GetFocusedElement(current.GetAddressOf())))
                Discover(current.Get());
            // A template can be replaced while focus is in the Win32 folder view.
            if (root && (!bar || ((flags & HideUp) && !button) || ((flags & HideSearch) && !search) ||
                         ((flags & HideAddress) && !address) ||
                         ((flags & FileToolbarFlag) && needsLeft && !commands)))
            {
                ComPtr<IInspectable> content;
                if (SUCCEEDED(root->get_Content(content.GetAddressOf())))
                    Discover(content.Get());
            }
        }
        if ((flags & HideUp) && !button)
            hide.Stop();
        if ((flags & HideUp) && button)
            hide.Start(button.Get(), hidden);
        if ((flags & HideSearch) && !search)
            hideSearch.Stop();
        if ((flags & HideSearch) && search)
            hideSearch.Start(search.Get(), hidden);
        if ((flags & HideAddress) && !address)
            hideAddress.Stop();
        if ((flags & HideAddress) && address)
            hideAddress.Start(address.Get(), hidden);
        if ((flags & FileToolbarFlag) && bar)
            toolbar.Start(frame, commands.Get(), bar.Get(), toolbarSettings);
        else toolbar.Stop();
    }
};
HRESULT FocusListener::Invoke(IInspectable *, IInspectable *args)
{
    if (!owner || GetCurrentThreadId() != owner->thread)
        return S_OK;
    auto focusArgs = As<IFocusManagerGotFocusEventArgs>(args, iid_IFocusManagerGotFocusEventArgs);
    ComPtr<IInspectable> item;
    if (focusArgs && SUCCEEDED(focusArgs->get_NewFocusedElement(item.GetAddressOf())) && owner)
    {
        HWND focus = GetFocus();
        if ((focus ? GetAncestor(focus, GA_ROOT) : GetForegroundWindow()) == owner->frame)
        {
            owner->pendingFocus = item;
            RequestFrameUpdate(owner->frame);
        }
    }
    return S_OK;
}
Modern *AttachModern(HWND frame)
{
    auto focus = Factory<IFocusManagerStatics>(L"Microsoft.UI.Xaml.Input.FocusManager", iid_IFocusManagerStatics);
    if (!focus)
        return nullptr;
    Modern *m = new (std::nothrow) Modern{};
    if (!m)
        return nullptr;
    m->frame = frame;
    m->thread = GetCurrentThreadId();
    m->flags = Options() & (HideUp | HideSearch | HideAddress);
    m->focus = focus;
    m->listener.Attach(new (std::nothrow) FocusListener(m));
    if (!m->listener || FAILED(focus->add_GotFocus(m->listener.Get(), &m->token)))
    {
        delete m;
        return nullptr;
    }
    m->attached = true;
    return m;
}
void ApplyModern(Modern *m, DWORD flags)
{
    if (m)
        m->Update(flags & (HideUp | HideSearch | HideAddress));
}
DWORD ModernApplied(Modern *m)
{
    if (!m)
        return 0;
    DWORD result = 0;
    auto ui = As<IUIElement>(m->button.Get(), iid_IUIElement);
    int visible{};
    if (m->hide.story && ui && SUCCEEDED(ui->get_Visibility(&visible)) && visible == 1)
        result |= HideUp;
    ui = As<IUIElement>(m->search.Get(), iid_IUIElement);
    if (m->hideSearch.story && ui && SUCCEEDED(ui->get_Visibility(&visible)) && visible == 1)
        result |= HideSearch;
    ui = As<IUIElement>(m->address.Get(), iid_IUIElement);
    if (m->hideAddress.story && ui && SUCCEEDED(ui->get_Visibility(&visible)) && visible == 1)
        result |= HideAddress;
    if (m->toolbar.Present(ReadToolbarSettings())) result |= FileToolbarFlag;
    return result;
}
void DetachModern(Modern *m)
{
    if (!m)
        return;
    m->listener->owner = nullptr;
    if (m->attached)
        m->focus->remove_GotFocus(m->token);
    m->Stop();
    delete m;
}
} // namespace TharaNav
