#include "NavCommon.h"

namespace TharaNav
{
int ClassicBand::FindIndex() const
{
    const wchar_t *expected = searchBand ? L"UniversalSearchBand" : addressBand ? L"Address Band Root" : L"UpBand";
    if (!IsClass(rebar, L"ReBarWindow32") || !IsClass(up, expected) ||
        GetParent(up) != rebar)
        return -1;
    DWORD pid{};
    if (GetWindowThreadProcessId(rebar, &pid) != GetCurrentThreadId() || pid != GetCurrentProcessId())
        return -1;
    int count = static_cast<int>(SendMessageW(rebar, RB_GETBANDCOUNT, 0, 0));
    for (int i = 0; i < count && i < 128; ++i)
    {
        REBARBANDINFOW info{};
        info.cbSize = sizeof(info);
        info.fMask = RBBIM_CHILD;
        if (SendMessageW(rebar, RB_GETBANDINFOW, i, reinterpret_cast<LPARAM>(&info)) && info.hwndChild == up)
            return i;
    }
    return -1;
}
bool ClassicBand::Apply(bool hide)
{
    if (!hide && !changed)
        return true;
    int index = FindIndex();
    if (index < 0)
        return false;
    REBARBANDINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = RBBIM_STYLE;
    if (!SendMessageW(rebar, RB_GETBANDINFOW, index, reinterpret_cast<LPARAM>(&info)))
        return false;
    if (!!(info.fStyle & RBBS_HIDDEN) == hide)
    {
        if (!hide)
            changed = false;
        return true;
    }
    if (!SendMessageW(rebar, RB_SHOWBAND, index, hide ? FALSE : TRUE))
        return false;
    changed = hide;
    if (!SendMessageW(rebar, RB_GETBANDINFOW, index, reinterpret_cast<LPARAM>(&info)))
        return false;
    return !!(info.fStyle & RBBS_HIDDEN) == hide;
}
void ClassicBand::Restore()
{
    if (changed)
        Apply(false);
}
} // namespace TharaNav
