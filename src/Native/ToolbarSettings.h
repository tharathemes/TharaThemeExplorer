#pragma once
#include <windows.h>
#include <string>
namespace TharaNav {
constexpr unsigned ToolbarCount = 9;
constexpr unsigned FullToolbarCount = ToolbarCount + 2;
constexpr unsigned SpacerCount = 8;
constexpr unsigned LayoutOrderCount = FullToolbarCount + SpacerCount;
constexpr DWORD ToolbarMask = (1u << ToolbarCount) - 1;
constexpr DWORD FullToolbarMask = (1u << FullToolbarCount) - 1;
constexpr DWORD SpacerMask = (1u << SpacerCount) - 1;
struct ToolbarSettings {
    DWORD enabled{}, right{}, revision{};
    bool altBackground{};
    DWORD left{};
    bool customColor{};
    COLORREF iconColor{};
    unsigned char order[ToolbarCount] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    unsigned char travelPos[2] = {0, 0}; // 0=Left, 1=Middle, 2=Right for Back and Forward.
    unsigned char fullOrder[FullToolbarCount] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    DWORD travelMask{}; // Bit 0 = Back hosted in ClassicToolbar, Bit 1 = Forward hosted.
    DWORD spacerEnabled{}, spacerLeft{}, spacerRight{};
    unsigned char layoutOrder[LayoutOrderCount] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18};
    bool operator==(const ToolbarSettings &other) const {
        if (enabled != other.enabled || right != other.right || revision != other.revision ||
            altBackground != other.altBackground || left != other.left || customColor != other.customColor ||
            iconColor != other.iconColor || travelMask != other.travelMask ||
            spacerEnabled != other.spacerEnabled || spacerLeft != other.spacerLeft || spacerRight != other.spacerRight ||
            travelPos[0] != other.travelPos[0] || travelPos[1] != other.travelPos[1]) return false;
        for (unsigned i = 0; i < ToolbarCount; ++i) if (order[i] != other.order[i]) return false;
        for (unsigned i = 0; i < FullToolbarCount; ++i) if (fullOrder[i] != other.fullOrder[i]) return false;
        for (unsigned i = 0; i < LayoutOrderCount; ++i) if (layoutOrder[i] != other.layoutOrder[i]) return false;
        return true;
    }
    bool operator!=(const ToolbarSettings &other) const { return !(*this == other); }
};
// A rejected toolbar must not cause Explorer to rebuild it in a tight event loop.
struct ToolbarRetryGate {
    ToolbarSettings last{};
    const void *target{};
    ULONGLONG nextAttempt{};
    ULONGLONG lastAttempt{};
    unsigned failures{};
    bool initialized{}, attempted{}, successful{};
    bool Allow(const ToolbarSettings &settings, const void *control, ULONGLONG now)
    {
        if (!initialized || settings != last || control != target)
        {
            last = settings;
            target = control;
            nextAttempt = 0;
            failures = 0;
            initialized = true;
            successful = false;
        }
        return now >= nextAttempt && (!attempted || now - lastAttempt >= 250);
    }
    void Beginning(ULONGLONG now) { lastAttempt = now; attempted = true; }
    void Failed(ULONGLONG now)
    {
        successful = false;
        if (failures < 6) ++failures;
        unsigned shift = failures > 5 ? 5 : failures - 1;
        nextAttempt = now + (500ull << shift);
    }
    void Succeeded() { failures = 0; nextAttempt = 0; successful = true; }
    bool IsActive(const ToolbarSettings &settings, const void *control) const
    { return initialized && successful && !(settings != last) && control == target; }
    void Reset() { initialized = false; failures = 0; nextAttempt = 0; target = nullptr; successful = false; }
};
ToolbarSettings ReadToolbarSettings();
DWORD ReadTravelOrder();
std::wstring ReadToolbarIcon(unsigned index, bool uri);
}
