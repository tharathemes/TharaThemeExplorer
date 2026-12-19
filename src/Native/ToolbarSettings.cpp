#include "NavCommon.h"
#include <vector>
namespace TharaNav {
namespace {
const wchar_t *const keys[] = {
    L"Copy",L"Paste",L"Cut",L"Delete",L"Rename",L"Refresh",L"NewFolder",L"Selection",L"ViewMode",L"Back",L"Forward",
    L"Space1",L"Space2",L"Space3",L"Space4",L"Space5",L"Space6",L"Space7",L"Space8"
};
DWORD ReadNumber(const wchar_t *name, DWORD fallback) {
    DWORD value{}, bytes=sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER,Settings,name,RRF_RT_REG_DWORD,nullptr,&value,&bytes)==ERROR_SUCCESS ? value : fallback;
}
void ReadOrder(ToolbarSettings &value) {
    wchar_t data[512]{}; DWORD bytes = sizeof(data);
    if (RegGetValueW(HKEY_CURRENT_USER, Settings, L"ToolbarOrder", RRF_RT_REG_SZ, nullptr, data, &bytes) != ERROR_SUCCESS) return;
    bool used[ToolbarCount]{}; unsigned count = 0;
    std::wstring input(data); size_t start = 0;
    while (start <= input.size() && count < ToolbarCount) {
        size_t end = input.find(L',', start);
        std::wstring token = input.substr(start, end == std::wstring::npos ? end : end - start);
        size_t first = token.find_first_not_of(L" \t\r\n"), last = token.find_last_not_of(L" \t\r\n");
        if (first != std::wstring::npos) {
            token = token.substr(first, last - first + 1);
            for (unsigned i = 0; i < ToolbarCount; ++i)
                if (!used[i] && CompareStringOrdinal(token.c_str(), -1, keys[i], -1, TRUE) == CSTR_EQUAL) {
                    value.order[count++] = static_cast<unsigned char>(i); used[i] = true; break;
                }
        }
        if (end == std::wstring::npos) break;
        start = end + 1;
    }
    for (unsigned i = 0; i < ToolbarCount; ++i) if (!used[i]) value.order[count++] = static_cast<unsigned char>(i);
}
void ReadFullOrder(ToolbarSettings &value) {
    wchar_t data[512]{}; DWORD bytes = sizeof(data);
    if (RegGetValueW(HKEY_CURRENT_USER, Settings, L"ToolbarFullOrder", RRF_RT_REG_SZ, nullptr, data, &bytes) != ERROR_SUCCESS) {
        for (unsigned i = 0; i < ToolbarCount; ++i) {
            value.fullOrder[i] = value.order[i];
            value.layoutOrder[i] = value.order[i];
        }
        value.fullOrder[ToolbarCount] = static_cast<unsigned char>(ToolbarCount);
        value.fullOrder[ToolbarCount + 1] = static_cast<unsigned char>(ToolbarCount + 1);
        for (unsigned i = ToolbarCount; i < LayoutOrderCount; ++i)
            value.layoutOrder[i] = static_cast<unsigned char>(i);
        return;
    }
    bool used[LayoutOrderCount]{}; unsigned count = 0;
    std::wstring input(data); size_t start = 0;
    while (start <= input.size() && count < LayoutOrderCount) {
        size_t end = input.find(L',', start);
        std::wstring token = input.substr(start, end == std::wstring::npos ? end : end - start);
        size_t first = token.find_first_not_of(L" \t\r\n"), last = token.find_last_not_of(L" \t\r\n");
        if (first != std::wstring::npos) {
            token = token.substr(first, last - first + 1);
            for (unsigned i = 0; i < LayoutOrderCount; ++i)
                if (!used[i] && CompareStringOrdinal(token.c_str(), -1, keys[i], -1, TRUE) == CSTR_EQUAL) {
                    value.layoutOrder[count++] = static_cast<unsigned char>(i); used[i] = true; break;
                }
        }
        if (end == std::wstring::npos) break;
        start = end + 1;
    }
    for (unsigned i = 0; i < ToolbarCount; ++i) if (!used[value.order[i]]) { value.layoutOrder[count++] = value.order[i]; used[value.order[i]] = true; }
    for (unsigned i = 0; i < LayoutOrderCount; ++i) if (!used[i]) value.layoutOrder[count++] = static_cast<unsigned char>(i);
    unsigned fullIdx = 0;
    for (unsigned i = 0; i < LayoutOrderCount && fullIdx < FullToolbarCount; ++i)
        if (value.layoutOrder[i] < FullToolbarCount) value.fullOrder[fullIdx++] = value.layoutOrder[i];
}
DWORD ComputeTravelMask(const ToolbarSettings &value, DWORD options) {
    DWORD mask = 0;
    DWORD leftEnabled = value.enabled & value.left & ToolbarMask;
    DWORD leftSpacers = value.spacerEnabled & value.spacerLeft & SpacerMask;
    bool customAfter = false;
    bool hostLeft[2]{};
    for (int i = static_cast<int>(LayoutOrderCount) - 1; i >= 0; --i) {
        unsigned item = value.layoutOrder[i];
        if (item < ToolbarCount) {
            if (leftEnabled & (1u << item)) customAfter = true;
        } else if (item >= FullToolbarCount && item < LayoutOrderCount) {
            unsigned s = item - FullToolbarCount;
            if (leftSpacers & (1u << s)) customAfter = true;
        } else if (item < FullToolbarCount) {
            unsigned j = item - ToolbarCount;
            if (value.travelPos[j] == 0 && customAfter) hostLeft[j] = true;
        }
    }
    for (unsigned j = 0; j < 2; ++j) {
        DWORD hideFlag = j == 0 ? HideBack : HideForward;
        if (options & hideFlag) continue;
        if (value.travelPos[j] != 0 || hostLeft[j]) mask |= (1u << j);
    }
    return mask;
}
}
ToolbarSettings ReadToolbarSettings() {
    ToolbarSettings value;
    DWORD options = Options();
    value.enabled=ReadNumber(L"ToolbarEnabled",(options & FileToolbarFlag) ? 0x5f : 0) & ToolbarMask;
    value.right=ReadNumber(L"ToolbarRight",0) & ToolbarMask;
    value.left=ReadNumber(L"ToolbarLeft",0) & ToolbarMask & ~value.right;
    value.spacerEnabled=(options & FileToolbarFlag) ? (ReadNumber(L"ToolbarSpacersEnabled",0) & SpacerMask) : 0;
    value.spacerRight=ReadNumber(L"ToolbarSpacersRight",0) & SpacerMask;
    value.spacerLeft=ReadNumber(L"ToolbarSpacersLeft",0) & SpacerMask & ~value.spacerRight;
    value.revision=ReadNumber(L"ToolbarRevision",0);
    value.altBackground=ReadNumber(L"ToolbarAltBackground",0)==1;
    DWORD locations=ReadNumber(L"TravelLocations",0);
    value.travelPos[0]=(locations & 3u)<=2u ? static_cast<unsigned char>(locations & 3u) : 0;
    value.travelPos[1]=((locations >> 2) & 3u)<=2u ? static_cast<unsigned char>((locations >> 2) & 3u) : 0;
    DWORD color{}, bytes=sizeof(color);
    value.customColor=RegGetValueW(HKEY_CURRENT_USER,Settings,L"ToolbarIconColor",RRF_RT_REG_DWORD,nullptr,&color,&bytes)==ERROR_SUCCESS && color<=0x00ffffffu;
    if(value.customColor)value.iconColor=static_cast<COLORREF>(color);
    ReadOrder(value);
    ReadFullOrder(value);
    value.travelMask = ComputeTravelMask(value, options);
    return value;
}
DWORD ReadTravelOrder() {
    DWORD value=ReadNumber(L"TravelOrder",0x020100u);
    unsigned used=0;
    if (value & 0xff000000u) return 0x020100u;
    unsigned order[3]{};
    for(unsigned i=0;i<3;++i) {
        unsigned n=(value>>(i*8))&0xffu;
        if(n>2 || (used&(1u<<n))) return 0x020100u;
        used|=1u<<n;
        order[i]=n;
    }
    // Keep History (2) permanently at index 2 so nothing sits between History and Up.
    unsigned first = 0, second = 1;
    for (unsigned i = 0; i < 3; ++i) {
        if (order[i] < 2u) { first = order[i]; second = 1u - first; break; }
    }
    return first | (second << 8) | (2u << 16);
}
std::wstring ReadToolbarIcon(unsigned index,bool uri) {
    if(index>=ToolbarCount)return {};
    std::wstring name=uri?L"ToolbarIconUri":L"ToolbarIcon";
    name += keys[index];
    DWORD bytes=0;
    if(RegGetValueW(HKEY_CURRENT_USER,Settings,name.c_str(),RRF_RT_REG_SZ,nullptr,nullptr,&bytes)!=ERROR_SUCCESS ||
       bytes<sizeof(wchar_t) || bytes>1024u*1024u) return {};
    std::vector<wchar_t> value(bytes/sizeof(wchar_t)+1,0);
    if(RegGetValueW(HKEY_CURRENT_USER,Settings,name.c_str(),RRF_RT_REG_SZ,nullptr,value.data(),&bytes)!=ERROR_SUCCESS) return {};
    std::wstring result(value.data());
    if(uri && result.compare(0,7,L"file://")!=0) return {};
    return result;
}
}
