#include "FileActions.h"
#include <shlobj.h>
#include <shlguid.h>
#include <servprov.h>
#include <exdisp.h>
#include <wrl/client.h>
#include <vector>

namespace TharaNav
{
using Microsoft::WRL::ComPtr;
namespace
{
HRESULT ActiveView(IShellBrowser *browser, HWND frame, ComPtr<IShellView> &view, bool requireForeground = true)
{
    if (!browser || !frame || !IsWindow(frame) || (requireForeground && GetForegroundWindow() != frame))
        return E_ACCESSDENIED;
    HRESULT hr = browser->QueryActiveShellView(view.GetAddressOf());
    if (FAILED(hr) || !view) return FAILED(hr) ? hr : E_NOINTERFACE;
    HWND viewWindow{};
    hr = view->GetWindow(&viewWindow);
    if (FAILED(hr) || !viewWindow || !IsWindow(viewWindow) || !IsWindowVisible(viewWindow) ||
        GetAncestor(viewWindow, GA_ROOT) != frame)
        return E_ACCESSDENIED;
    return S_OK;
}
bool FileSystemFolder(IShellFolder *folder)
{
    ComPtr<IPersistFolder2> persist;
    if (!folder || FAILED(folder->QueryInterface(IID_IPersistFolder2, reinterpret_cast<void **>(persist.GetAddressOf()))) ||
        !persist) return false;
    PIDLIST_ABSOLUTE pidl{};
    if (FAILED(persist->GetCurFolder(&pidl)) || !pidl) return false;
    wchar_t path[MAX_PATH]{};
    bool valid = SHGetPathFromIDListW(pidl, path) != FALSE;
    CoTaskMemFree(pidl);
    return valid;
}
HRESULT InvokeMenu(IContextMenu *menu, HWND frame, const char *verb)
{
    if (!menu) return E_NOINTERFACE;
    HMENU popup = CreatePopupMenu();
    if (!popup) return E_OUTOFMEMORY;
    HRESULT hr = menu->QueryContextMenu(popup, 0, 1, 0x7fff, CMF_NORMAL);
    if (SUCCEEDED(hr))
    {
        CMINVOKECOMMANDINFO call{};
        call.cbSize = sizeof(call);
        call.hwnd = frame;
        call.lpVerb = verb;
        call.nShow = SW_SHOWNORMAL;
        hr = menu->InvokeCommand(&call);
    }
    DestroyMenu(popup);
    return hr;
}

// Keep this state per Explorer window, and compare folder identity rather than
// paths so navigation to virtual folders also resets the selection cycle.
HRESULT CycleSelection(IFolderView2 *folder, SelectionCycle *cycle)
{
    if (!folder || !cycle) return E_INVALIDARG;
    ComPtr<IPersistFolder2> persist;
    if (FAILED(folder->GetFolder(IID_IPersistFolder2, reinterpret_cast<void **>(persist.GetAddressOf()))) || !persist)
        return E_NOINTERFACE;
    PIDLIST_ABSOLUTE current{};
    HRESULT hr = persist->GetCurFolder(&current);
    if (FAILED(hr) || !current) return FAILED(hr) ? hr : E_FAIL;
    bool invert = cycle->folder && ILIsEqual(cycle->folder, current) && cycle->invertNext;

    ComPtr<IEnumIDList> all;
    hr = folder->Items(SVGIO_ALLVIEW, IID_IEnumIDList, reinterpret_cast<void **>(all.GetAddressOf()));
    if (FAILED(hr) || !all) { CoTaskMemFree(current); return FAILED(hr) ? hr : E_FAIL; }
    std::vector<PCUITEMID_CHILD> select, deselect;
    PITEMID_CHILD child{};
    ULONG fetched{};
    while ((hr = all->Next(1, &child, &fetched)) == S_OK && fetched == 1 && child)
    {
        DWORD state{};
        if (invert && FAILED(hr = folder->GetSelectionState(child, &state)))
        { CoTaskMemFree(child); break; }
        ((invert && (state & SVSI_SELECT)) ? deselect : select).push_back(child);
        child = nullptr;
    }
    if (SUCCEEDED(hr))
    {
        hr = S_OK;
        if (!deselect.empty()) hr = folder->SelectAndPositionItems(static_cast<UINT>(deselect.size()),
            deselect.data(), nullptr, SVSI_DESELECT);
        if (SUCCEEDED(hr) && !select.empty()) hr = folder->SelectAndPositionItems(static_cast<UINT>(select.size()),
            select.data(), nullptr, SVSI_SELECT);
    }
    for (auto item : select) CoTaskMemFree(const_cast<PITEMID_CHILD>(item));
    for (auto item : deselect) CoTaskMemFree(const_cast<PITEMID_CHILD>(item));
    if (SUCCEEDED(hr))
    {
        CoTaskMemFree(cycle->folder);
        cycle->folder = current;
        cycle->invertNext = !invert;
    }
    else CoTaskMemFree(current);
    return hr;
}

HRESULT CycleViewMode(IFolderView2 *folder)
{
    FOLDERVIEWMODE mode{};
    int size{};
    HRESULT hr = folder->GetViewModeAndIconSize(&mode, &size);
    if (FAILED(hr)) return hr;
    struct Choice { FOLDERVIEWMODE mode; int size; };
    static const Choice choices[] = {{FVM_DETAILS, -1}, {FVM_LIST, -1}, {FVM_SMALLICON, -1},
        {FVM_ICON, 48}, {FVM_ICON, 96}, {FVM_ICON, 256}, {FVM_TILE, -1}, {FVM_CONTENT, -1}};
    unsigned current = 0;
    bool found = false;
    for (unsigned i = 0; i < sizeof(choices) / sizeof(choices[0]); ++i)
    {
        if (choices[i].mode != mode) continue;
        if (mode == FVM_ICON && ((size < 72 && i != 3) || (size >= 72 && size < 160 && i != 4) ||
                                 (size >= 160 && i != 5))) continue;
        current = i; found = true; break;
    }
    unsigned start = found ? (current + 1) % (sizeof(choices) / sizeof(choices[0])) : 0;
    for (unsigned i = 0; i < sizeof(choices) / sizeof(choices[0]); ++i)
    {
        const auto &next = choices[(start + i) % (sizeof(choices) / sizeof(choices[0]))];
        hr = folder->SetViewModeAndIconSize(next.mode, next.size);
        if (SUCCEEDED(hr)) return hr;
    }
    return hr;
}
}

DWORD QueryFileActionState(IShellBrowser *browser, HWND frame, DWORD requested)
{
    auto bit = [](FileAction action) { return 1u << static_cast<unsigned>(action); };
    ComPtr<IShellView> view;
    if (FAILED(ActiveView(browser, frame, view, false)) || !view) return 0;
    DWORD available = bit(FileAction::Refresh);
    ComPtr<IFolderView2> folder;
    if (FAILED(view->QueryInterface(IID_IFolderView2, reinterpret_cast<void **>(folder.GetAddressOf()))) || !folder)
        return available & requested;

    int count{};
    if (SUCCEEDED(folder->ItemCount(SVGIO_ALLVIEW, &count)) && count > 0) available |= bit(FileAction::Selection);
    FOLDERVIEWMODE mode{}; int size{};
    if (SUCCEEDED(folder->GetViewModeAndIconSize(&mode, &size))) available |= bit(FileAction::ViewMode);
    if (SUCCEEDED(folder->ItemCount(SVGIO_SELECTION, &count)) && count > 0)
    {
        ComPtr<IShellItemArray> items;
        DWORD captured{}; SFGAOF allowed{};
        SFGAOF flags = SFGAO_CANCOPY | SFGAO_CANMOVE | SFGAO_CANDELETE | SFGAO_CANRENAME;
        if (SUCCEEDED(folder->GetSelection(FALSE, items.GetAddressOf())) && items &&
            SUCCEEDED(items->GetCount(&captured)) && captured == static_cast<DWORD>(count) &&
            SUCCEEDED(items->GetAttributes(SIATTRIBFLAGS_AND, flags, &allowed)))
        {
            if (allowed & SFGAO_CANCOPY) available |= bit(FileAction::Copy);
            if (allowed & SFGAO_CANMOVE) available |= bit(FileAction::Cut);
            if (allowed & SFGAO_CANDELETE) available |= bit(FileAction::Delete);
            if (count == 1 && (allowed & SFGAO_CANRENAME)) available |= bit(FileAction::Rename);
        }
    }
    ComPtr<IShellFolder> current;
    if (SUCCEEDED(folder->GetFolder(IID_IShellFolder, reinterpret_cast<void **>(current.GetAddressOf()))) &&
        current && FileSystemFolder(current.Get()))
    {
        available |= bit(FileAction::NewFolder);
        static UINT shellId = RegisterClipboardFormatW(CFSTR_SHELLIDLIST);
        static UINT fileA = RegisterClipboardFormatW(CFSTR_FILEDESCRIPTORA);
        static UINT fileW = RegisterClipboardFormatW(CFSTR_FILEDESCRIPTORW);
        if (IsClipboardFormatAvailable(CF_HDROP) || (shellId && IsClipboardFormatAvailable(shellId)) ||
            (fileA && IsClipboardFormatAvailable(fileA)) || (fileW && IsClipboardFormatAvailable(fileW)))
            available |= bit(FileAction::Paste);
    }
    return available & requested;
}

HRESULT ExecuteFileAction(IShellBrowser *browser, HWND frame, FileAction action, SelectionCycle *cycle)
{
    ComPtr<IShellView> view;
    ComPtr<IFolderView2> folder;
    HRESULT hr = ActiveView(browser, frame, view);
    if (FAILED(hr) || !view) return FAILED(hr) ? hr : E_NOINTERFACE;
    if (action == FileAction::GoBack || action == FileAction::GoForward)
    {
        UINT flags = (action == FileAction::GoBack ? SBSP_NAVIGATEBACK : SBSP_NAVIGATEFORWARD) | SBSP_SAMEBROWSER;
        hr = browser->BrowseObject(nullptr, flags);
        if (SUCCEEDED(hr)) return hr;
        ComPtr<IServiceProvider> services;
        ComPtr<IWebBrowser2> web;
        if (SUCCEEDED(browser->QueryInterface(IID_IServiceProvider, reinterpret_cast<void **>(services.GetAddressOf()))) &&
            services && SUCCEEDED(services->QueryService(SID_SWebBrowserApp, IID_IWebBrowser2,
                                                         reinterpret_cast<void **>(web.GetAddressOf()))) && web)
            return action == FileAction::GoBack ? web->GoBack() : web->GoForward();
        return hr;
    }
    if (action == FileAction::Refresh) return view->Refresh();
    hr = view->QueryInterface(IID_IFolderView2, reinterpret_cast<void **>(folder.GetAddressOf()));
    if (FAILED(hr) || !folder) return FAILED(hr) ? hr : E_NOINTERFACE;
    if (action == FileAction::Selection) return CycleSelection(folder.Get(), cycle);
    if (action == FileAction::ViewMode) return CycleViewMode(folder.Get());
    if (action == FileAction::Paste || action == FileAction::NewFolder)
    {
        ComPtr<IShellFolder> currentFolder;
        hr = folder->GetFolder(IID_IShellFolder, reinterpret_cast<void **>(currentFolder.GetAddressOf()));
        if (FAILED(hr) || !currentFolder || !FileSystemFolder(currentFolder.Get())) return E_ACCESSDENIED;
        ComPtr<IContextMenu> background;
        hr = currentFolder->CreateViewObject(frame, IID_IContextMenu, reinterpret_cast<void **>(background.GetAddressOf()));
        if (FAILED(hr) || !background) return FAILED(hr) ? hr : E_NOINTERFACE;
        return InvokeMenu(background.Get(), frame, action == FileAction::Paste ? "paste" : "NewFolder");
    }
    int count = 0;
    hr = folder->ItemCount(SVGIO_SELECTION, &count);
    if (FAILED(hr) || count < 1) return FAILED(hr) ? hr : E_ACCESSDENIED;
    ComPtr<IShellItemArray> items;
    hr = folder->GetSelection(FALSE, items.GetAddressOf());
    if (FAILED(hr) || !items) return FAILED(hr) ? hr : E_ACCESSDENIED;
    DWORD capturedCount = 0;
    hr = items->GetCount(&capturedCount);
    if (FAILED(hr) || capturedCount != static_cast<DWORD>(count)) return FAILED(hr) ? hr : E_ACCESSDENIED;
    SFGAOF allowed{};
    SFGAOF needed = action == FileAction::Copy ? SFGAO_CANCOPY : action == FileAction::Cut ? SFGAO_CANMOVE :
                    action == FileAction::Delete ? SFGAO_CANDELETE : SFGAO_CANRENAME;
    if (action != FileAction::Copy && action != FileAction::Cut && action != FileAction::Delete && action != FileAction::Rename)
        return E_INVALIDARG;
    hr = items->GetAttributes(SIATTRIBFLAGS_AND, needed, &allowed);
    if (FAILED(hr) || !(allowed & needed)) return FAILED(hr) ? hr : E_ACCESSDENIED;
    if (action == FileAction::Rename)
    {
        if (count != 1) return E_ACCESSDENIED;
        ComPtr<IShellItem> original, selected;
        ComPtr<IShellItemArray> current;
        DWORD currentCount{};
        int difference{};
        if (FAILED(items->GetItemAt(0, original.GetAddressOf())) || !original ||
            FAILED(folder->GetSelection(FALSE, current.GetAddressOf())) || !current ||
            FAILED(current->GetCount(&currentCount)) || currentCount != 1 ||
            FAILED(current->GetItemAt(0, selected.GetAddressOf())) || !selected ||
            FAILED(original->Compare(selected.Get(), SICHINT_CANONICAL, &difference)) || difference != 0)
            return E_ACCESSDENIED;
        return folder->DoRename();
    }
    ComPtr<IContextMenu> selection;
    hr = items->BindToHandler(nullptr, BHID_SFUIObject, IID_IContextMenu,
                              reinterpret_cast<void **>(selection.GetAddressOf()));
    if (FAILED(hr) || !selection) return FAILED(hr) ? hr : E_NOINTERFACE;
    return InvokeMenu(selection.Get(), frame, action == FileAction::Copy ? "copy" :
                                                action == FileAction::Cut ? "cut" : "delete");
}
} // namespace TharaNav
