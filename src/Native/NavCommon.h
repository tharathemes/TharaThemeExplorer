#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <wrl/client.h>
#include "FileActions.h"
#include "ToolbarSettings.h"
using Microsoft::WRL::ComPtr;

namespace TharaNav
{
constexpr DWORD HideUp = 1, HideSearch = 16, FileToolbarFlag = 64, CaptionLeftFlag = 128, HideAddress = 256,
                HideBack = 512, HideForward = 1024, HideHistory = 2048, TravelReorder = 4096, TallNavBarFlag = 8192,
                DetailsBottomFlag = 16384, NavGlassFlag = 32768;
constexpr wchar_t Settings[] = L"Software\\TharaThemeExplorer\\NavigationStyle";
constexpr wchar_t ToolbarOwnerProperty[] = L"TharaThemeExplorer.NavigationToolbar.FrameOwner.1";
// Explorer can create multiple helper objects for a single window. Only one
// toolbar controller may modify that window, including across DLL upgrades.
inline bool ClaimToolbarOwner(HWND frame, void *owner)
{
    if (!IsWindow(frame) || !owner) return false;
    HANDLE current = GetPropW(frame, ToolbarOwnerProperty);
    return current ? current == owner : SetPropW(frame, ToolbarOwnerProperty, owner) != FALSE;
}
inline void ReleaseToolbarOwner(HWND frame, void *owner)
{
    if (IsWindow(frame) && GetPropW(frame, ToolbarOwnerProperty) == owner)
        RemovePropW(frame, ToolbarOwnerProperty);
}
inline void AbandonToolbarOwner(HWND frame, void *owner)
{
    // The original controller is going away with a toolbar still present.
    // A reserved marker prevents allocator reuse of its old address from
    // accidentally granting ownership to another controller.
    if (IsWindow(frame) && GetPropW(frame, ToolbarOwnerProperty) == owner)
        SetPropW(frame, ToolbarOwnerProperty, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(1)));
}
extern LONG locks;
bool IsClass(HWND hwnd, const wchar_t *expected);
DWORD Options();
void RunFileAction(HWND frame, FileAction action, SelectionCycle *cycle = nullptr);

struct ClassicBand
{
    HWND rebar{}, up{};
    bool searchBand = false, addressBand = false;
    bool changed{};
    int FindIndex() const;
    bool Apply(bool hide);
    void Restore();
};
struct ClassicToolbar;
bool UpdateClassicToolbar(ClassicToolbar *&, HWND frame, HWND rebar, const ToolbarSettings &settings);
void StopClassicToolbar(ClassicToolbar *&);
void AbandonClassicToolbar(ClassicToolbar *&);
void SetClassicToolbarAvailability(ClassicToolbar *, DWORD available);
void InvalidateToolbarState(HWND frame);
struct Modern;
Modern *AttachModern(HWND frame);
void ApplyModern(Modern *, DWORD flags);
void RequestFrameUpdate(HWND frame);
void DetachModern(Modern *);
DWORD ModernApplied(Modern *);
} // namespace TharaNav
