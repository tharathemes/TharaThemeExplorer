#include "ToolbarPalette.h"
#include "ModernFallbackIcons.h"
#include <cassert>
#include <cstdio>

int main()
{
    using TharaNav::DominantIconColor;
    uint32_t color = 0;
    const uint32_t sample[] = {0x00112233, 0xff112233, 0xff112233, 0x80112233, 0xffffffff};
    assert(DominantIconColor(sample, 5, color) && color == 0x00332211);
    const uint32_t black[] = {0xff000000, 0x80000000};
    assert(DominantIconColor(black, 2, color) && color == 0x00000000);
    const uint32_t white[] = {0xffffffff, 0x00ffffff};
    assert(DominantIconColor(white, 2, color) && color == 0x00ffffff);
    const uint32_t transparent[] = {0, 0x80ffffff};
    assert(!DominantIconColor(transparent, 2, color));
    assert(!DominantIconColor(nullptr, 4, color));
    assert(!DominantIconColor(sample, 256u * 256u + 1u, color));
    using TharaNav::IconContrast;
    using TharaNav::ReadableIconColor;
    const uint32_t darkBar=0x00080708, blackInk=0x00010101, creamInk=0x009ec1d0, whiteBar=0x00ffffff;
    assert(ReadableIconColor(blackInk,darkBar,blackInk)==0x00f5f5f5);
    assert(IconContrast(ReadableIconColor(blackInk,darkBar,blackInk),darkBar)>=3.0);
    assert(ReadableIconColor(creamInk,darkBar,blackInk)==creamInk);
    assert(ReadableIconColor(blackInk,whiteBar,0x00ffffff)==blackInk);
    assert(ReadableIconColor(0x00ffffff,whiteBar,blackInk)==blackInk);
    const uint32_t ringAndArrow[]={0xff050505,0xff050505,0xff050505,0xff050505,0xff050505,
                                   0xffaaaaaa,0xffaaaaaa,0x00ffffff};
    assert(DominantIconColor(ringAndArrow,8,color)&&color==0x00050505);
    assert(TharaNav::DominantContrastingIconColor(ringAndArrow,8,darkBar,color)&&color==0x00aaaaaa);
    const uint32_t onlyDark[]={0xff050505,0xff090909};
    assert(!TharaNav::DominantContrastingIconColor(onlyDark,2,darkBar,color));
    const uint32_t backgroundSamples[]={darkBar,darkBar,darkBar,darkBar,darkBar,darkBar,darkBar,
                                        0x00ffffff,0x00ffffff,0x00ffffff,0x00ffffff};
    assert(TharaNav::MedianBackgroundColor(backgroundSamples,11,color)&&color==darkBar);
    assert(!TharaNav::MedianBackgroundColor(backgroundSamples,7,color));
    uint64_t hashes[7]{};
    for (unsigned icon = 0; icon < 7; ++icon)
    {
        unsigned total = 0;
        for (int y = 0; y < 24; ++y) for (int x = 0; x < 24; ++x)
        {
            unsigned alpha = TharaNav::ModernIconAlpha(icon, x, y, 24);
            assert(alpha <= 255); total += alpha; hashes[icon] = hashes[icon] * 131u + alpha;
        }
        assert(total > 1000);
        for (unsigned other = 0; other < icon; ++other) assert(hashes[icon] != hashes[other]);
    }
    // At common DPI sizes the renderer must use each purpose-sized mask
    // exactly, avoiding blurry enlargement of the smallest artwork.
    for (unsigned icon = 0; icon < 7; ++icon)
    {
        for (int y = 0; y < 20; ++y) for (int x = 0; x < 20; ++x)
            assert(TharaNav::ModernIconAlpha(icon, x, y, 20) == TharaNav::ModernIcon20[icon][y * 20 + x]);
        for (int y = 0; y < 24; ++y) for (int x = 0; x < 24; ++x)
            assert(TharaNav::ModernIconAlpha(icon, x, y, 24) == TharaNav::ModernIcon24[icon][y * 24 + x]);
    }
    assert(TharaNav::ModernIconAlpha(9, 0, 0, 16) == 0 && TharaNav::ModernIconAlpha(0, -1, 0, 16) == 0);
    for (unsigned icon : {7u, 8u}) for (int size : {16, 20, 24, 32, 40, 48}) {
        unsigned visible = 0;
        for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x)
            if (TharaNav::ModernIconAlpha(icon, x, y, size) >= 128) { ++visible; assert(x > 0 && y > 0 && x < size-1 && y < size-1); }
        assert(visible > 0);
    }
    // The artwork must stay inside the unchanged canvas at common display
    // scales. Test the generated masks and the same resampler used by Explorer.
    for (int size : {16, 20, 24, 32, 40, 48})
    {
        uint64_t seen[7]{};
        for (unsigned icon = 0; icon < 7; ++icon)
        {
            unsigned visible = 0;
            for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x)
            {
                unsigned alpha = TharaNav::ModernIconAlpha(icon, x, y, size);
                assert(alpha <= 255);
                if (alpha >= 128) {
                    ++visible;
                    assert(x > 0 && y > 0 && x < size - 1 && y < size - 1);
                }
                seen[icon] = seen[icon] * 131u + alpha;
            }
            assert(visible > 0);
            for (unsigned other = 0; other < icon; ++other) assert(seen[icon] != seen[other]);
        }
    }
    std::puts("PASS scalable, distinct command symbols and unclipped canvas at common DPIs");
}
