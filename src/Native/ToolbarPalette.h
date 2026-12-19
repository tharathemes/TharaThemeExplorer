#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <vector>

namespace TharaNav
{
// BGRA pixels from the shell image list are converted to a Windows COLORREF.
// Ignore translucent edges so antialiasing does not change the chosen color.
inline bool DominantIconColor(const uint32_t *pixels, size_t count, uint32_t &color)
{
    if (!pixels || !count || count > 256u * 256u) return false;
    std::vector<uint32_t> colors;
    colors.reserve(count);
    for (size_t i = 0; i < count; ++i)
    {
        const uint32_t pixel = pixels[i];
        if ((pixel >> 24) < 224u) continue;
        colors.push_back(((pixel & 0xffu) << 16) | (pixel & 0xff00u) | ((pixel >> 16) & 0xffu));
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
    color = chosen;
    return true;
}

// Colors are Win32 COLORREFs: 0x00bbggrr. Calculate relative luminance in
// linear sRGB so contrast works for colored as well as gray visual styles.
inline double ColorLuminance(uint32_t color)
{
    const auto channel = [](unsigned value) {
        const double c = value / 255.0;
        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(color & 0xffu) + 0.7152 * channel((color >> 8) & 0xffu) +
           0.0722 * channel((color >> 16) & 0xffu);
}
inline double IconContrast(uint32_t foreground, uint32_t background)
{
    const double first = ColorLuminance(foreground), second = ColorLuminance(background);
    return (std::max(first, second) + 0.05) / (std::min(first, second) + 0.05);
}
inline bool DominantContrastingIconColor(const uint32_t *pixels, size_t count, uint32_t background, uint32_t &color)
{
    if (!pixels || !count || count > 256u * 256u) return false;
    std::vector<uint32_t> colors;
    colors.reserve(count);
    for (size_t i = 0; i < count; ++i)
    {
        const uint32_t pixel = pixels[i];
        if ((pixel >> 24) < 224u) continue;
        colors.push_back(((pixel & 0xffu) << 16) | (pixel & 0xff00u) | ((pixel >> 16) & 0xffu));
    }
    if (colors.empty()) return false;
    std::sort(colors.begin(), colors.end());
    bool found = false;
    size_t best = 0;
    for (size_t first = 0; first < colors.size();)
    {
        size_t end = first + 1;
        while (end < colors.size() && colors[end] == colors[first]) ++end;
        if (end - first > best && IconContrast(colors[first], background) >= 3.0)
        { best = end - first; color = colors[first]; found = true; }
        first = end;
    }
    return found;
}
inline uint32_t ReadableIconColor(uint32_t preferred, uint32_t background, uint32_t systemText)
{
    // Preserve a matching theme color when it is readable. Some themes use
    // dark imagery even on a dark bar, so check contrast before accepting it.
    if (IconContrast(preferred, background) >= 3.0) return preferred;
    if (IconContrast(systemText, background) >= 3.0) return systemText;
    constexpr uint32_t light = 0x00f5f5f5u, dark = 0x00101010u;
    return IconContrast(light, background) >= IconContrast(dark, background) ? light : dark;
}
inline bool MedianBackgroundColor(const uint32_t *samples, size_t count, uint32_t &color)
{
    if (!samples || count < 8 || count > 64) return false;
    struct Sample { uint32_t color; double luminance; };
    std::vector<Sample> values;
    values.reserve(count);
    for (size_t i = 0; i < count; ++i) values.push_back({samples[i], ColorLuminance(samples[i])});
    std::sort(values.begin(), values.end(), [](const Sample &a, const Sample &b) {
        return a.luminance < b.luminance;
    });
    color = values[values.size() / 2].color;
    return true;
}
}
