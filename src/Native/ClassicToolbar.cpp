#include "NavCommon.h"
#include "ModernFallbackIcons.h"
#include "ToolbarPalette.h"
#include <new>
#include <algorithm>
#include <cwchar>
#include <vector>
#include <uxtheme.h>
#include <vssym32.h>

namespace TharaNav
{
namespace
{
constexpr UINT_PTR toolbarSubclass = 0x544e3154;
constexpr UINT_PTR clipboardSubclass = 0x544e3143;
constexpr UINT_PTR addressRefreshSubclass = 0x544e3141;
constexpr UINT_PTR upBandSubclass = 0x544e3155;
constexpr UINT commandBase = 0x7310;
constexpr UINT bandBase = 0x7a910000;
constexpr wchar_t ownerProp[] = L"TharaThemeExplorer.NavigationToolbar.Owner";
constexpr FileAction actions[FullToolbarCount] = {FileAction::Copy, FileAction::Paste, FileAction::Cut, FileAction::Delete,
                                                  FileAction::Rename, FileAction::Refresh, FileAction::NewFolder,
                                                  FileAction::Selection, FileAction::ViewMode,
                                                  FileAction::GoBack, FileAction::GoForward};
// Windows uses the same Unicode values for these commands in both Segoe
// icon fonts. Render the system's glyph into a transparent, theme-tinted icon.
static const wchar_t WindowsCommandGlyphs[ToolbarCount] =
    {0xE8C8, 0xE77F, 0xE8C6, 0xE74D, 0xE8AC, 0xE72C, 0xE8F4, 0xE8B3, 0xE8A9};

static bool TryWindowsFontGlyph(const wchar_t *family, wchar_t character, int size, std::vector<BYTE> &alpha)
{
    if (!family || size < 8 || size > 256) return false;
    int fontPixels = size;
    for (int attempt = 0; attempt < 3; ++attempt)
    {
        HDC dc = CreateCompatibleDC(nullptr);
        if (!dc) return false;
        HFONT font = CreateFontW(-fontPixels, 0, 0, 0, FW_MEDIUM, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, family);
        if (!font) { DeleteDC(dc); return false; }
        HGDIOBJ previous = SelectObject(dc, font);
        if (!previous || previous == HGDI_ERROR) { DeleteDC(dc); DeleteObject(font); return false; }

        wchar_t selected[LF_FACESIZE]{};
        WORD glyph = 0xffff;
        bool valid = GetTextFaceW(dc, LF_FACESIZE, selected) > 0 &&
            CompareStringOrdinal(selected, -1, family, -1, TRUE) == CSTR_EQUAL &&
            GetGlyphIndicesW(dc, &character, 1, &glyph, GGI_MARK_NONEXISTING_GLYPHS) == 1 &&
            glyph != 0xffff && glyph != 0;
        MAT2 identity{}; identity.eM11.value = 1; identity.eM22.value = 1;
        GLYPHMETRICS metric{};
        DWORD bytes = valid ? GetGlyphOutlineW(dc, glyph, GGO_GRAY8_BITMAP | GGO_GLYPH_INDEX,
                                                &metric, 0, nullptr, &identity) : GDI_ERROR;
        unsigned width = metric.gmBlackBoxX, height = metric.gmBlackBoxY;
        unsigned maximum = std::max(width, height);
        bool retry = bytes != GDI_ERROR && bytes > 0 && width && height && maximum > static_cast<unsigned>(size - 2);
        bool success = false;
        if (!retry && bytes != GDI_ERROR && bytes > 0 && width && height && maximum <= static_cast<unsigned>(size - 2))
        {
            const size_t stride = (static_cast<size_t>(width) + 3u) & ~size_t(3u);
            const size_t required = stride * height;
            if (bytes >= required && bytes <= static_cast<DWORD>(256u * 256u * 4u))
            {
                std::vector<BYTE> pixels(bytes);
                DWORD received = GetGlyphOutlineW(dc, glyph, GGO_GRAY8_BITMAP | GGO_GLYPH_INDEX,
                    &metric, bytes, pixels.data(), &identity);
                if (received != GDI_ERROR && received >= required && received <= bytes)
                {
                    alpha.assign(static_cast<size_t>(size) * size, 0);
                    const int left = (size - static_cast<int>(width)) / 2;
                    const int top = (size - static_cast<int>(height)) / 2;
                    for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x)
                    {
                        unsigned gray = std::min(64u, static_cast<unsigned>(pixels[y * stride + x]));
                        unsigned scaled = (gray * 255u + 32u) / 64u;
                        if (fontPixels < size) scaled = std::min(255u, (scaled * 4u + 1u) / 3u);
                        BYTE value = static_cast<BYTE>(scaled);
                        alpha[static_cast<size_t>(top + static_cast<int>(y)) * size + left + x] = value;
                        success = success || value != 0;
                    }
                }
            }
        }
        SelectObject(dc, previous);
        DeleteDC(dc);
        DeleteObject(font);
        if (success) return true;
        if (!retry || maximum > 4096u) return false;
        int smaller = static_cast<int>((static_cast<long long>(fontPixels) * (size - 2)) / maximum);
        if (smaller >= fontPixels) smaller = fontPixels - 1;
        if (smaller < 4) return false;
        fontPixels = smaller;
    }
    return false;
}

static bool WindowsFontGlyph(unsigned action, int size, std::vector<BYTE> &alpha)
{
    if (action >= ToolbarCount || size < 8 || size > 256) return false;
    const wchar_t *families[] = {L"Segoe Fluent Icons", L"Segoe MDL2 Assets"};
    for (const auto family : families)
        if (TryWindowsFontGlyph(family, WindowsCommandGlyphs[action], size, alpha)) return true;
    return false;
}

// Fallback masks are embedded for systems with missing or unusable icon fonts.
HICON DefaultIcon(unsigned action, int size, COLORREF color)
{
    if (action >= ToolbarCount || size < 8 || size > 256) return nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return nullptr;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = size;
    info.bmiHeader.biHeight = -size;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *pixels{};
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bitmap || !pixels)
    {
        if (bitmap) DeleteObject(bitmap);
        DeleteDC(dc);
        return nullptr;
    }
    auto data = static_cast<DWORD *>(pixels);
    std::vector<BYTE> fontAlpha;
    bool hasFontGlyph = WindowsFontGlyph(action, size, fontAlpha);
    const size_t maskStride = static_cast<size_t>(((size + 15) / 16) * 2);
    std::vector<BYTE> maskBits(maskStride * size, 0);
    for (int i = 0; i < size * size; ++i)
    {
        DWORD alpha = hasFontGlyph ? fontAlpha[static_cast<size_t>(i)] :
                                     ModernIconAlpha(action, i % size, i / size, size);
        if (alpha < 128u)
            maskBits[static_cast<size_t>(i / size) * maskStride + (i % size) / 8] |=
                static_cast<BYTE>(0x80u >> ((i % size) % 8));
        // Icons use premultiplied alpha so edges blend with either theme.
        DWORD red = (static_cast<DWORD>(GetRValue(color)) * alpha + 127u) / 255u;
        DWORD green = (static_cast<DWORD>(GetGValue(color)) * alpha + 127u) / 255u;
        DWORD blue = (static_cast<DWORD>(GetBValue(color)) * alpha + 127u) / 255u;
        data[i] = (alpha << 24) | (red << 16) | (green << 8) | blue;
    }
    HBITMAP mask = CreateBitmap(size, size, 1, 1, maskBits.data());
    ICONINFO icon{};
    icon.fIcon = TRUE; icon.hbmColor = bitmap; icon.hbmMask = mask;
    HICON result = mask ? CreateIconIndirect(&icon) : nullptr;
    if (mask) DeleteObject(mask);
    DeleteObject(bitmap); DeleteDC(dc);
    return result;
}

HICON TravelActionIcon(unsigned travelIndex, int size, COLORREF color)
{
    if (travelIndex >= 2 || size < 8 || size > 256) return nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return nullptr;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = size;
    info.bmiHeader.biHeight = -size;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *pixels{};
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bitmap || !pixels)
    {
        if (bitmap) DeleteObject(bitmap);
        DeleteDC(dc);
        return nullptr;
    }
    const wchar_t glyph = travelIndex == 0 ? 0xE72B : 0xE72A;
    std::vector<BYTE> fontAlpha;
    const wchar_t *families[] = {L"Segoe Fluent Icons", L"Segoe MDL2 Assets"};
    bool hasFontGlyph = false;
    for (const auto family : families)
        if (TryWindowsFontGlyph(family, glyph, size, fontAlpha)) { hasFontGlyph = true; break; }
    auto data = static_cast<DWORD *>(pixels);
    const size_t maskStride = static_cast<size_t>(((size + 15) / 16) * 2);
    std::vector<BYTE> maskBits(maskStride * size, 0);
    const int cy = size / 2;
    const int margin = std::max(2, size / 6);
    for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x)
    {
        DWORD alpha = 0;
        if (hasFontGlyph) alpha = fontAlpha[static_cast<size_t>(y) * size + x];
        else
        {
            int dy = std::abs(y - cy);
            int tip = travelIndex == 0 ? margin : (size - 1 - margin);
            int tail = travelIndex == 0 ? (size - 1 - margin) : margin;
            int dx = travelIndex == 0 ? (x - tip) : (tip - x);
            if (x >= std::min(tip, tail) && x <= std::max(tip, tail) && (dy == 0 || (dx >= 0 && dx <= (size / 3) && std::abs(dx - dy) <= 1)))
                alpha = 255u;
        }
        if (alpha < 128u)
            maskBits[static_cast<size_t>(y) * maskStride + x / 8] |= static_cast<BYTE>(0x80u >> (x % 8));
        DWORD red = (static_cast<DWORD>(GetRValue(color)) * alpha + 127u) / 255u;
        DWORD green = (static_cast<DWORD>(GetGValue(color)) * alpha + 127u) / 255u;
        DWORD blue = (static_cast<DWORD>(GetBValue(color)) * alpha + 127u) / 255u;
        data[y * size + x] = (alpha << 24) | (red << 16) | (green << 8) | blue;
    }
    HBITMAP mask = CreateBitmap(size, size, 1, 1, maskBits.data());
    ICONINFO icon{};
    icon.fIcon = TRUE; icon.hbmColor = bitmap; icon.hbmMask = mask;
    HICON result = mask ? CreateIconIndirect(&icon) : nullptr;
    if (mask) DeleteObject(mask);
    DeleteObject(bitmap); DeleteDC(dc);
    return result;
}

BOOL CALLBACK FindBackToolbar(HWND child, LPARAM arg)
{
    if (!IsClass(child, TOOLBARCLASSNAMEW)) return TRUE;
    *reinterpret_cast<HWND *>(arg) = child;
    return FALSE;
}
HWND BackToolbar(HWND rebar)
{
    HWND travel = FindWindowExW(rebar, nullptr, L"TravelBand", nullptr);
    if (!travel) return nullptr;
    HWND direct = FindWindowExW(travel, nullptr, TOOLBARCLASSNAMEW, nullptr);
    if (direct) return direct;
    HWND result{};
    EnumChildWindows(travel, FindBackToolbar, reinterpret_cast<LPARAM>(&result));
    return result;
}
bool IconBitmapColor(HICON icon, COLORREF &color, const COLORREF *background = nullptr)
{
    ICONINFO info{};
    if (!icon || !GetIconInfo(icon, &info)) return false;
    BITMAP bitmap{};
    bool found = false;
    if (info.hbmColor && GetObjectW(info.hbmColor, sizeof(bitmap), &bitmap) == sizeof(bitmap) &&
        bitmap.bmWidth > 0 && bitmap.bmHeight > 0 && bitmap.bmWidth <= 256 && bitmap.bmHeight <= 256)
    {
        BITMAPINFO format{};
        format.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        format.bmiHeader.biWidth = bitmap.bmWidth;
        format.bmiHeader.biHeight = -bitmap.bmHeight;
        format.bmiHeader.biPlanes = 1;
        format.bmiHeader.biBitCount = 32;
        format.bmiHeader.biCompression = BI_RGB;
        std::vector<uint32_t> pixels(static_cast<size_t>(bitmap.bmWidth) * bitmap.bmHeight);
        HDC screen = GetDC(nullptr);
        if (screen)
        {
            int rows = GetDIBits(screen, info.hbmColor, 0, bitmap.bmHeight, pixels.data(), &format, DIB_RGB_COLORS);
            uint32_t result{};
            bool sampled = rows == bitmap.bmHeight &&
                (background ? DominantContrastingIconColor(pixels.data(), pixels.size(), *background, result) :
                              DominantIconColor(pixels.data(), pixels.size(), result));
            if (sampled)
            { color = static_cast<COLORREF>(result); found = true; }
            ReleaseDC(nullptr, screen);
        }
    }
    if (info.hbmColor) DeleteObject(info.hbmColor);
    if (info.hbmMask) DeleteObject(info.hbmMask);
    return found;
}
DWORD ClassicThemeKey()
{
    DWORD light = 1, bytes = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &bytes);
    HIGHCONTRASTW hc{}; hc.cbSize = sizeof(hc);
    bool highContrast = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) &&
                        (hc.dwFlags & HCF_HIGHCONTRASTON);
    return (GetSysColor(COLOR_WINDOWTEXT) & 0x00ffffffu) | (light ? 0u : 0x01000000u) |
           (highContrast ? 0x02000000u : 0u);
}
bool SampleNavigationIconColor(HWND rebar, COLORREF &color, const COLORREF *background = nullptr)
{
    HWND travel = BackToolbar(rebar);
    LRESULT count = travel ? SendMessageW(travel, TB_BUTTONCOUNT, 0, 0) : 0;
    HIMAGELIST images = travel ? reinterpret_cast<HIMAGELIST>(SendMessageW(travel, TB_GETIMAGELIST, 0, 0)) : nullptr;
    if (!images) return false;
    // Prefer visible Back/Forward icons, then hidden Back/Forward icons (moved
    // out of TravelBand), and finally any remaining travel button.
    for (int pass = 0; pass < 3; ++pass)
    {
        for (int i = 0; i < count && i < 16; ++i)
        {
            TBBUTTON button{};
            if (!SendMessageW(travel, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&button)) ||
                (button.fsStyle & BTNS_SEP) || button.iBitmap < 0 || HIWORD(button.iBitmap) != 0) continue;
            bool isTravelBtn = button.idCommand == 256 || button.idCommand == 257;
            bool isHidden = (button.fsState & TBSTATE_HIDDEN) != 0;
            if (pass == 0 && (!isTravelBtn || isHidden)) continue;
            if (pass == 1 && (!isTravelBtn || !isHidden)) continue;
            if (pass == 2 && isTravelBtn) continue;
            HICON icon = ImageList_GetIcon(images, LOWORD(button.iBitmap), ILD_TRANSPARENT);
            COLORREF sampled{};
            bool success = icon && IconBitmapColor(icon, sampled, background);
            if (icon) DestroyIcon(icon);
            if (success) { color = sampled; return true; }
        }
    }
    return false;
}
COLORREF ClassicIconColor(HWND rebar, DWORD key)
{
    COLORREF sampled{};
    if (SampleNavigationIconColor(rebar, sampled)) return sampled;
    // Classic controls do not expose a dark foreground through GetSysColor.
    if ((key & 0x01000000u) && !(key & 0x02000000u)) return RGB(245, 245, 245);
    return static_cast<COLORREF>(key & 0x00ffffffu);
}
bool ReadToolbarBackground(HWND toolbar, COLORREF &color)
{
    if (!toolbar || !IsWindowVisible(toolbar) || IsIconic(GetAncestor(toolbar, GA_ROOT))) return false;
    RECT rect{};
    if (!GetClientRect(toolbar, &rect) || rect.right - rect.left < 8 || rect.bottom - rect.top < 8) return false;
    HDC dc = GetDC(toolbar);
    if (!dc) return false;
    uint32_t samples[21]{};
    size_t count = 0;
    const int width = rect.right - rect.left, height = rect.bottom - rect.top;
    for (int y : {1, 3, 5})
        for (int x = 1; x <= 7; ++x)
        {
            COLORREF pixel = GetPixel(dc, rect.left + width * x / 8, rect.top + height * y / 6);
            if (pixel != CLR_INVALID) samples[count++] = static_cast<uint32_t>(pixel);
        }
    ReleaseDC(toolbar, dc);
    uint32_t median{};
    if (!MedianBackgroundColor(samples, count, median)) return false;
    color = static_cast<COLORREF>(median);
    return true;
}
UINT ClassicDpi(HWND frame)
{
    typedef UINT(WINAPI *GetDpi)(HWND);
    HMODULE user = GetModuleHandleW(L"user32.dll");
    auto getDpi = user ? reinterpret_cast<GetDpi>(GetProcAddress(user, "GetDpiForWindow")) : nullptr;
    UINT dpi = getDpi ? getDpi(frame) : 0;
    if (!dpi)
    {
        HDC screen = GetDC(frame);
        if (screen) { int value = GetDeviceCaps(screen, LOGPIXELSX); if (value > 0) dpi = static_cast<UINT>(value); ReleaseDC(frame, screen); }
    }
    return dpi >= 48 && dpi <= 768 ? dpi : 96;
}
}
// Paint the Explorer list-item theme for the alternate hover style. If the
// active theme does not expose a list item, the normal toolbar draws itself.
static bool DrawFolderCommand(HWND toolbar, HIMAGELIST images, int index, unsigned action,
                              bool isDefault, bool customColor, COLORREF ink, HDC dc, const RECT &rect, bool pressed)
{
    if (!toolbar || !images || index < 0 || !dc) return false;
    int width{}, height{};
    if (!ImageList_GetIconSize(images, &width, &height) || width < 1 || height < 1) return false;
    const wchar_t *classes[] = {L"ItemsView::ListView", L"Explorer::ListView", L"ListView"};
    bool painted = false;
    for (const auto name : classes)
    {
        HTHEME theme = OpenThemeData(toolbar, name);
        if (!theme) continue;
        const int state = pressed ? LISS_HOTSELECTED : LISS_HOT;
        if (IsThemePartDefined(theme, LVP_LISTITEM, state))
            painted = SUCCEEDED(DrawThemeBackground(theme, dc, LVP_LISTITEM, state, &rect, nullptr));
        CloseThemeData(theme);
        if (painted) break;
    }
    if (!painted) return false;
    int x = rect.left + (rect.right - rect.left - width) / 2;
    int y = rect.top + (rect.bottom - rect.top - height) / 2;
    if (isDefault && !customColor && width == height)
    {
        // Keep built-in icons legible when a folder highlight differs strongly
        // from the navigation-bar background. Custom icons remain untouched.
        uint32_t pixels[9]{}; size_t count = 0;
        for (int row = 1; row <= 3; ++row) for (int col = 1; col <= 3; ++col)
        {
            COLORREF pixel = GetPixel(dc, rect.left + (rect.right - rect.left) * col / 4,
                                      rect.top + (rect.bottom - rect.top) * row / 4);
            if (pixel != CLR_INVALID) pixels[count++] = static_cast<uint32_t>(pixel);
        }
        uint32_t background{};
        if (MedianBackgroundColor(pixels, count, background))
        {
            COLORREF readable = static_cast<COLORREF>(ReadableIconColor(ink, background, GetSysColor(COLOR_WINDOWTEXT)));
            if (readable != ink)
            {
                HICON icon = DefaultIcon(action, width, readable);
                if (icon)
                {
                    BOOL drawn = DrawIconEx(dc, x, y, icon, width, height, 0, nullptr, DI_NORMAL);
                    DestroyIcon(icon);
                    if (drawn) return true;
                }
            }
        }
    }
    return ImageList_Draw(images, index, dc, x, y, ILD_TRANSPARENT) != FALSE;
}

struct ClassicToolbar
{
    struct TravelPixelBuffer
    {
        int w{}, h{};
        int minX{}, minY{}, maxX{-1}, maxY{-1};
        int nonTransparent{};
        std::vector<uint32_t> pixels;
    };
    struct Part {
        HWND toolbar{};
        HIMAGELIST images{};
        struct StateImages {
            HIMAGELIST images{};
            COLORREF color{};
            bool valid{};
        } stateCache[3]{}; // 0=Hot, 1=Pressed, 2=Disabled for built-in default icons.
        HIMAGELIST travelImages{};
        int travelImageW{};
        int travelImageH{};
        int travelStateIndex[2][4] = {{-1, -1, -1, -1}, {-1, -1, -1, -1}};
        bool travelSelfStyled{};
        COLORREF travelNormalColor[2]{};
        bool hasTravelNormalColor[2]{};
        COLORREF travelDisabledColor[2]{};
        bool hasTravelDisabledColor[2]{};
        HIMAGELIST travelDisabledImages{};
        COLORREF travelDisabledCacheColor{};
        bool travelDisabledCacheValid{};
        int travelDisabledIndex[2] = {-1, -1};
        TravelPixelBuffer travelNormalRaw[2]{};
        int travelRawMinX{}, travelRawMinY{}, travelRawMaxX{-1}, travelRawMaxY{-1};
        UINT bandId{};
        bool bandInserted{};
        bool responsiveHidden{};
        UINT fullWidth{};
        UINT headerWidth{};
        DWORD commandMask{};
        DWORD spacerMask{};
        DWORD defaultIcons{};
        DWORD nativeTravelIcons{};
        int imageIndex[FullToolbarCount]{};
        COLORREF renderedColor{};
    } parts[3];
    LONG references = 1;
    HWND frame{}, rebar{};
    ToolbarSettings settings{};
    SelectionCycle selectionCycle{};
    DWORD available{};
    DWORD themeKey{};
    COLORREF iconColor{};
    UINT dpi{96};
    int verticalOffset{};
    UINT spacerSlotWidth{};
    DWORD collapsedSpacers{};
    HWND savedAddr{}, savedSearch{};
    UINT savedAddrMin{}, savedSearchMin{};
    bool hasSavedAddrMin{}, hasSavedSearchMin{};
    HWND addressRefresh{}, addressRoot{};
    unsigned addressRefreshWantedMask{};
    bool addressRefreshSubclassed{};
    HWND upBand{}, upToolbar{};
    bool upBandSubclassed{};
    std::vector<uint32_t> upSourcePixels;
    int upSourceW{}, upSourceH{};
    bool upHasSource{};
    HIMAGELIST upStateImages[4]{};
    COLORREF upStateColors[4]{};
    bool upStateValid[4]{};
    bool responsiveBusy{};
    bool themeDirty{};
    bool stopping{};
    ULONGLONG lastColorCheck{};
};
struct ToolbarCallLock
{
    ToolbarCallLock() { InterlockedIncrement(&locks); }
    ~ToolbarCallLock() { InterlockedDecrement(&locks); }
};
struct ToolbarGuard
{
    ClassicToolbar *toolbar;
    explicit ToolbarGuard(ClassicToolbar *p) : toolbar(p) { InterlockedIncrement(&toolbar->references); }
    ~ToolbarGuard() { if (InterlockedDecrement(&toolbar->references) == 0) delete toolbar; }
};
static unsigned ActionPart(const ToolbarSettings &settings, unsigned action);
static DWORD HostedToolbarMask(const ToolbarSettings &settings);
static bool DrawFadedCommand(HIMAGELIST images, int image, HDC dc, const RECT &rect)
{
    int width{}, height{};
    if (!images || image < 0 || !dc || !ImageList_GetIconSize(images, &width, &height) || width <= 0 || height <= 0)
        return false;
    IMAGELISTDRAWPARAMS draw{};
    draw.cbSize = sizeof(draw); draw.himl = images; draw.i = image; draw.hdcDst = dc;
    draw.x = rect.left + (rect.right - rect.left - width) / 2;
    draw.y = rect.top + (rect.bottom - rect.top - height) / 2;
    draw.cx = width; draw.cy = height;
    draw.rgbBk = CLR_NONE; draw.rgbFg = CLR_DEFAULT; draw.fStyle = ILD_TRANSPARENT;
    draw.fState = ILS_ALPHA; draw.Frame = 160; // Preserve the icon colors at about 63% opacity.
    return ImageList_DrawIndirect(&draw) != FALSE;
}
static LRESULT CALLBACK ClipboardMessage(HWND window, UINT message, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
{
    ToolbarCallLock callLock;
    auto t = reinterpret_cast<ClassicToolbar *>(data);
    ToolbarGuard guard(t);
    if (message == WM_CLIPBOARDUPDATE) InvalidateToolbarState(t->frame);
    if (message == WM_WINDOWPOSCHANGING && t->verticalOffset > 0 && l)
    {
        auto pos = reinterpret_cast<WINDOWPOS *>(l);
        if (!(pos->flags & SWP_NOMOVE)) pos->y += t->verticalOffset;
    }
    if (message == WM_NCDESTROY)
    {
        RemoveClipboardFormatListener(window);
        RemoveWindowSubclass(window, ClipboardMessage, clipboardSubclass);
    }
    return DefSubclassProc(window, message, w, l);
}
void SetClassicToolbarAvailability(ClassicToolbar *t, DWORD available)
{
    if (!t) return;
    ToolbarGuard guard(t);
    available &= HostedToolbarMask(t->settings);
    DWORD changed = t->available ^ available;
    t->available = available;
    HWND dirty[3]{};
    for (unsigned i = 0; i < FullToolbarCount; ++i)
    {
        DWORD bit = 1u << i;
        if (!(changed & bit)) continue;
        unsigned part = ActionPart(t->settings, i);
        HWND toolbar = t->parts[part].toolbar;
        if (toolbar && IsWindow(toolbar) && GetPropW(toolbar, ownerProp) == reinterpret_cast<HANDLE>(t))
        {
            SendMessageW(toolbar, TB_ENABLEBUTTON, commandBase + i, MAKELONG((available & bit) != 0, 0));
            dirty[part] = toolbar;
        }
    }
    for (HWND toolbar : dirty)
        if (toolbar && IsWindow(toolbar)) UpdateWindow(toolbar);
}
static COLORREF InitialClassicIconColor(HWND rebar, COLORREF preferred)
{
    COLORREF background{};
    HWND native = BackToolbar(rebar);
    HWND travel = FindWindowExW(rebar, nullptr, L"TravelBand", nullptr);
    if ((!native || !ReadToolbarBackground(native, background)) &&
        (!travel || !ReadToolbarBackground(travel, background)) && !ReadToolbarBackground(rebar, background))
        return preferred;
    if (IconContrast(preferred, background) < 3.0)
    {
        COLORREF sampled{};
        if (SampleNavigationIconColor(rebar, sampled, &background)) preferred = sampled;
    }
    return static_cast<COLORREF>(ReadableIconColor(preferred, background, GetSysColor(COLOR_WINDOWTEXT)));
}
using TravelPixelBuffer = ClassicToolbar::TravelPixelBuffer;
static bool ExtractIconPixels(HICON raw, TravelPixelBuffer &out)
{
    out = {};
    if (!raw) return false;
    ICONINFO info{};
    if (!GetIconInfo(raw, &info)) return false;
    BITMAP bm{};
    bool ok = false;
    if (info.hbmColor && GetObjectW(info.hbmColor, sizeof(bm), &bm) == sizeof(bm) &&
        bm.bmWidth > 0 && bm.bmHeight > 0 && bm.bmWidth <= 256 && bm.bmHeight <= 256)
    {
        const int w = bm.bmWidth, h = bm.bmHeight;
        HDC screen = GetDC(nullptr);
        if (screen)
        {
            BITMAPINFO fmt{};
            fmt.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            fmt.bmiHeader.biWidth = w;
            fmt.bmiHeader.biHeight = -h;
            fmt.bmiHeader.biPlanes = 1;
            fmt.bmiHeader.biBitCount = 32;
            fmt.bmiHeader.biCompression = BI_RGB;
            out.w = w; out.h = h;
            out.minX = w; out.minY = h; out.maxX = -1; out.maxY = -1;
            out.pixels.resize(static_cast<size_t>(w) * h);
            if (GetDIBits(screen, info.hbmColor, 0, h, out.pixels.data(), &fmt, DIB_RGB_COLORS) == h)
            {
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x)
                        if ((out.pixels[static_cast<size_t>(y) * w + x] >> 24) > 8u)
                        {
                            ++out.nonTransparent;
                            out.minX = std::min(out.minX, x); out.minY = std::min(out.minY, y);
                            out.maxX = std::max(out.maxX, x); out.maxY = std::max(out.maxY, y);
                        }
                if (out.maxX < out.minX && info.hbmMask)
                {
                    const size_t srcMaskStride = static_cast<size_t>(((w + 31) / 32) * 4);
                    std::vector<BYTE> mBits(srcMaskStride * h, 0xffu);
                    BITMAPINFO mFmt{};
                    mFmt.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                    mFmt.bmiHeader.biWidth = w;
                    mFmt.bmiHeader.biHeight = -h;
                    mFmt.bmiHeader.biPlanes = 1;
                    mFmt.bmiHeader.biBitCount = 1;
                    mFmt.bmiHeader.biCompression = BI_RGB;
                    if (GetDIBits(screen, info.hbmMask, 0, h, mBits.data(), &mFmt, DIB_RGB_COLORS) == h)
                    {
                        bool anyColorOrMask = false;
                        for (int y = 0; y < h; ++y)
                            for (int x = 0; x < w; ++x)
                            {
                                bool transparent = (mBits[static_cast<size_t>(y) * srcMaskStride + x / 8] & (0x80u >> (x % 8))) != 0;
                                uint32_t &px = out.pixels[static_cast<size_t>(y) * w + x];
                                if (!transparent)
                                {
                                    if ((px & 0x00ffffffu) != 0) anyColorOrMask = true;
                                    px = 0xff000000u | (px & 0x00ffffffu);
                                    ++out.nonTransparent;
                                    out.minX = std::min(out.minX, x); out.minY = std::min(out.minY, y);
                                    out.maxX = std::max(out.maxX, x); out.maxY = std::max(out.maxY, y);
                                }
                                else { px = 0; anyColorOrMask = true; }
                            }
                        if (!anyColorOrMask)
                        {
                            out.minX = w; out.minY = h; out.maxX = -1; out.maxY = -1;
                            out.nonTransparent = 0;
                        }
                    }
                }
                ok = out.maxX >= out.minX;
            }
            ReleaseDC(nullptr, screen);
        }
    }
    if (info.hbmColor) DeleteObject(info.hbmColor);
    if (info.hbmMask) DeleteObject(info.hbmMask);
    return ok;
}

static HICON BuildIconFromCrop(const TravelPixelBuffer &src, int uMinX, int uMinY, int uMaxX, int uMaxY,
                               int outW, int outH, bool customColor, COLORREF tintColor)
{
    if (outW < 1 || outH < 1 || uMaxX < uMinX || uMaxY < uMinY) return nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return nullptr;
    BITMAPINFO outFmt{};
    outFmt.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    outFmt.bmiHeader.biWidth = outW;
    outFmt.bmiHeader.biHeight = -outH;
    outFmt.bmiHeader.biPlanes = 1;
    outFmt.bmiHeader.biBitCount = 32;
    outFmt.bmiHeader.biCompression = BI_RGB;
    void *pixels{};
    HBITMAP outBmp = CreateDIBSection(dc, &outFmt, DIB_RGB_COLORS, &pixels, nullptr, 0);
    HICON result = nullptr;
    if (outBmp && pixels)
    {
        auto dst = static_cast<DWORD *>(pixels);
        std::fill_n(dst, static_cast<size_t>(outW) * outH, 0u);
        const int bw = uMaxX - uMinX + 1, bh = uMaxY - uMinY + 1;
        const size_t maskStride = static_cast<size_t>(((outW + 15) / 16) * 2);
        std::vector<BYTE> maskBits(maskStride * outH, 0);
        auto sampleSrc = [&](int sx, int sy) -> uint32_t {
            if (sx < 0 || sy < 0 || sx >= src.w || sy >= src.h) return 0u;
            return src.pixels[static_cast<size_t>(sy) * src.w + sx];
        };
        auto putPixel = [&](int dx, int dy, DWORD a, DWORD r, DWORD g, DWORD b) {
            if (dx < 0 || dy < 0 || dx >= outW || dy >= outH) return;
            if (customColor)
            {
                r = (static_cast<DWORD>(GetRValue(tintColor)) * a + 127u) / 255u;
                g = (static_cast<DWORD>(GetGValue(tintColor)) * a + 127u) / 255u;
                b = (static_cast<DWORD>(GetBValue(tintColor)) * a + 127u) / 255u;
            }
            dst[static_cast<size_t>(dy) * outW + dx] = (a << 24) | (r << 16) | (g << 8) | b;
        };
        if (bw <= outW && bh <= outH)
        {
            const int ox = (outW - bw) / 2, oy = (outH - bh) / 2;
            for (int y = 0; y < bh; ++y)
                for (int x = 0; x < bw; ++x)
                {
                    uint32_t p = sampleSrc(uMinX + x, uMinY + y);
                    putPixel(ox + x, oy + y, (p >> 24) & 0xffu, (p >> 16) & 0xffu, (p >> 8) & 0xffu, p & 0xffu);
                }
        }
        else
        {
            int dw = outW, dh = outH;
            if (bw * outH >= bh * outW) dh = std::max(1, (bh * outW + bw / 2) / bw);
            else dw = std::max(1, (bw * outH + bh / 2) / bh);
            const int ox = (outW - dw) / 2, oy = (outH - dh) / 2;
            for (int y = 0; y < dh; ++y)
                for (int x = 0; x < dw; ++x)
                {
                    float sx = (dw > 1) ? (x * static_cast<float>(bw - 1) / (dw - 1)) : 0.0f;
                    float sy = (dh > 1) ? (y * static_cast<float>(bh - 1) / (dh - 1)) : 0.0f;
                    int x0 = static_cast<int>(sx), y0 = static_cast<int>(sy);
                    int x1 = std::min(bw - 1, x0 + 1), y1 = std::min(bh - 1, y0 + 1);
                    float fx = sx - x0, fy = sy - y0;
                    uint32_t p00 = sampleSrc(uMinX + x0, uMinY + y0), p10 = sampleSrc(uMinX + x1, uMinY + y0);
                    uint32_t p01 = sampleSrc(uMinX + x0, uMinY + y1), p11 = sampleSrc(uMinX + x1, uMinY + y1);
                    auto lerpCh = [&](int shift) -> DWORD {
                        float c00 = static_cast<float>((p00 >> shift) & 0xffu);
                        float c10 = static_cast<float>((p10 >> shift) & 0xffu);
                        float c01 = static_cast<float>((p01 >> shift) & 0xffu);
                        float c11 = static_cast<float>((p11 >> shift) & 0xffu);
                        float v = (c00 * (1 - fx) + c10 * fx) * (1 - fy) + (c01 * (1 - fx) + c11 * fx) * fy;
                        return static_cast<DWORD>(std::max(0, std::min(255, static_cast<int>(v + 0.5f))));
                    };
                    putPixel(ox + x, oy + y, lerpCh(24), lerpCh(16), lerpCh(8), lerpCh(0));
                }
        }
        for (int y = 0; y < outH; ++y)
            for (int x = 0; x < outW; ++x)
                if (((dst[static_cast<size_t>(y) * outW + x] >> 24) & 0xffu) < 128u)
                    maskBits[static_cast<size_t>(y) * maskStride + x / 8] |= static_cast<BYTE>(0x80u >> (x % 8));
        HBITMAP outMask = CreateBitmap(outW, outH, 1, 1, maskBits.data());
        if (outMask)
        {
            ICONINFO outInfo{};
            outInfo.fIcon = TRUE; outInfo.hbmColor = outBmp; outInfo.hbmMask = outMask;
            result = CreateIconIndirect(&outInfo);
            DeleteObject(outMask);
        }
    }
    if (outBmp) DeleteObject(outBmp);
    DeleteDC(dc);
    return result;
}

static HICON FitExtractedTravelIcon(HICON raw, int targetSize, bool customColor, COLORREF tintColor)
{
    if (!raw || targetSize < 8 || targetSize > 256) return nullptr;
    TravelPixelBuffer buf;
    if (!ExtractIconPixels(raw, buf)) return nullptr;
    return BuildIconFromCrop(buf, buf.minX, buf.minY, buf.maxX, buf.maxY, targetSize, targetSize, customColor, tintColor);
}

static bool DrawCenteredPartIcon(HIMAGELIST images, int index, HDC dc, const RECT &rect)
{
    int width{}, height{};
    if (!images || index < 0 || !dc || !ImageList_GetIconSize(images, &width, &height) || width < 1 || height < 1)
        return false;
    int x = rect.left + (rect.right - rect.left - width) / 2;
    int y = rect.top + (rect.bottom - rect.top - height) / 2;
    return ImageList_Draw(images, index, dc, x, y, ILD_TRANSPARENT) != FALSE;
}

static bool TryGetToolbarThemeDisabledColor(HWND toolbar, COLORREF &disabledTheme)
{
    if (!toolbar) return false;
    HTHEME theme = OpenThemeData(toolbar, L"Toolbar");
    if (!theme) return false;
    COLORREF normalTheme{};
    bool ok = SUCCEEDED(GetThemeColor(theme, TP_BUTTON, TS_NORMAL, TMT_TEXTCOLOR, &normalTheme)) &&
              SUCCEEDED(GetThemeColor(theme, TP_BUTTON, TS_DISABLED, TMT_TEXTCOLOR, &disabledTheme)) &&
              disabledTheme != normalTheme;
    CloseThemeData(theme);
    if (!ok) return false;
    COLORREF navBg{};
    return !ReadToolbarBackground(toolbar, navBg) || IconContrast(disabledTheme, navBg) >= 1.5;
}

static bool SampleBufferIconColor(const TravelPixelBuffer &buf, COLORREF &color)
{
    uint32_t sampled{};
    if (DominantIconColor(buf.pixels.data(), buf.pixels.size(), sampled))
    {
        color = static_cast<COLORREF>(sampled);
        return true;
    }
    std::vector<uint32_t> colors;
    colors.reserve(buf.pixels.size());
    for (uint32_t px : buf.pixels)
    {
        DWORD a = (px >> 24) & 0xffu;
        if (a < 32u) continue;
        DWORD r = std::min<DWORD>(255u, (((px >> 16) & 0xffu) * 255u + a / 2u) / a);
        DWORD g = std::min<DWORD>(255u, (((px >> 8) & 0xffu) * 255u + a / 2u) / a);
        DWORD b = std::min<DWORD>(255u, ((px & 0xffu) * 255u + a / 2u) / a);
        colors.push_back((static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(r));
    }
    if (colors.empty()) return false;
    std::sort(colors.begin(), colors.end());
    size_t best = 0, run = 0;
    uint32_t current = colors[0], chosen = current;
    for (uint32_t value : colors)
    {
        if (value != current) { current = value; run = 0; }
        if (++run > best) { best = run; chosen = value; }
    }
    color = static_cast<COLORREF>(chosen);
    return true;
}

static void ClearTravelDisabledCache(ClassicToolbar::Part &part)
{
    if (part.travelDisabledImages) ImageList_Destroy(part.travelDisabledImages);
    part.travelDisabledImages = nullptr;
    part.travelDisabledCacheColor = 0;
    part.travelDisabledCacheValid = false;
    for (int j = 0; j < 2; ++j) part.travelDisabledIndex[j] = -1;
}

static void ClearStateCache(ClassicToolbar::Part &part)
{
    for (auto &cache : part.stateCache)
    {
        if (cache.images) ImageList_Destroy(cache.images);
        cache.images = nullptr;
        cache.color = 0;
        cache.valid = false;
    }
    ClearTravelDisabledCache(part);
}

static void ClearTravelPartImages(ClassicToolbar::Part &part)
{
    ClearStateCache(part);
    if (part.travelImages) ImageList_Destroy(part.travelImages);
    part.travelImages = nullptr;
    part.travelImageW = 0;
    part.travelImageH = 0;
    part.travelSelfStyled = false;
    part.travelRawMinX = 0;
    part.travelRawMinY = 0;
    part.travelRawMaxX = -1;
    part.travelRawMaxY = -1;
    for (int j = 0; j < 2; ++j)
    {
        for (int s = 0; s < 4; ++s) part.travelStateIndex[j][s] = -1;
        part.travelNormalColor[j] = 0;
        part.hasTravelNormalColor[j] = false;
        part.travelDisabledColor[j] = 0;
        part.hasTravelDisabledColor[j] = false;
        part.travelNormalRaw[j] = {};
    }
}

static HIMAGELIST EnsureTravelDisabledImages(ClassicToolbar::Part &part, COLORREF color)
{
    if (part.travelImageW < 1 || part.travelImageH < 1) return nullptr;
    if (part.travelDisabledCacheValid && part.travelDisabledCacheColor == color && part.travelDisabledImages)
        return part.travelDisabledImages;
    ClearTravelDisabledCache(part);
    HIMAGELIST list = ImageList_Create(part.travelImageW, part.travelImageH, ILC_COLOR32 | ILC_MASK, 2, 0);
    if (!list) return nullptr;
    int added = 0;
    for (unsigned j = 0; j < 2; ++j)
    {
        if (part.travelNormalRaw[j].pixels.empty() || part.travelRawMaxX < part.travelRawMinX) continue;
        HICON icon = BuildIconFromCrop(part.travelNormalRaw[j], part.travelRawMinX, part.travelRawMinY,
                                       part.travelRawMaxX, part.travelRawMaxY,
                                       part.travelImageW, part.travelImageH, true, color);
        if (!icon) continue;
        int idx = ImageList_AddIcon(list, icon);
        DestroyIcon(icon);
        if (idx >= 0) { part.travelDisabledIndex[j] = idx; ++added; }
    }
    if (!added) { ImageList_Destroy(list); return nullptr; }
    part.travelDisabledImages = list;
    part.travelDisabledCacheColor = color;
    part.travelDisabledCacheValid = true;
    return list;
}

static void SetupNativeTravelIcons(ClassicToolbar::Part &part, HWND rebar, DWORD mask, UINT dpi,
                                   bool customColor, COLORREF color)
{
    ClearTravelPartImages(part);
    DWORD travelBits = mask & ((1u << ToolbarCount) | (1u << (ToolbarCount + 1)));
    if (!travelBits || !rebar) return;
    HWND travel = BackToolbar(rebar);
    if (!travel) return;
    LRESULT count = SendMessageW(travel, TB_BUTTONCOUNT, 0, 0);
    if (count <= 0) return;

    HIMAGELIST lists[4]{};
    lists[0] = reinterpret_cast<HIMAGELIST>(SendMessageW(travel, TB_GETIMAGELIST, 0, 0));
    lists[1] = reinterpret_cast<HIMAGELIST>(SendMessageW(travel, TB_GETHOTIMAGELIST, 0, 0));
    lists[2] = reinterpret_cast<HIMAGELIST>(SendMessageW(travel, TB_GETPRESSEDIMAGELIST, 0, 0));
    lists[3] = reinterpret_cast<HIMAGELIST>(SendMessageW(travel, TB_GETDISABLEDIMAGELIST, 0, 0));
    if (!lists[0]) return;

    TravelPixelBuffer bufs[2][4];
    bool hasAny = false;
    int uMinX = 256, uMinY = 256, uMaxX = -1, uMaxY = -1;
    int maxNonTransparent = 0;
    for (unsigned j = 0; j < 2; ++j)
    {
        if (!(mask & (1u << (ToolbarCount + j)))) continue;
        const int targetCmd = j == 0 ? 256 : 257;
        int imgIndex = -1;
        for (int i = 0; i < count && i < 16; ++i)
        {
            TBBUTTON button{};
            if (SendMessageW(travel, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&button)) &&
                button.idCommand == targetCmd && !(button.fsStyle & BTNS_SEP) &&
                button.iBitmap >= 0 && HIWORD(button.iBitmap) == 0)
            { imgIndex = LOWORD(button.iBitmap); break; }
        }
        if (imgIndex < 0) continue;
        for (int s = 0; s < 4; ++s)
        {
            if (!lists[s]) continue;
            HICON raw = ImageList_GetIcon(lists[s], imgIndex, ILD_TRANSPARENT);
            if (!raw) continue;
            bool ok = ExtractIconPixels(raw, bufs[j][s]);
            DestroyIcon(raw);
            if (!ok) { bufs[j][s] = {}; continue; }
            hasAny = true;
            uMinX = std::min(uMinX, bufs[j][s].minX); uMinY = std::min(uMinY, bufs[j][s].minY);
            uMaxX = std::max(uMaxX, bufs[j][s].maxX); uMaxY = std::max(uMaxY, bufs[j][s].maxY);
            maxNonTransparent = std::max(maxNonTransparent, bufs[j][s].nonTransparent);
        }
    }
    if (!hasAny || uMaxX < uMinX || uMaxY < uMinY) return;

    LRESULT nativeButton = SendMessageW(travel, TB_GETBUTTONSIZE, 0, 0);
    int maxW = LOWORD(nativeButton), maxH = HIWORD(nativeButton);
    if (maxW < 8 || maxW > 256) maxW = std::max(16, MulDiv(35, static_cast<int>(dpi), 96));
    if (maxH < 8 || maxH > 256) maxH = std::max(16, MulDiv(32, static_cast<int>(dpi), 96));

    const int bw = uMaxX - uMinX + 1, bh = uMaxY - uMinY + 1;
    int outW = bw, outH = bh;
    if (bw > maxW || bh > maxH)
    {
        if (bw * maxH >= bh * maxW) { outW = maxW; outH = std::max(1, (bh * maxW + bw / 2) / bw); }
        else { outH = maxH; outW = std::max(1, (bw * maxH + bh / 2) / bh); }
    }

    HIMAGELIST list = ImageList_Create(outW, outH, ILC_COLOR32 | ILC_MASK, 8, 0);
    if (!list) return;
    int added = 0;
    for (unsigned j = 0; j < 2; ++j)
    {
        for (int s = 0; s < 4; ++s)
        {
            if (bufs[j][s].pixels.empty()) continue;
            HICON icon = BuildIconFromCrop(bufs[j][s], uMinX, uMinY, uMaxX, uMaxY, outW, outH, customColor, color);
            if (!icon) continue;
            int idx = ImageList_AddIcon(list, icon);
            DestroyIcon(icon);
            if (idx >= 0) { part.travelStateIndex[j][s] = idx; ++added; }
        }
    }
    if (!added) { ImageList_Destroy(list); return; }
    part.travelImages = list;
    part.travelImageW = outW;
    part.travelImageH = outH;
    part.travelRawMinX = uMinX;
    part.travelRawMinY = uMinY;
    part.travelRawMaxX = uMaxX;
    part.travelRawMaxY = uMaxY;
    int minCircle = std::max(16, MulDiv(20, static_cast<int>(dpi), 96));
    part.travelSelfStyled = !customColor && bw >= minCircle && bh >= minCircle && maxNonTransparent * 4 >= bw * bh;
    for (unsigned j = 0; j < 2; ++j)
    {
        if (!bufs[j][0].pixels.empty())
        {
            part.hasTravelNormalColor[j] = SampleBufferIconColor(bufs[j][0], part.travelNormalColor[j]);
            part.travelNormalRaw[j] = std::move(bufs[j][0]);
        }
        if (!bufs[j][3].pixels.empty())
            part.hasTravelDisabledColor[j] = SampleBufferIconColor(bufs[j][3], part.travelDisabledColor[j]);
    }
}

static bool DrawTravelCustomItem(ClassicToolbar::Part &part, unsigned j, HDC dc, const RECT &rect,
                                 bool disabled, bool hot, bool pressed, bool altBackground,
                                 bool customColor, COLORREF renderedColor, unsigned action)
{
    if (j >= 2 || !part.travelImages || part.travelImageW < 1 || part.travelImageH < 1 || !dc) return false;
    int idx = -1;
    if (disabled)
    {
        COLORREF navBg{};
        bool hasBg = ReadToolbarBackground(part.toolbar, navBg);
        bool useNativeDisabled = !customColor && part.travelSelfStyled && part.travelStateIndex[j][3] >= 0;
        if (useNativeDisabled && hasBg && part.hasTravelDisabledColor[j] &&
            IconContrast(part.travelDisabledColor[j], navBg) < 1.8)
            useNativeDisabled = false;
        if (!useNativeDisabled)
        {
            if (customColor)
                return part.travelStateIndex[j][0] >= 0 &&
                       DrawFadedCommand(part.travelImages, part.travelStateIndex[j][0], dc, rect);
            if (!part.travelSelfStyled)
            {
                COLORREF disabledTheme{};
                if (TryGetToolbarThemeDisabledColor(part.toolbar, disabledTheme))
                {
                    HIMAGELIST disabledList = EnsureTravelDisabledImages(part, disabledTheme);
                    if (disabledList && part.travelDisabledIndex[j] >= 0)
                        return DrawCenteredPartIcon(disabledList, part.travelDisabledIndex[j], dc, rect);
                }
                if (hasBg && (!part.hasTravelNormalColor[j] || IconContrast(part.travelNormalColor[j], navBg) < 2.5))
                {
                    COLORREF fallbackColor = static_cast<COLORREF>(
                        ReadableIconColor(renderedColor, navBg, GetSysColor(COLOR_WINDOWTEXT)));
                    HIMAGELIST fallbackList = EnsureTravelDisabledImages(part, fallbackColor);
                    if (fallbackList && part.travelDisabledIndex[j] >= 0)
                        return DrawFadedCommand(fallbackList, part.travelDisabledIndex[j], dc, rect);
                }
            }
            return part.travelStateIndex[j][0] >= 0 &&
                   DrawFadedCommand(part.travelImages, part.travelStateIndex[j][0], dc, rect);
        }
        idx = part.travelStateIndex[j][3];
    }
    else if (pressed)
    {
        idx = part.travelStateIndex[j][2] >= 0 ? part.travelStateIndex[j][2] :
              (part.travelStateIndex[j][1] >= 0 ? part.travelStateIndex[j][1] : part.travelStateIndex[j][0]);
    }
    else if (hot)
    {
        idx = part.travelStateIndex[j][1] >= 0 ? part.travelStateIndex[j][1] : part.travelStateIndex[j][0];
    }
    else
    {
        idx = part.travelStateIndex[j][0];
    }
    if (idx < 0) return false;

    if (!part.travelSelfStyled && (pressed || hot))
    {
        if (altBackground &&
            DrawFolderCommand(part.toolbar, part.travelImages, idx, action, false, customColor, renderedColor,
                              dc, rect, pressed))
            return true;
        if (!altBackground)
        {
            HTHEME theme = OpenThemeData(part.toolbar, L"Toolbar");
            if (theme)
            {
                DrawThemeBackground(theme, dc, TP_BUTTON, pressed ? TS_PRESSED : TS_HOT, &rect, nullptr);
                CloseThemeData(theme);
            }
        }
    }

    int x = rect.left + (rect.right - rect.left - part.travelImageW) / 2;
    int y = rect.top + (rect.bottom - rect.top - part.travelImageH) / 2;
    return ImageList_Draw(part.travelImages, idx, dc, x, y, ILD_TRANSPARENT) != FALSE;
}

static HICON NativeTravelIcon(HWND rebar, unsigned travelIndex, int size, bool customColor, COLORREF color)
{
    if (travelIndex >= 2 || !rebar || size < 8 || size > 256) return nullptr;
    HWND travel = BackToolbar(rebar);
    if (!travel) return nullptr;
    LRESULT count = SendMessageW(travel, TB_BUTTONCOUNT, 0, 0);
    const int targetCmd = travelIndex == 0 ? 256 : 257;
    HIMAGELIST images = reinterpret_cast<HIMAGELIST>(SendMessageW(travel, TB_GETIMAGELIST, 0, 0));
    if (!images) return nullptr;
    for (int i = 0; i < count && i < 16; ++i)
    {
        TBBUTTON button{};
        if (!SendMessageW(travel, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&button)) ||
            button.idCommand != targetCmd || (button.fsStyle & BTNS_SEP) ||
            button.iBitmap < 0 || HIWORD(button.iBitmap) != 0) continue;
        HICON raw = ImageList_GetIcon(images, LOWORD(button.iBitmap), ILD_TRANSPARENT);
        if (!raw) continue;
        HICON fitted = FitExtractedTravelIcon(raw, size, customColor, color);
        DestroyIcon(raw);
        return fitted;
    }
    return nullptr;
}
static bool RecolorDefaultIcons(ClassicToolbar::Part &part, COLORREF color, HWND rebar, bool customColor, bool refreshNative)
{
    for (unsigned i = 0; i < FullToolbarCount; ++i)
    {
        DWORD bit = 1u << i;
        bool isDefault = (part.defaultIcons & bit) != 0;
        bool isNativeTravel = refreshNative && (part.nativeTravelIcons & bit) != 0;
        if (!isDefault && !isNativeTravel) continue;
        int width{}, height{};
        if (!ImageList_GetIconSize(part.images, &width, &height) || width != height) return false;
        HICON icon{};
        if (i < ToolbarCount) icon = DefaultIcon(i, width, color);
        else
        {
            icon = NativeTravelIcon(rebar, i - ToolbarCount, width, customColor, color);
            if (!icon) icon = TravelActionIcon(i - ToolbarCount, width, color);
        }
        if (!icon) return false;
        int result = ImageList_ReplaceIcon(part.images, part.imageIndex[i], icon);
        DestroyIcon(icon);
        if (result < 0) return false;
    }
    part.renderedColor = color;
    ClearStateCache(part);
    InvalidateRect(part.toolbar, nullptr, FALSE);
    return true;
}

static HIMAGELIST EnsureStateImageList(ClassicToolbar::Part &part, unsigned slot, DWORD partMask, COLORREF color)
{
    if (slot >= 3 || !part.images) return nullptr;
    auto &cache = part.stateCache[slot];
    if (cache.valid && cache.color == color && cache.images) return cache.images;
    if (cache.images) ImageList_Destroy(cache.images);
    cache.images = nullptr;
    cache.valid = false;
    int width{}, height{};
    if (!ImageList_GetIconSize(part.images, &width, &height) || width < 1 || height < 1 || width != height)
        return nullptr;
    int maxIndex = -1;
    for (unsigned i = 0; i < FullToolbarCount; ++i)
        if ((partMask & (1u << i)) && part.imageIndex[i] > maxIndex) maxIndex = part.imageIndex[i];
    if (maxIndex < 0) return nullptr;
    HIMAGELIST list = ImageList_Create(width, height, ILC_COLOR32 | ILC_MASK, maxIndex + 1, 0);
    if (!list) return nullptr;
    for (int idx = 0; idx <= maxIndex; ++idx)
    {
        unsigned matched = FullToolbarCount;
        for (unsigned i = 0; i < FullToolbarCount; ++i)
            if ((partMask & (1u << i)) && part.imageIndex[i] == idx) { matched = i; break; }
        HICON icon{};
        if (matched < FullToolbarCount && (part.defaultIcons & (1u << matched)))
            icon = matched < ToolbarCount ? DefaultIcon(matched, width, color) :
                                            TravelActionIcon(matched - ToolbarCount, width, color);
        else
            icon = ImageList_GetIcon(part.images, idx, ILD_TRANSPARENT);
        int added = icon ? ImageList_AddIcon(list, icon) : -1;
        if (icon) DestroyIcon(icon);
        if (added != idx) { ImageList_Destroy(list); return nullptr; }
    }
    cache.images = list;
    cache.color = color;
    cache.valid = true;
    return list;
}

static bool SampleRectBackgroundColor(HDC dc, const RECT &rect, uint32_t &bg)
{
    uint32_t samples[9]{};
    size_t count = 0;
    for (int row = 1; row <= 3; ++row)
        for (int col = 1; col <= 3; ++col)
        {
            COLORREF pixel = GetPixel(dc, rect.left + (rect.right - rect.left) * col / 4,
                                      rect.top + (rect.bottom - rect.top) * row / 4);
            if (pixel != CLR_INVALID) samples[count++] = static_cast<uint32_t>(pixel);
        }
    return MedianBackgroundColor(samples, count, bg);
}

static bool DrawThemedStateCommand(ClassicToolbar::Part &part, unsigned action, DWORD partMask, HDC dc,
                                   const RECT &rect, bool disabled, bool hot, bool pressed)
{
    if (!dc || !part.toolbar || !part.images || !(part.defaultIcons & (1u << action))) return false;
    if (disabled)
    {
        COLORREF disabledTheme{};
        if (!TryGetToolbarThemeDisabledColor(part.toolbar, disabledTheme)) return false;
        HIMAGELIST list = EnsureStateImageList(part, 2u, partMask, disabledTheme);
        return DrawCenteredPartIcon(list, part.imageIndex[action], dc, rect);
    }
    HTHEME theme = OpenThemeData(part.toolbar, L"Toolbar");
    if (!theme) return false;
    COLORREF normalTheme{};
    bool hasNormal = SUCCEEDED(GetThemeColor(theme, TP_BUTTON, TS_NORMAL, TMT_TEXTCOLOR, &normalTheme));
    bool handled = false;
    if (hot || pressed)
    {
        const int state = pressed ? TS_PRESSED : TS_HOT;
        COLORREF stateTheme{};
        if (hasNormal && SUCCEEDED(GetThemeColor(theme, TP_BUTTON, state, TMT_TEXTCOLOR, &stateTheme)) &&
            stateTheme != normalTheme &&
            (IsThemePartDefined(theme, TP_BUTTON, state) || IsThemePartDefined(theme, TP_BUTTON, 0)) &&
            SUCCEEDED(DrawThemeBackground(theme, dc, TP_BUTTON, state, &rect, nullptr)))
        {
            COLORREF iconInk = stateTheme;
            uint32_t bg{};
            if (SampleRectBackgroundColor(dc, rect, bg) && IconContrast(iconInk, bg) < 3.0)
                iconInk = static_cast<COLORREF>(ReadableIconColor(part.renderedColor, bg, GetSysColor(COLOR_WINDOWTEXT)));
            HIMAGELIST list = (iconInk != part.renderedColor) ?
                EnsureStateImageList(part, pressed ? 1u : 0u, partMask, iconInk) : part.images;
            handled = DrawCenteredPartIcon(list, part.imageIndex[action], dc, rect);
        }
    }
    CloseThemeData(theme);
    return handled;
}

static bool DrawCenteredPressedCommand(const ClassicToolbar::Part &part, unsigned action, HDC dc, const RECT &rect)
{
    if (!dc || !part.toolbar || !part.images || action >= FullToolbarCount || part.imageIndex[action] < 0)
        return false;
    HTHEME theme = OpenThemeData(part.toolbar, L"Toolbar");
    if (!theme) return false;
    bool handled = (IsThemePartDefined(theme, TP_BUTTON, TS_PRESSED) || IsThemePartDefined(theme, TP_BUTTON, 0)) &&
                   SUCCEEDED(DrawThemeBackground(theme, dc, TP_BUTTON, TS_PRESSED, &rect, nullptr)) &&
                   DrawCenteredPartIcon(part.images, part.imageIndex[action], dc, rect);
    CloseThemeData(theme);
    return handled;
}
static void SyncUpBand(ClassicToolbar *t, HWND rebar, bool forceRefresh);
static void RefreshDefaultIconColors(ClassicToolbar *toolbar, bool force)
{
    ULONGLONG now = GetTickCount64();
    if (!force && toolbar->lastColorCheck && now - toolbar->lastColorCheck < 2000u) return;
    toolbar->lastColorCheck = now;
    for (auto &part : toolbar->parts)
    {
        if (!part.toolbar || !part.images || (!part.defaultIcons && !part.nativeTravelIcons)) continue;
        if (force && part.nativeTravelIcons)
            SetupNativeTravelIcons(part, toolbar->rebar, part.nativeTravelIcons, toolbar->dpi,
                                   toolbar->settings.customColor,
                                   toolbar->settings.customColor ? toolbar->settings.iconColor : part.renderedColor);
        if (toolbar->settings.customColor)
        {
            if (part.renderedColor != toolbar->settings.iconColor || force)
                RecolorDefaultIcons(part, toolbar->settings.iconColor, toolbar->rebar, true, true);
            continue;
        }
        COLORREF background{};
        if (!ReadToolbarBackground(part.toolbar, background))
        {
            if (force && part.nativeTravelIcons) RecolorDefaultIcons(part, part.renderedColor, toolbar->rebar, false, true);
            continue;
        }
        COLORREF preferred = toolbar->iconColor;
        if (IconContrast(preferred, background) < 3.0)
        {
            // A dark image-list background can dominate the Back icon. If the
            // currently chosen color is already readable, retain it until a
            // theme change; otherwise try the contrasting pixels in that icon.
            if (!force && IconContrast(part.renderedColor, background) >= 3.0)
                preferred = part.renderedColor;
            else
            {
                COLORREF sampled{};
                if (SampleNavigationIconColor(toolbar->rebar, sampled, &background)) preferred = sampled;
            }
        }
        COLORREF color = static_cast<COLORREF>(ReadableIconColor(preferred, background,
                                                                 GetSysColor(COLOR_WINDOWTEXT)));
        if (color != part.renderedColor || (force && part.nativeTravelIcons))
            RecolorDefaultIcons(part, color, toolbar->rebar, false, force);
    }
    SyncUpBand(toolbar, toolbar->rebar, force);
}
// The original two parts retain their indices: middle=0, right=1; new left=2.
static unsigned ToolbarPart(const ToolbarSettings &settings, DWORD bit)
{ return (settings.right & bit) ? 1u : ((settings.left & bit) ? 2u : 0u); }
static unsigned ActionPart(const ToolbarSettings &settings, unsigned action)
{
    if (action < ToolbarCount) return ToolbarPart(settings, 1u << action);
    unsigned pos = settings.travelPos[action - ToolbarCount];
    return pos == 1 ? 0u : (pos == 2 ? 1u : 2u);
}
static DWORD HostedToolbarMask(const ToolbarSettings &settings)
{ return (settings.enabled & ToolbarMask) | ((settings.travelMask & 3u) << ToolbarCount); }
static DWORD ToolbarPartMask(const ToolbarSettings &settings, unsigned part)
{
    DWORD mask = part == 1 ? settings.right : part == 2 ? settings.left & ~settings.right :
        ~(settings.left | settings.right);
    DWORD result = settings.enabled & mask & ToolbarMask;
    for (unsigned j = 0; j < 2; ++j)
    {
        unsigned action = ToolbarCount + j;
        if ((settings.travelMask & (1u << j)) && ActionPart(settings, action) == part) result |= (1u << action);
    }
    return result;
}
static DWORD SpacerPartMask(const ToolbarSettings &settings, unsigned part)
{
    DWORD mask = part == 1 ? settings.spacerRight : part == 2 ? (settings.spacerLeft & ~settings.spacerRight) :
        ~(settings.spacerLeft | settings.spacerRight);
    return settings.spacerEnabled & mask & SpacerMask;
}
static bool PartHasContent(const ToolbarSettings &settings, unsigned part)
{
    return ToolbarPartMask(settings, part) != 0 || SpacerPartMask(settings, part) != 0;
}
static bool HasAnyToolbarContent(const ToolbarSettings &settings)
{
    return HostedToolbarMask(settings) != 0 || (settings.spacerEnabled & SpacerMask) != 0;
}
constexpr UINT spacerCommandBase = commandBase + 32;
static bool FindToolbarBand(HWND rebar, HWND toolbar, UINT id, int &result);
static void RestoreFlexBandMin(HWND rebar, HWND &savedWindow, UINT &savedMin, bool &hasSaved)
{
    if (!hasSaved || !rebar || !IsWindow(rebar) || !savedWindow || !IsWindow(savedWindow))
    {
        savedWindow = nullptr;
        savedMin = 0;
        hasSaved = false;
        return;
    }
    LRESULT count = SendMessageW(rebar, RB_GETBANDCOUNT, 0, 0);
    for (int i = 0; i < count && i < 128; ++i)
    {
        REBARBANDINFOW info{};
        info.cbSize = sizeof(info);
        info.fMask = RBBIM_CHILD | RBBIM_CHILDSIZE;
        if (SendMessageW(rebar, RB_GETBANDINFOW, i, reinterpret_cast<LPARAM>(&info)) && info.hwndChild == savedWindow)
        {
            if (info.cxMinChild != savedMin)
            {
                REBARBANDINFOW restore{};
                restore.cbSize = sizeof(restore);
                restore.fMask = RBBIM_CHILDSIZE;
                restore.cxMinChild = savedMin;
                restore.cyMinChild = info.cyMinChild;
                SendMessageW(rebar, RB_SETBANDINFOW, i, reinterpret_cast<LPARAM>(&restore));
            }
            break;
        }
    }
    savedWindow = nullptr;
    savedMin = 0;
    hasSaved = false;
}
static void AdjustResponsiveLayout(ClassicToolbar *t)
{
    if (!t || !t->rebar || !IsWindow(t->rebar) || t->responsiveBusy) return;
    struct BusyGuard { bool &flag; ~BusyGuard() { flag = false; } };
    t->responsiveBusy = true;
    BusyGuard guard{t->responsiveBusy};

    RECT rc{};
    if (!GetClientRect(t->rebar, &rc) || rc.right <= 0) return;
    UINT available = static_cast<UINT>(rc.right);
    LRESULT bandCount = SendMessageW(t->rebar, RB_GETBANDCOUNT, 0, 0);
    if (bandCount <= 0 || bandCount > 256) return;

    int addrIdx = -1, searchIdx = -1;
    HWND addrHwnd{}, searchHwnd{};
    UINT addrCx{}, addrCy{}, searchCx{}, searchCy{};
    UINT otherFixedMin = 0;
    for (int i = 0; i < bandCount; ++i)
    {
        REBARBANDINFOW info{};
        info.cbSize = sizeof(info);
        info.fMask = RBBIM_CHILD | RBBIM_CHILDSIZE | RBBIM_SIZE | RBBIM_STYLE | RBBIM_HEADERSIZE;
        if (!SendMessageW(t->rebar, RB_GETBANDINFOW, i, reinterpret_cast<LPARAM>(&info))) continue;
        bool ours = false;
        for (const auto &part : t->parts)
            if (part.toolbar && info.hwndChild == part.toolbar) { ours = true; break; }
        if (ours) continue;
        if (info.fStyle & RBBS_HIDDEN) continue;
        if (IsClass(info.hwndChild, L"Address Band Root"))
        {
            addrIdx = i; addrHwnd = info.hwndChild; addrCx = info.cx; addrCy = info.cyMinChild;
            if (!t->hasSavedAddrMin || t->savedAddr != addrHwnd)
            {
                t->savedAddr = addrHwnd; t->savedAddrMin = info.cxMinChild; t->hasSavedAddrMin = true;
            }
            continue;
        }
        if (IsClass(info.hwndChild, L"UniversalSearchBand"))
        {
            searchIdx = i; searchHwnd = info.hwndChild; searchCx = info.cx; searchCy = info.cyMinChild;
            if (!t->hasSavedSearchMin || t->savedSearch != searchHwnd)
            {
                t->savedSearch = searchHwnd; t->savedSearchMin = info.cxMinChild; t->hasSavedSearchMin = true;
            }
            continue;
        }
        otherFixedMin += std::max(info.cxMinChild + info.cxHeader, info.cx);
    }

    UINT fullPartsMin = 0;
    for (const auto &part : t->parts)
        if (part.toolbar && part.bandInserted) fullPartsMin += part.fullWidth + part.headerWidth;
    UINT origFlexTotal = (addrIdx >= 0 ? t->savedAddrMin : 0u) + (searchIdx >= 0 ? t->savedSearchMin : 0u);
    UINT requiredTotal = otherFixedMin + fullPartsMin + origFlexTotal;

    DWORD targetCollapsed = 0;
    if (requiredTotal > available && t->spacerSlotWidth > 0)
    {
        UINT deficit = requiredTotal - available;
        // Collapse trailing Space containers first so real command icons and Address/Search keep room.
        const unsigned sideOrder[3] = {1u, 0u, 2u};
        for (unsigned side : sideOrder)
        {
            DWORD spMask = t->parts[side].spacerMask;
            if (!spMask) continue;
            for (int slot = static_cast<int>(SpacerCount) - 1; slot >= 0 && deficit > 0; --slot)
            {
                if (!(spMask & (1u << slot))) continue;
                targetCollapsed |= (1u << slot);
                deficit = deficit > t->spacerSlotWidth ? (deficit - t->spacerSlotWidth) : 0u;
            }
        }
    }

    if (targetCollapsed != t->collapsedSpacers)
    {
        DWORD diff = targetCollapsed ^ t->collapsedSpacers;
        t->collapsedSpacers = targetCollapsed;
        for (unsigned side = 0; side < 3; ++side)
        {
            auto &part = t->parts[side];
            if (!part.toolbar || !part.bandInserted || !(part.spacerMask & diff)) continue;
            for (unsigned slot = 0; slot < SpacerCount; ++slot)
            {
                if (!(part.spacerMask & (1u << slot))) continue;
                bool hide = (targetCollapsed & (1u << slot)) != 0;
                SendMessageW(part.toolbar, TB_HIDEBUTTON, spacerCommandBase + slot, MAKELONG(hide ? TRUE : FALSE, 0));
            }
            SendMessageW(part.toolbar, TB_AUTOSIZE, 0, 0);
            SIZE size{};
            bool hasVisible = (part.commandMask != 0) || ((part.spacerMask & ~targetCollapsed) != 0);
            int bandIndex = -1;
            if (FindToolbarBand(t->rebar, part.toolbar, part.bandId, bandIndex) && bandIndex >= 0)
            {
                if (!hasVisible)
                {
                    if (!part.responsiveHidden)
                    {
                        SendMessageW(t->rebar, RB_SHOWBAND, bandIndex, FALSE);
                        part.responsiveHidden = true;
                    }
                }
                else
                {
                    if (part.responsiveHidden)
                    {
                        SendMessageW(t->rebar, RB_SHOWBAND, bandIndex, TRUE);
                        part.responsiveHidden = false;
                    }
                    if (SendMessageW(part.toolbar, TB_GETMAXSIZE, 0, reinterpret_cast<LPARAM>(&size)) && size.cx > 0)
                    {
                        REBARBANDINFOW upd{};
                        upd.cbSize = sizeof(upd);
                        upd.fMask = RBBIM_CHILDSIZE | RBBIM_SIZE;
                        upd.cxMinChild = static_cast<UINT>(size.cx);
                        upd.cyMinChild = static_cast<UINT>(std::max<LONG>(1, size.cy));
                        upd.cx = static_cast<UINT>(size.cx) + part.headerWidth;
                        SendMessageW(t->rebar, RB_SETBANDINFOW, bandIndex, reinterpret_cast<LPARAM>(&upd));
                    }
                }
            }
        }
    }

    UINT currentPartsMin = 0;
    for (unsigned side = 0; side < 3; ++side)
    {
        const auto &part = t->parts[side];
        if (!part.toolbar || !part.bandInserted || part.responsiveHidden) continue;
        SIZE size{};
        if (SendMessageW(part.toolbar, TB_GETMAXSIZE, 0, reinterpret_cast<LPARAM>(&size)) && size.cx > 0)
            currentPartsMin += static_cast<UINT>(size.cx) + part.headerWidth;
    }

    UINT fixedNow = otherFixedMin + currentPartsMin;
    UINT spaceForFlex = available > fixedNow ? (available - fixedNow) : 0u;
    UINT minFloor = static_cast<UINT>(MulDiv(48, static_cast<int>(t->dpi), 96));

    if (addrIdx >= 0)
    {
        UINT targetMin = t->savedAddrMin;
        if (spaceForFlex < origFlexTotal && origFlexTotal > 0)
        {
            UINT share = static_cast<UINT>(static_cast<ULONGLONG>(spaceForFlex) * t->savedAddrMin / origFlexTotal);
            targetMin = std::min(t->savedAddrMin, std::max(std::min(minFloor, t->savedAddrMin), share));
        }
        REBARBANDINFOW cur{}; cur.cbSize = sizeof(cur); cur.fMask = RBBIM_CHILDSIZE;
        if (SendMessageW(t->rebar, RB_GETBANDINFOW, addrIdx, reinterpret_cast<LPARAM>(&cur)) &&
            cur.cxMinChild != targetMin)
        {
            REBARBANDINFOW upd{}; upd.cbSize = sizeof(upd);
            upd.fMask = RBBIM_CHILDSIZE | (targetMin < t->savedAddrMin && addrCx > targetMin ? RBBIM_SIZE : 0u);
            upd.cxMinChild = targetMin;
            upd.cyMinChild = addrCy;
            if (upd.fMask & RBBIM_SIZE) upd.cx = targetMin;
            SendMessageW(t->rebar, RB_SETBANDINFOW, addrIdx, reinterpret_cast<LPARAM>(&upd));
        }
    }
    if (searchIdx >= 0)
    {
        UINT targetMin = t->savedSearchMin;
        if (spaceForFlex < origFlexTotal && origFlexTotal > 0)
        {
            UINT share = static_cast<UINT>(static_cast<ULONGLONG>(spaceForFlex) * t->savedSearchMin / origFlexTotal);
            targetMin = std::min(t->savedSearchMin, std::max(std::min(minFloor, t->savedSearchMin), share));
        }
        REBARBANDINFOW cur{}; cur.cbSize = sizeof(cur); cur.fMask = RBBIM_CHILDSIZE;
        if (SendMessageW(t->rebar, RB_GETBANDINFOW, searchIdx, reinterpret_cast<LPARAM>(&cur)) &&
            cur.cxMinChild != targetMin)
        {
            REBARBANDINFOW upd{}; upd.cbSize = sizeof(upd);
            upd.fMask = RBBIM_CHILDSIZE | (targetMin < t->savedSearchMin && searchCx > targetMin ? RBBIM_SIZE : 0u);
            upd.cxMinChild = targetMin;
            upd.cyMinChild = searchCy;
            if (upd.fMask & RBBIM_SIZE) upd.cx = targetMin;
            SendMessageW(t->rebar, RB_SETBANDINFOW, searchIdx, reinterpret_cast<LPARAM>(&upd));
        }
    }
}
static bool IsAddressRefreshCommand(int id)
{
    return id >= 100 && id <= 102;
}

static bool HasVisibleNonRefreshButton(HWND tb)
{
    LRESULT count = SendMessageW(tb, TB_BUTTONCOUNT, 0, 0);
    for (LRESULT i = 0; i < count; ++i)
    {
        TBBUTTON btn{};
        if (SendMessageW(tb, TB_GETBUTTON, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&btn)) &&
            !IsAddressRefreshCommand(btn.idCommand) && !(btn.fsState & TBSTATE_HIDDEN))
            return true;
    }
    return false;
}

static void RelayoutAddressRoot(HWND addressRoot)
{
    if (!addressRoot || !IsWindow(addressRoot)) return;
    RECT rc{};
    if (GetClientRect(addressRoot, &rc) && rc.right > rc.left && rc.bottom > rc.top)
        SendMessageW(addressRoot, WM_SIZE, SIZE_RESTORED, MAKELPARAM(rc.right - rc.left, rc.bottom - rc.top));
}

static bool SyncAddressRefreshVisibility(ClassicToolbar *t, HWND tb)
{
    if (!t || !tb || !IsWindow(tb)) return false;
    bool changed = false;
    LRESULT count = SendMessageW(tb, TB_BUTTONCOUNT, 0, 0);
    for (LRESULT i = 0; i < count; ++i)
    {
        TBBUTTON btn{};
        if (!SendMessageW(tb, TB_GETBUTTON, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&btn)) ||
            !IsAddressRefreshCommand(btn.idCommand))
            continue;
        unsigned bit = 1u << static_cast<unsigned>(btn.idCommand - 100);
        if (!(btn.fsState & TBSTATE_HIDDEN))
        {
            t->addressRefreshWantedMask |= bit;
            SendMessageW(tb, TB_HIDEBUTTON, static_cast<WPARAM>(btn.idCommand), MAKELPARAM(TRUE, 0));
            changed = true;
        }
    }
    bool keepToolbarVisible = HasVisibleNonRefreshButton(tb);
    if (keepToolbarVisible && !IsWindowVisible(tb))
    {
        ShowWindow(tb, SW_SHOWNOACTIVATE);
        changed = true;
    }
    else if (!keepToolbarVisible && IsWindowVisible(tb))
    {
        ShowWindow(tb, SW_HIDE);
        changed = true;
    }
    return changed;
}

static LRESULT CALLBACK AddressRefreshProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
{
    ToolbarCallLock callLock;
    auto *t = reinterpret_cast<ClassicToolbar *>(data);
    if (msg == TB_HIDEBUTTON && IsAddressRefreshCommand(static_cast<int>(w)))
    {
        bool wantShow = LOWORD(l) == 0;
        unsigned bit = 1u << static_cast<unsigned>(w - 100);
        if (t)
        {
            if (wantShow) t->addressRefreshWantedMask |= bit;
            else t->addressRefreshWantedMask &= ~bit;
        }
        if (wantShow)
        {
            DefSubclassProc(hwnd, TB_HIDEBUTTON, w, MAKELPARAM(TRUE, 0));
            return TRUE;
        }
    }
    if (msg == TB_SETSTATE && IsAddressRefreshCommand(static_cast<int>(w)))
    {
        bool wantShow = (LOWORD(l) & TBSTATE_HIDDEN) == 0;
        unsigned bit = 1u << static_cast<unsigned>(w - 100);
        if (t)
        {
            if (wantShow) t->addressRefreshWantedMask |= bit;
            else t->addressRefreshWantedMask &= ~bit;
        }
        l = MAKELPARAM(LOWORD(l) | TBSTATE_HIDDEN, HIWORD(l));
    }
    if (msg == TB_ADDBUTTONSW || msg == TB_INSERTBUTTONW)
    {
        LRESULT res = DefSubclassProc(hwnd, msg, w, l);
        if (t && SyncAddressRefreshVisibility(t, hwnd)) RelayoutAddressRoot(t->addressRoot);
        return res;
    }
    if (msg == TB_HIDEBUTTON && !IsAddressRefreshCommand(static_cast<int>(w)))
    {
        LRESULT res = DefSubclassProc(hwnd, msg, w, l);
        if (t && SyncAddressRefreshVisibility(t, hwnd)) RelayoutAddressRoot(t->addressRoot);
        return res;
    }
    if ((msg == TB_GETMAXSIZE || msg == TB_GETIDEALSIZE) && l && !HasVisibleNonRefreshButton(hwnd))
    {
        *reinterpret_cast<SIZE *>(l) = SIZE{0, 0};
        return TRUE;
    }
    if (msg == WM_WINDOWPOSCHANGING && l && !HasVisibleNonRefreshButton(hwnd))
    {
        auto *pos = reinterpret_cast<WINDOWPOS *>(l);
        pos->flags = (pos->flags & ~SWP_SHOWWINDOW) | SWP_HIDEWINDOW;
        pos->cx = 0;
        pos->cy = 0;
    }
    if (msg == WM_SHOWWINDOW && w && !HasVisibleNonRefreshButton(hwnd)) return 0;
    if (msg == WM_NCDESTROY)
    {
        RemoveWindowSubclass(hwnd, AddressRefreshProc, addressRefreshSubclass);
        if (t && t->addressRefresh == hwnd)
        {
            t->addressRefresh = nullptr;
            t->addressRefreshSubclassed = false;
            t->addressRefreshWantedMask = 0;
        }
    }
    return DefSubclassProc(hwnd, msg, w, l);
}

static bool IsAddressRefreshToolbar(HWND tb)
{
    if (!tb || !IsWindow(tb) || !IsClass(tb, TOOLBARCLASSNAMEW) || IsClass(GetParent(tb), L"Breadcrumb Parent"))
        return false;
    LRESULT count = SendMessageW(tb, TB_BUTTONCOUNT, 0, 0);
    if (count < 1 || count > 8) return false;
    for (LRESULT i = 0; i < count; ++i)
    {
        TBBUTTON btn{};
        if (SendMessageW(tb, TB_GETBUTTON, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&btn)) &&
            IsAddressRefreshCommand(btn.idCommand))
            return true;
    }
    return false;
}

static HWND FindAddressRefreshIn(HWND parent, int depth)
{
    if (!parent || depth > 2) return nullptr;
    HWND child = nullptr;
    while ((child = FindWindowExW(parent, child, nullptr, nullptr)) != nullptr)
    {
        if (IsClass(child, L"Breadcrumb Parent")) continue;
        if (IsAddressRefreshToolbar(child)) return child;
        HWND nested = FindAddressRefreshIn(child, depth + 1);
        if (nested) return nested;
    }
    return nullptr;
}

static void RestoreAddressRefresh(ClassicToolbar *t)
{
    if (!t) return;
    HWND tb = t->addressRefresh;
    HWND root = t->addressRoot;
    unsigned wanted = t->addressRefreshWantedMask;
    if (tb && IsWindow(tb))
    {
        if (t->addressRefreshSubclassed)
            RemoveWindowSubclass(tb, AddressRefreshProc, addressRefreshSubclass);
        for (unsigned k = 0; k < 3; ++k)
        {
            if (wanted & (1u << k))
                SendMessageW(tb, TB_HIDEBUTTON, static_cast<WPARAM>(100u + k), MAKELPARAM(FALSE, 0));
        }
        ShowWindow(tb, SW_SHOWNOACTIVATE);
    }
    t->addressRefreshSubclassed = false;
    t->addressRefreshWantedMask = 0;
    t->addressRefresh = nullptr;
    t->addressRoot = nullptr;
    RelayoutAddressRoot(root);
}

static void SyncAddressRefresh(ClassicToolbar *t, HWND rebar)
{
    if (!t || !rebar || !IsWindow(rebar)) return;
    bool wantHide = (t->settings.enabled & (1u << static_cast<unsigned>(FileAction::Refresh))) != 0;
    if (!wantHide)
    {
        if (t->addressRefresh || t->addressRefreshSubclassed) RestoreAddressRefresh(t);
        return;
    }
    HWND root = FindWindowExW(rebar, nullptr, L"Address Band Root", nullptr);
    if (!root || !IsWindow(root))
    {
        if (t->addressRefresh || t->addressRefreshSubclassed) RestoreAddressRefresh(t);
        return;
    }
    HWND cur = t->addressRefresh;
    bool ownedByRoot = cur && (GetParent(cur) == root || GetParent(GetParent(cur)) == root || GetParent(GetParent(GetParent(cur))) == root);
    HWND tb = (ownedByRoot && IsAddressRefreshToolbar(cur)) ? cur : FindAddressRefreshIn(root, 0);
    if (!tb) return;
    if (t->addressRefresh && t->addressRefresh != tb) RestoreAddressRefresh(t);
    t->addressRoot = root;
    t->addressRefresh = tb;
    bool changed = false;
    if (!t->addressRefreshSubclassed &&
        SetWindowSubclass(tb, AddressRefreshProc, addressRefreshSubclass, reinterpret_cast<DWORD_PTR>(t)))
    {
        t->addressRefreshSubclassed = true;
        changed = true;
    }
    if (t->addressRefreshSubclassed && SyncAddressRefreshVisibility(t, tb))
        changed = true;
    if (changed) RelayoutAddressRoot(root);
}

static void ClearUpStateImages(ClassicToolbar *t)
{
    if (!t) return;
    for (unsigned i = 0; i < 4; ++i)
    {
        if (t->upStateImages[i]) ImageList_Destroy(t->upStateImages[i]);
        t->upStateImages[i] = nullptr;
        t->upStateColors[i] = 0;
        t->upStateValid[i] = false;
    }
}

static void ClearUpBandData(ClassicToolbar *t)
{
    if (!t) return;
    ClearUpStateImages(t);
    t->upSourcePixels.clear();
    t->upSourceW = 0;
    t->upSourceH = 0;
    t->upHasSource = false;
}

static COLORREF ActiveCommandIconColor(const ClassicToolbar *t)
{
    if (!t) return 0u;
    if (t->settings.customColor) return t->settings.iconColor;
    for (const auto &part : t->parts)
        if (part.toolbar && part.images) return part.renderedColor;
    return InitialClassicIconColor(t->rebar, t->iconColor);
}

static bool LoadUpSource(ClassicToolbar *t)
{
    if (!t || !t->upToolbar || !IsWindow(t->upToolbar)) return false;
    ClearUpBandData(t);
    HIMAGELIST iml = reinterpret_cast<HIMAGELIST>(SendMessageW(t->upToolbar, TB_GETIMAGELIST, 0, 0));
    LRESULT count = SendMessageW(t->upToolbar, TB_BUTTONCOUNT, 0, 0);
    if (!iml || count < 1) return false;
    int imgIndex = -1;
    for (LRESULT i = 0; i < count && i < 8; ++i)
    {
        TBBUTTON btn{};
        if (SendMessageW(t->upToolbar, TB_GETBUTTON, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&btn)) &&
            !(btn.fsStyle & BTNS_SEP) && btn.iBitmap >= 0 && HIWORD(btn.iBitmap) == 0)
        {
            imgIndex = LOWORD(btn.iBitmap);
            if (btn.idCommand == 256) break;
        }
    }
    if (imgIndex < 0) return false;
    HICON raw = ImageList_GetIcon(iml, imgIndex, ILD_TRANSPARENT);
    if (!raw) return false;
    TravelPixelBuffer buf{};
    bool ok = ExtractIconPixels(raw, buf) && buf.w >= 1 && buf.h >= 1;
    DestroyIcon(raw);
    if (!ok) return false;
    t->upSourcePixels = std::move(buf.pixels);
    t->upSourceW = buf.w;
    t->upSourceH = buf.h;
    t->upHasSource = true;
    return true;
}

static HIMAGELIST EnsureUpIconList(ClassicToolbar *t, unsigned slot, COLORREF color)
{
    if (!t || slot >= 4 || !t->upHasSource || t->upSourceW < 1 || t->upSourceH < 1) return nullptr;
    if (t->upStateValid[slot] && t->upStateColors[slot] == color && t->upStateImages[slot])
        return t->upStateImages[slot];
    if (t->upStateImages[slot]) ImageList_Destroy(t->upStateImages[slot]);
    t->upStateImages[slot] = nullptr;
    t->upStateValid[slot] = false;
    TravelPixelBuffer buf{};
    buf.w = t->upSourceW;
    buf.h = t->upSourceH;
    buf.pixels = t->upSourcePixels;
    HICON icon = BuildIconFromCrop(buf, 0, 0, t->upSourceW - 1, t->upSourceH - 1,
                                   t->upSourceW, t->upSourceH, true, color);
    if (!icon) return nullptr;
    HIMAGELIST list = ImageList_Create(t->upSourceW, t->upSourceH, ILC_COLOR32 | ILC_MASK, 1, 0);
    if (!list || ImageList_AddIcon(list, icon) < 0)
    {
        if (list) ImageList_Destroy(list);
        DestroyIcon(icon);
        return nullptr;
    }
    DestroyIcon(icon);
    t->upStateImages[slot] = list;
    t->upStateColors[slot] = color;
    t->upStateValid[slot] = true;
    return list;
}

static bool PaintUpButton(ClassicToolbar *t, HDC dc, const RECT &rect, bool disabled, bool hot, bool pressed)
{
    if (!t || !t->upToolbar || !dc) return false;
    if (!t->upHasSource && !LoadUpSource(t)) return false;
    COLORREF baseColor = ActiveCommandIconColor(t);
    if (disabled)
    {
        if (!t->settings.customColor)
        {
            HTHEME theme = OpenThemeData(t->upToolbar, L"Toolbar");
            if (theme)
            {
                COLORREF normalTheme{}, disabledTheme{}, navBg{};
                bool useDisabledTheme =
                    SUCCEEDED(GetThemeColor(theme, TP_BUTTON, TS_NORMAL, TMT_TEXTCOLOR, &normalTheme)) &&
                    SUCCEEDED(GetThemeColor(theme, TP_BUTTON, TS_DISABLED, TMT_TEXTCOLOR, &disabledTheme)) &&
                    disabledTheme != normalTheme &&
                    (!ReadToolbarBackground(t->upToolbar, navBg) || IconContrast(disabledTheme, navBg) >= 1.5);
                CloseThemeData(theme);
                if (useDisabledTheme)
                    return DrawCenteredPartIcon(EnsureUpIconList(t, 3u, disabledTheme), 0, dc, rect);
            }
        }
        return DrawFadedCommand(EnsureUpIconList(t, 0u, baseColor), 0, dc, rect);
    }
    if (hot || pressed)
    {
        if (t->settings.altBackground)
        {
            HIMAGELIST list = EnsureUpIconList(t, 0u, baseColor);
            return DrawFolderCommand(t->upToolbar, list, 0, 0, false, t->settings.customColor,
                                     baseColor, dc, rect, pressed);
        }
        const int state = pressed ? TS_PRESSED : TS_HOT;
        COLORREF ink = baseColor;
        HTHEME theme = OpenThemeData(t->upToolbar, L"Toolbar");
        if (theme)
        {
            if ((IsThemePartDefined(theme, TP_BUTTON, state) || IsThemePartDefined(theme, TP_BUTTON, 0)) &&
                SUCCEEDED(DrawThemeBackground(theme, dc, TP_BUTTON, state, &rect, nullptr)) &&
                !t->settings.customColor)
            {
                COLORREF normalTheme{}, stateTheme{};
                if (SUCCEEDED(GetThemeColor(theme, TP_BUTTON, TS_NORMAL, TMT_TEXTCOLOR, &normalTheme)) &&
                    SUCCEEDED(GetThemeColor(theme, TP_BUTTON, state, TMT_TEXTCOLOR, &stateTheme)) &&
                    stateTheme != normalTheme)
                {
                    ink = stateTheme;
                    uint32_t bg{};
                    if (SampleRectBackgroundColor(dc, rect, bg) && IconContrast(ink, bg) < 3.0)
                        ink = static_cast<COLORREF>(ReadableIconColor(baseColor, bg, GetSysColor(COLOR_WINDOWTEXT)));
                }
            }
            CloseThemeData(theme);
        }
        return DrawCenteredPartIcon(EnsureUpIconList(t, pressed ? 2u : 1u, ink), 0, dc, rect);
    }
    return DrawCenteredPartIcon(EnsureUpIconList(t, 0u, baseColor), 0, dc, rect);
}

static LRESULT CALLBACK UpBandProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
{
    ToolbarCallLock callLock;
    auto *t = reinterpret_cast<ClassicToolbar *>(data);
    ToolbarGuard guard(t);
    if (msg == WM_NOTIFY && l && t && t->upToolbar)
    {
        auto *header = reinterpret_cast<NMHDR *>(l);
        if (header->hwndFrom == t->upToolbar && header->code == static_cast<UINT>(NM_CUSTOMDRAW))
        {
            auto *draw = reinterpret_cast<NMCUSTOMDRAW *>(l);
            if (draw->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (draw->dwDrawStage == CDDS_ITEMPREPAINT)
            {
                bool disabled = (draw->uItemState & CDIS_DISABLED) != 0 ||
                    !(SendMessageW(t->upToolbar, TB_GETSTATE, draw->dwItemSpec, 0) & TBSTATE_ENABLED);
                bool pressed = !disabled && ((draw->uItemState & CDIS_SELECTED) != 0 ||
                    (SendMessageW(t->upToolbar, TB_GETSTATE, draw->dwItemSpec, 0) & TBSTATE_PRESSED) != 0);
                bool hot = !disabled && !pressed && (draw->uItemState & CDIS_HOT) != 0;
                if (PaintUpButton(t, draw->hdc, draw->rc, disabled, hot, pressed))
                    return CDRF_SKIPDEFAULT;
            }
        }
    }
    if ((msg == WM_THEMECHANGED || msg == WM_DPICHANGED) && t)
    {
        t->themeDirty = true;
        ClearUpBandData(t);
        RequestFrameUpdate(t->frame);
    }
    if (msg == WM_NCDESTROY)
    {
        RemoveWindowSubclass(hwnd, UpBandProc, upBandSubclass);
        if (t && t->upBand == hwnd)
        {
            ClearUpBandData(t);
            t->upBandSubclassed = false;
            t->upBand = nullptr;
            t->upToolbar = nullptr;
        }
    }
    return DefSubclassProc(hwnd, msg, w, l);
}

static void RestoreUpBand(ClassicToolbar *t)
{
    if (!t) return;
    HWND up = t->upBand;
    HWND upTb = t->upToolbar;
    if (up && IsWindow(up) && t->upBandSubclassed)
        RemoveWindowSubclass(up, UpBandProc, upBandSubclass);
    t->upBandSubclassed = false;
    t->upBand = nullptr;
    t->upToolbar = nullptr;
    ClearUpBandData(t);
    if (upTb && IsWindow(upTb)) InvalidateRect(upTb, nullptr, TRUE);
}

static void SyncUpBand(ClassicToolbar *t, HWND rebar, bool forceRefresh)
{
    if (!t || !rebar || !IsWindow(rebar)) return;
    HWND up = FindWindowExW(rebar, nullptr, L"UpBand", nullptr);
    HWND upTb = up ? FindWindowExW(up, nullptr, TOOLBARCLASSNAMEW, nullptr) : nullptr;
    if (!up || !upTb || !IsWindow(upTb))
    {
        if (t->upBand || t->upBandSubclassed) RestoreUpBand(t);
        return;
    }
    if (t->upBand && (t->upBand != up || t->upToolbar != upTb)) RestoreUpBand(t);
    t->upBand = up;
    t->upToolbar = upTb;
    bool attached = false;
    if (!t->upBandSubclassed &&
        SetWindowSubclass(up, UpBandProc, upBandSubclass, reinterpret_cast<DWORD_PTR>(t)))
    {
        t->upBandSubclassed = true;
        attached = true;
    }
    if (forceRefresh) ClearUpBandData(t);
    if (t->upBandSubclassed && (attached || forceRefresh))
    {
        LoadUpSource(t);
        InvalidateRect(upTb, nullptr, FALSE);
    }
}

static LRESULT CALLBACK RebarMessage(HWND rebar, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR data)
{
    ToolbarCallLock callLock;
    auto t = reinterpret_cast<ClassicToolbar *>(data);
    ToolbarGuard guard(t);
    if (msg == WM_THEMECHANGED || msg == WM_SYSCOLORCHANGE || msg == WM_SETTINGCHANGE || msg == WM_DPICHANGED)
    {
        t->themeDirty = true;
        RequestFrameUpdate(t->frame);
    }
    if (msg == WM_NOTIFY && l)
    {
        auto header = reinterpret_cast<NMHDR *>(l);
        if (header->code == static_cast<UINT>(NM_CUSTOMDRAW))
        {
            auto draw = reinterpret_cast<NMCUSTOMDRAW *>(l);
            for (unsigned side = 0; side < 3; ++side)
            {
                auto &part = t->parts[side];
                if (!part.toolbar || header->hwndFrom != part.toolbar ||
                    GetPropW(part.toolbar, ownerProp) != reinterpret_cast<HANDLE>(t)) continue;
                if (draw->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
                if (draw->dwDrawStage == CDDS_ITEMPREPAINT && draw->dwItemSpec >= spacerCommandBase &&
                    draw->dwItemSpec < spacerCommandBase + SpacerCount)
                    return CDRF_SKIPDEFAULT;
                if (draw->dwDrawStage == CDDS_ITEMPREPAINT && draw->dwItemSpec >= commandBase &&
                    draw->dwItemSpec < commandBase + FullToolbarCount)
                {
                    unsigned action = static_cast<unsigned>(draw->dwItemSpec - commandBase);
                    DWORD bit = 1u << action;
                    if (!(HostedToolbarMask(t->settings) & bit) || part.toolbar != t->parts[ActionPart(t->settings, action)].toolbar) break;
                    bool disabled = (draw->uItemState & CDIS_DISABLED) != 0 || !(t->available & bit);
                    bool pressed = !disabled && ((draw->uItemState & CDIS_SELECTED) != 0 ||
                        (SendMessageW(part.toolbar, TB_GETSTATE, commandBase + action, 0) & TBSTATE_PRESSED) != 0);
                    bool hot = !disabled && !pressed && (draw->uItemState & CDIS_HOT) != 0;
                    if (action >= ToolbarCount && (part.nativeTravelIcons & bit) && part.travelImages &&
                        DrawTravelCustomItem(part, action - ToolbarCount, draw->hdc, draw->rc,
                                             disabled, hot, pressed, t->settings.altBackground,
                                             t->settings.customColor, part.renderedColor, action))
                        return CDRF_SKIPDEFAULT;
                    DWORD partMask = ToolbarPartMask(t->settings, side);
                    if (!t->settings.customColor && (part.defaultIcons & bit) &&
                        (disabled || (!t->settings.altBackground && (hot || pressed))) &&
                        DrawThemedStateCommand(part, action, partMask, draw->hdc, draw->rc, disabled, hot, pressed))
                        return CDRF_SKIPDEFAULT;
                    if (disabled)
                    {
                        if (DrawFadedCommand(part.images, part.imageIndex[action], draw->hdc, draw->rc)) return CDRF_SKIPDEFAULT;
                        break; // Retain the native disabled appearance if fading fails.
                    }
                    if (t->settings.altBackground && (pressed || hot) &&
                        DrawFolderCommand(part.toolbar, part.images, part.imageIndex[action], action,
                                          action < ToolbarCount && (part.defaultIcons & bit) != 0, t->settings.customColor,
                                          part.renderedColor, draw->hdc, draw->rc, pressed)) return CDRF_SKIPDEFAULT;
                    if (!t->settings.altBackground && pressed &&
                        DrawCenteredPressedCommand(part, action, draw->hdc, draw->rc))
                        return CDRF_SKIPDEFAULT;
                    break;
                }
            }
        }
    }
    if (msg == WM_NCDESTROY)
    {
        t->rebar = nullptr;
        if (t->upBand && IsWindow(t->upBand) && t->upBandSubclassed)
            RemoveWindowSubclass(t->upBand, UpBandProc, upBandSubclass);
        t->upBandSubclassed = false;
        t->upBand = nullptr;
        t->upToolbar = nullptr;
        ClearUpBandData(t);
        if (t->addressRefresh && IsWindow(t->addressRefresh) && t->addressRefreshSubclassed)
            RemoveWindowSubclass(t->addressRefresh, AddressRefreshProc, addressRefreshSubclass);
        t->addressRefreshSubclassed = false;
        t->addressRefreshWantedMask = 0;
        t->addressRefresh = nullptr;
        t->addressRoot = nullptr;
        for (auto &part : t->parts)
        {
            // The rebar may disappear while an insertion is still in progress.
            // Detach child callbacks before the controller can be released.
            if (part.toolbar && IsWindow(part.toolbar))
            {
                RemoveClipboardFormatListener(part.toolbar);
                RemoveWindowSubclass(part.toolbar, ClipboardMessage, clipboardSubclass);
            }
            part.toolbar = nullptr;
        }
        RemoveWindowSubclass(rebar, RebarMessage, toolbarSubclass);
    }
    if (msg == WM_COMMAND)
    {
        HWND source = reinterpret_cast<HWND>(l);
        bool ours = source && GetPropW(source, ownerProp) == reinterpret_cast<HANDLE>(t) &&
                    (source == t->parts[0].toolbar || source == t->parts[1].toolbar || source == t->parts[2].toolbar);
        UINT id = LOWORD(w);
        if (ours && id >= spacerCommandBase && id < spacerCommandBase + SpacerCount) return 0;
        if (ours && id >= commandBase && id < commandBase + FullToolbarCount)
        {
            unsigned index = id - commandBase;
            DWORD bit = 1u << index;
            if ((HostedToolbarMask(t->settings) & t->available & bit) && source == t->parts[ActionPart(t->settings, index)].toolbar)
            {
                RunFileAction(t->frame, actions[index], &t->selectionCycle);
                InvalidateToolbarState(t->frame);
            }
            // Consume stale or disabled commands from our own controls too;
            // Explorer must never interpret our private IDs as its commands.
            return 0;
        }
    }
    LRESULT out = DefSubclassProc(rebar, msg, w, l);
    if ((msg == WM_SIZE || msg == WM_WINDOWPOSCHANGED) && t->rebar == rebar && IsWindow(rebar) && !t->responsiveBusy && !t->stopping)
    {
        if (!t->addressRefresh && (t->settings.enabled & (1u << static_cast<unsigned>(FileAction::Refresh))))
            SyncAddressRefresh(t, rebar);
        if (!t->upBand) SyncUpBand(t, rebar, false);
        AdjustResponsiveLayout(t);
    }
    return out;
}
// Never delete a band unless its child is the exact window we created.
// If a query fails, report uncertainty so callers do not insert a replacement.
static bool FindToolbarBand(HWND rebar, HWND toolbar, UINT id, int &result)
{
    result = -1;
    if (!IsWindow(rebar)) return true;
    if (!toolbar) return false;
    int index = static_cast<int>(SendMessageW(rebar, RB_IDTOINDEX, id, 0));
    if (index >= 0)
    {
        REBARBANDINFOW info{}; info.cbSize = sizeof(info); info.fMask = RBBIM_CHILD;
        if (!SendMessageW(rebar, RB_GETBANDINFOW, index, reinterpret_cast<LPARAM>(&info))) return false;
        if (info.hwndChild != toolbar) return false;
        result = index;
        return true;
    }
    LRESULT count = SendMessageW(rebar, RB_GETBANDCOUNT, 0, 0);
    if (count < 0 || count > 4096) return false;
    for (int i = 0; i < count; ++i)
    {
        REBARBANDINFOW info{}; info.cbSize = sizeof(info); info.fMask = RBBIM_CHILD;
        if (!SendMessageW(rebar, RB_GETBANDINFOW, i, reinterpret_cast<LPARAM>(&info))) return false;
        if (info.hwndChild == toolbar) { result = i; return true; }
    }
    return true;
}
void StopClassicToolbar(ClassicToolbar *&t)
{
    if (!t) return;
    ClassicToolbar *old = t;
    ToolbarGuard guard(old);
    old->stopping = true;
    HWND rebar = old->rebar;
    RestoreUpBand(old);
    RestoreAddressRefresh(old);
    RestoreFlexBandMin(rebar, old->savedAddr, old->savedAddrMin, old->hasSavedAddrMin);
    RestoreFlexBandMin(rebar, old->savedSearch, old->savedSearchMin, old->hasSavedSearchMin);
    bool complete = true;
    for (auto &part : old->parts)
    {
        HWND toolbar = part.toolbar;
        bool live = toolbar && IsWindow(toolbar);
        if (live && GetPropW(toolbar, ownerProp) != reinterpret_cast<HANDLE>(old))
        {
            complete = false;
            continue;
        }
        if (part.bandInserted && rebar && IsWindow(rebar))
        {
            int index = -1;
            if (!FindToolbarBand(rebar, toolbar, part.bandId, index) ||
                (index >= 0 && !SendMessageW(rebar, RB_DELETEBAND, index, 0)))
            {
                complete = false;
                continue;
            }
            // Some shell layouts can be changing during removal. Confirm the
            // owned band is actually gone before allowing a replacement.
            if (index >= 0)
            {
                int remaining = -1;
                if (!FindToolbarBand(rebar, toolbar, part.bandId, remaining) || remaining >= 0)
                {
                    complete = false;
                    continue;
                }
            }
        }
        part.bandInserted = false;
        if (live && !DestroyWindow(toolbar) && IsWindow(toolbar))
        {
            complete = false;
            continue;
        }
        part.toolbar = nullptr;
        if (part.images) ImageList_Destroy(part.images);
        part.images = nullptr;
        ClearTravelPartImages(part);
    }
    // Retain the original controller and retry later if removal failed.
    if (!complete) { old->stopping = false; return; }
    t = nullptr;
    old->rebar = nullptr;
    if (rebar && IsWindow(rebar)) RemoveWindowSubclass(rebar, RebarMessage, toolbarSubclass);
    ReleaseToolbarOwner(old->frame, old);
    if (InterlockedDecrement(&old->references) == 0) delete old;
}
void AbandonClassicToolbar(ClassicToolbar *&t)
{
    if (!t) return;
    ClassicToolbar *old = t;
    ToolbarGuard guard(old);
    t = nullptr;
    HWND rebar = old->rebar;
    old->rebar = nullptr;
    if (old->upBand && IsWindow(old->upBand) && old->upBandSubclassed)
        RemoveWindowSubclass(old->upBand, UpBandProc, upBandSubclass);
    old->upBandSubclassed = false;
    old->upBand = nullptr;
    old->upToolbar = nullptr;
    ClearUpBandData(old);
    if (old->addressRefresh && IsWindow(old->addressRefresh) && old->addressRefreshSubclassed)
        RemoveWindowSubclass(old->addressRefresh, AddressRefreshProc, addressRefreshSubclass);
    old->addressRefreshSubclassed = false;
    old->addressRefreshWantedMask = 0;
    old->addressRefresh = nullptr;
    old->addressRoot = nullptr;
    if (rebar && IsWindow(rebar)) RemoveWindowSubclass(rebar, RebarMessage, toolbarSubclass);
    for (auto &part : old->parts)
    {
        if (part.toolbar && IsWindow(part.toolbar))
        {
            if (GetPropW(part.toolbar, ownerProp) == reinterpret_cast<HANDLE>(old))
            {
                RemoveClipboardFormatListener(part.toolbar);
                RemoveWindowSubclass(part.toolbar, ClipboardMessage, clipboardSubclass);
                // Its command handler is being removed, so do not leave an
                // interactive toolbar that could send IDs to Explorer itself.
                EnableWindow(part.toolbar, FALSE);
                ShowWindow(part.toolbar, SW_HIDE);
                RemovePropW(part.toolbar, ownerProp);
            }
            // The live toolbar may still use its image list; leave it until it closes.
        }
        else if (part.images) ImageList_Destroy(part.images);
        part.images = nullptr;
        ClearTravelPartImages(part);
    }
    AbandonToolbarOwner(old->frame, old);
    if (InterlockedDecrement(&old->references) == 0) delete old;
}
static bool DefaultFullOrder(const ToolbarSettings &settings)
{
    for (unsigned i = 0; i < FullToolbarCount; ++i)
        if (settings.fullOrder[i] != i) return false;
    return true;
}
static bool DefaultLayoutOrder(const ToolbarSettings &settings)
{
    for (unsigned i = 0; i < LayoutOrderCount; ++i)
        if (settings.layoutOrder[i] != i) return false;
    return true;
}
static unsigned EffectiveOrderItem(const ToolbarSettings &settings, unsigned rank)
{
    return DefaultFullOrder(settings) ? (rank < ToolbarCount ? settings.order[rank] : rank) : settings.fullOrder[rank];
}
static unsigned EffectiveLayoutItem(const ToolbarSettings &settings, unsigned rank)
{
    if (DefaultLayoutOrder(settings))
        return rank < FullToolbarCount ? EffectiveOrderItem(settings, rank) : rank;
    return settings.layoutOrder[rank];
}
static bool AddPart(ClassicToolbar *t, unsigned side, DWORD mask, DWORD spacerMask)
{
    if (!mask && !spacerMask) return true;
    auto &part = t->parts[side];
    HWND rebar = t->rebar;
    if (!IsWindow(rebar)) return false;
    for (UINT i = 0; i < 64; ++i)
        if (static_cast<int>(SendMessageW(rebar, RB_IDTOINDEX, bandBase + i, 0)) < 0) { part.bandId = bandBase + i; break; }
    if (!part.bandId) return false;
    part.toolbar = CreateWindowExW(0, TOOLBARCLASSNAMEW, nullptr,
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_NOPARENTALIGN | CCS_NODIVIDER | CCS_NORESIZE,
        0, 0, 1, 1, rebar, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!part.toolbar) return false;
    HWND toolbar = part.toolbar;
    if (!SetPropW(toolbar, ownerProp, reinterpret_cast<HANDLE>(t)))
    {
        DestroyWindow(toolbar);
        part.toolbar = nullptr;
        return false;
    }
    if (SetWindowSubclass(toolbar, ClipboardMessage, clipboardSubclass, reinterpret_cast<DWORD_PTR>(t)))
        AddClipboardFormatListener(toolbar); // Timer updates remain as a fallback.
    HWND native = BackToolbar(rebar);
    // The Back/Forward image-list canvas may be much larger than the visible
    // arrows, so its dimensions do not represent the actual glyph size. Use
    // the standard 16-DIP navigation-icon canvas and scale it with the window.
    int imageSize = std::max(8, std::min(128, MulDiv(16, static_cast<int>(t->dpi), 96)));
    part.images = ImageList_Create(imageSize, imageSize, ILC_COLOR32 | ILC_MASK, FullToolbarCount, 0);
    if (!part.images) return false;
    SendMessageW(toolbar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    SendMessageW(toolbar, TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_MIXEDBUTTONS | TBSTYLE_EX_DOUBLEBUFFER);
    SendMessageW(toolbar, TB_SETMAXTEXTROWS, 0, 0);
    SendMessageW(toolbar, TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(part.images));
    HFONT font = reinterpret_cast<HFONT>(SendMessageW(rebar, WM_GETFONT, 0, 0));
    if (font) SendMessageW(toolbar, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
    static const wchar_t labels[] = L"Copy\0Paste\0Cut\0Delete\0Rename\0Refresh\0New folder\0Select all / Invert selection\0View mode\0Back\0Forward\0";
    LRESULT base = SendMessageW(toolbar, TB_ADDSTRINGW, 0, reinterpret_cast<LPARAM>(labels));
    if (base < 0) return false;
    TBBUTTON buttons[LayoutOrderCount]{}; unsigned count = 0;
    // Separate command icons without introducing visible separator buttons.
    int gap = std::max(1, MulDiv(4, static_cast<int>(t->dpi), 96));
    UINT edge = static_cast<UINT>(std::max(1, MulDiv(8, static_cast<int>(t->dpi), 96)));
    TBMETRICS metrics{}; metrics.cbSize = sizeof(metrics); metrics.dwMask = TBMF_BUTTONSPACING;
    metrics.cxButtonSpacing = gap;
    SendMessageW(toolbar, TB_SETMETRICS, 0, reinterpret_cast<LPARAM>(&metrics));
    for (unsigned rank = 0; rank < LayoutOrderCount; ++rank)
    {
        unsigned i = EffectiveLayoutItem(t->settings, rank);
        if (i >= FullToolbarCount)
        {
            unsigned slot = i - FullToolbarCount;
            if (slot >= SpacerCount || !(spacerMask & (1u << slot))) continue;
            // Render spacer containers as blank non-interactive buttons with no tooltip or hover state.
            buttons[count].iBitmap = -2;
            buttons[count].idCommand = static_cast<int>(spacerCommandBase + slot);
            buttons[count].fsState = 0;
            buttons[count].fsStyle = BTNS_BUTTON;
            buttons[count].iString = -1;
            ++count;
            continue;
        }
        if (!(mask & (1u << i))) continue;
        HICON icon{};
        bool isDefault = false;
        bool isNativeTravel = false;
        if (i < ToolbarCount)
        {
            std::wstring path = ReadToolbarIcon(i, false);
            if (!path.empty())
                icon = static_cast<HICON>(LoadImageW(nullptr, path.c_str(), IMAGE_ICON,
                                                     imageSize, imageSize, LR_LOADFROMFILE));
            if (!icon) { isDefault = true; icon = DefaultIcon(i, imageSize, part.renderedColor); }
        }
        else
        {
            icon = NativeTravelIcon(rebar, i - ToolbarCount, imageSize, t->settings.customColor, part.renderedColor);
            if (icon) isNativeTravel = true;
            else { isDefault = true; icon = TravelActionIcon(i - ToolbarCount, imageSize, part.renderedColor); }
        }
        if (!icon) return false;
        int image = ImageList_AddIcon(part.images, icon);
        DestroyIcon(icon);
        if (image < 0) return false;
        if (isDefault) part.defaultIcons |= 1u << i;
        if (isNativeTravel) part.nativeTravelIcons |= 1u << i;
        part.imageIndex[i] = image;
        buttons[count].iBitmap = image;
        buttons[count].idCommand = commandBase + static_cast<int>(i);
        buttons[count].fsState = 0; // Enabled after checking the current Explorer view.
        buttons[count].fsStyle = BTNS_BUTTON;
        buttons[count].iString = base + static_cast<INT_PTR>(i);
        ++count;
    }
    if (part.nativeTravelIcons)
        SetupNativeTravelIcons(part, rebar, part.nativeTravelIcons, t->dpi, t->settings.customColor, part.renderedColor);
    if (!SendMessageW(toolbar, TB_ADDBUTTONSW, count, reinterpret_cast<LPARAM>(buttons))) return false;
    LRESULT nativeButton = native ? SendMessageW(native, TB_GETBUTTONSIZE, 0, 0) : 0;
    UINT buttonWidth = LOWORD(nativeButton), buttonHeight = HIWORD(nativeButton);
    if (buttonWidth >= 8 && buttonWidth <= 256 && buttonHeight >= 8 && buttonHeight <= 256)
        SendMessageW(toolbar, TB_SETBUTTONSIZE, 0, MAKELPARAM(buttonWidth, buttonHeight));
    LRESULT actualBtn = SendMessageW(toolbar, TB_GETBUTTONSIZE, 0, 0);
    UINT slotW = LOWORD(actualBtn);
    if (slotW < 8 || slotW > 256) slotW = static_cast<UINT>(imageSize + gap * 2);
    t->spacerSlotWidth = slotW + static_cast<UINT>(gap);
    SendMessageW(toolbar, TB_AUTOSIZE, 0, 0);
    SIZE size{};
    if (!SendMessageW(toolbar, TB_GETMAXSIZE, 0, reinterpret_cast<LPARAM>(&size)) || size.cx <= 0 || size.cy <= 0) return false;
    part.fullWidth = static_cast<UINT>(size.cx);
    part.headerWidth = side == 2 ? edge : 0;
    part.commandMask = mask;
    part.spacerMask = spacerMask;
    REBARBANDINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = RBBIM_CHILD | RBBIM_CHILDSIZE | RBBIM_SIZE | RBBIM_STYLE | RBBIM_ID | RBBIM_HEADERSIZE;
    info.fStyle = RBBS_NOGRIPPER | RBBS_FIXEDSIZE;
    info.hwndChild = toolbar;
    // Keep the left inset; the right toolbar already has native button/frame
    // padding, so do not add a second inset there. No separator is drawn.
    info.cxHeader = side == 2 ? edge : 0;
    info.cxMinChild = static_cast<UINT>(size.cx);
    info.cx = static_cast<UINT>(size.cx) + (side == 2 ? edge : 0);
    info.cyMinChild = static_cast<UINT>(size.cy);
    info.wID = part.bandId;
    UINT bandCount = static_cast<UINT>(SendMessageW(rebar, RB_GETBANDCOUNT, 0, 0));
    UINT position = side == 2 ? 0 : bandCount;
    if (side != 2)
    {
        HWND anchor = FindWindowExW(rebar, nullptr, side == 0 ? L"Address Band Root" : L"UniversalSearchBand", nullptr);
        bool after = side == 1;
        if (!anchor && side == 0) { anchor = FindWindowExW(rebar, nullptr, L"UpBand", nullptr); after = true; }
        for (UINT i = 0; anchor && i < bandCount; ++i)
        {
            REBARBANDINFOW candidate{}; candidate.cbSize = sizeof(candidate); candidate.fMask = RBBIM_CHILD;
            if (SendMessageW(rebar, RB_GETBANDINFOW, i, reinterpret_cast<LPARAM>(&candidate)) && candidate.hwndChild == anchor)
            { position = i + (after ? 1u : 0u); break; }
        }
    }
    if (!IsWindow(rebar) || !IsWindow(toolbar) || t->rebar != rebar) return false;
    // Even a failed insertion can have changed the rebar; verify cleanup first.
    part.bandInserted = true;
    if (!SendMessageW(rebar, RB_INSERTBANDW, position, reinterpret_cast<LPARAM>(&info))) return false;
    return IsWindow(rebar) && IsWindow(toolbar) && t->rebar == rebar;
}
static int MeasureVerticalOffset(HWND rebar, UINT dpi)
{
    int fallback = std::max(1, MulDiv(1, static_cast<int>(dpi), 96));
    HWND travel = FindWindowExW(rebar, nullptr, L"TravelBand", nullptr);
    HWND native = BackToolbar(rebar);
    RECT tr{}, nr{};
    if (travel && native && IsWindowVisible(travel) && IsWindowVisible(native) &&
        GetWindowRect(travel, &tr) && GetWindowRect(native, &nr) &&
        tr.bottom > tr.top && nr.bottom > nr.top)
    {
        int diff = ((nr.top + nr.bottom) - (tr.top + tr.bottom)) / 2;
        int maxShift = std::max(2, MulDiv(4, static_cast<int>(dpi), 96));
        if (diff >= 0 && diff <= maxShift) return diff;
    }
    return fallback;
}
bool UpdateClassicToolbar(ClassicToolbar *&t, HWND frame, HWND rebar, const ToolbarSettings &settings)
{
    DWORD seen = 0, fullSeen = 0, layoutSeen = 0;
    for (unsigned i = 0; i < ToolbarCount; ++i)
    {
        unsigned command = settings.order[i];
        if (command >= ToolbarCount || (seen & (1u << command))) return false;
        seen |= 1u << command;
    }
    for (unsigned i = 0; i < FullToolbarCount; ++i)
    {
        unsigned item = settings.fullOrder[i];
        if (item >= FullToolbarCount || (fullSeen & (1u << item))) return false;
        fullSeen |= 1u << item;
    }
    for (unsigned i = 0; i < LayoutOrderCount; ++i)
    {
        unsigned item = settings.layoutOrder[i];
        if (item >= LayoutOrderCount || (layoutSeen & (1u << item))) return false;
        layoutSeen |= 1u << item;
    }
    DWORD themeKey = ClassicThemeKey();
    UINT dpi = ClassicDpi(frame);
    bool appearanceChanged = false;
    bool paletteChanged = false;
    if (t && (t->themeDirty || t->themeKey != themeKey || t->dpi != dpi))
    {
        COLORREF color = ClassicIconColor(rebar, themeKey);
        appearanceChanged = t->dpi != dpi;
        paletteChanged = true;
        t->iconColor = color;
        t->themeKey = themeKey;
        t->themeDirty = false;
    }
    if (t && (t->rebar != rebar || !IsWindow(t->rebar) || t->settings != settings || appearanceChanged))
    {
        StopClassicToolbar(t);
        if (t) return false;
    }
    if (t)
    {
        bool intact = true;
        for (unsigned side = 0; side < 3; ++side)
        {
            auto &part = t->parts[side];
            if (!PartHasContent(settings, side)) continue;
            int index = -1;
            if (!part.toolbar || !IsWindow(part.toolbar) || GetPropW(part.toolbar, ownerProp) != reinterpret_cast<HANDLE>(t) ||
                !part.bandInserted || !FindToolbarBand(rebar, part.toolbar, part.bandId, index) || index < 0)
            { intact = false; break; }
        }
        if (!intact) { StopClassicToolbar(t); if (t) return false; }
    }
    if (t) { RefreshDefaultIconColors(t, paletteChanged); SyncAddressRefresh(t, rebar); SyncUpBand(t, rebar, paletteChanged); return true; }
    if (!HasAnyToolbarContent(settings) || !IsClass(rebar, REBARCLASSNAMEW) || !IsWindow(frame)) return false;
    auto next = new (std::nothrow) ClassicToolbar{};
    if (!next) return false;
    next->frame = frame; next->rebar = rebar; next->settings = settings;
    next->themeKey = themeKey; next->iconColor = ClassicIconColor(rebar, themeKey); next->dpi = dpi;
    next->verticalOffset = MeasureVerticalOffset(rebar, dpi);
    // Choose a readable color from Explorer's already visible navigation bar
    // before creating the buttons, so they do not need a delayed recolor.
    COLORREF initialColor = settings.customColor ? settings.iconColor : InitialClassicIconColor(rebar, next->iconColor);
    for (auto &part : next->parts) part.renderedColor = initialColor;
    if (!ClaimToolbarOwner(frame, next)) { delete next; return false; }
    if (!SetWindowSubclass(rebar, RebarMessage, toolbarSubclass, reinterpret_cast<DWORD_PTR>(next)))
    { ReleaseToolbarOwner(frame, next); delete next; return false; }
    DWORD middle = ToolbarPartMask(settings, 0);
    DWORD right = ToolbarPartMask(settings, 1);
    DWORD left = ToolbarPartMask(settings, 2);
    DWORD middleSpacers = SpacerPartMask(settings, 0);
    DWORD rightSpacers = SpacerPartMask(settings, 1);
    DWORD leftSpacers = SpacerPartMask(settings, 2);
    t = next;
    if (!AddPart(next, 0, middle, middleSpacers) || !AddPart(next, 1, right, rightSpacers) ||
        !AddPart(next, 2, left, leftSpacers))
    { StopClassicToolbar(t); return false; }
    AdjustResponsiveLayout(next);
    SyncAddressRefresh(next, rebar);
    SyncUpBand(next, rebar, false);
    return true;
}
} // namespace TharaNav
