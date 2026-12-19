#pragma once
#include <windows.h>
#include <shobjidl.h>

namespace TharaNav
{
enum class FileAction { Copy, Paste, Cut, Delete, Rename, Refresh, NewFolder, Selection, ViewMode, GoBack, GoForward };
struct SelectionCycle
{
    PIDLIST_ABSOLUTE folder{};
    bool invertNext{};
    SelectionCycle() = default;
    SelectionCycle(const SelectionCycle &) = delete;
    SelectionCycle &operator=(const SelectionCycle &) = delete;
    ~SelectionCycle() { CoTaskMemFree(folder); }
};
// All calls must run on the owning Explorer window's UI thread.
HRESULT ExecuteFileAction(IShellBrowser *browser, HWND frame, FileAction action, SelectionCycle *cycle = nullptr);
DWORD QueryFileActionState(IShellBrowser *browser, HWND frame, DWORD requested);
}
