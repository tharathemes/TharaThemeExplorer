using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    internal sealed class CustomNavBarPreview : Control
    {
        private readonly ToolbarLayoutState layout;
        private bool captionButtonsLeft;
        private bool tallBar;
        private bool glassBar;
        private bool micaEnabled = true;
        private bool hoverHighlight;
        private int iconColorWin32 = -1;
        private string layoutTag = "Windows 7 Command bar";
        private string[] iconPaths = new string[ToolbarConfig.Count];

        private static readonly Font headerFont = ThemeColors.F("Segoe UI Semibold", 8f);
        private static readonly Font statusFont = ThemeColors.F("Segoe UI", 8.25f);
        private static readonly Font boxFont = ThemeColors.F("Segoe UI", 8.75f);
        private static readonly Font glyphFont = ThemeColors.F("Segoe MDL2 Assets", 11.2f);
        private static readonly Font navGlyphFont = ThemeColors.F("Segoe MDL2 Assets", 10.5f);
        private static readonly Font smallGlyphFont = ThemeColors.F("Segoe MDL2 Assets", 8.5f);

        private sealed class BarToken
        {
            public int Id;
            public bool IsCommand;
            public bool IsNav;
            public bool IsAddress;
            public bool IsSearch;
            public bool IsSpacer;
            public int Width;
        }

        internal CustomNavBarPreview(ToolbarLayoutState state)
        {
            layout = state;
            Width = ThemeColors.S(976);
            Height = ThemeColors.S(116);
            BackColor = ThemeColors.CCard;
            SetStyle(
                ControlStyles.UserPaint |
                ControlStyles.AllPaintingInWmPaint |
                ControlStyles.OptimizedDoubleBuffer |
                ControlStyles.ResizeRedraw,
                true);
            if (layout != null)
                layout.Changed += LayoutChanged;
        }

        internal void UpdateOptions(bool captionLeft, bool tall, bool glass, bool mica, bool hover, int iconColor, string[] customIcons, string layoutLabel)
        {
            captionButtonsLeft = captionLeft;
            tallBar = tall;
            glassBar = glass;
            micaEnabled = mica;
            hoverHighlight = hover;
            iconColorWin32 = iconColor;
            if (customIcons != null)
            {
                for (int i = 0; i < ToolbarConfig.Count && i < customIcons.Length; i++)
                    iconPaths[i] = customIcons[i];
            }
            if (!string.IsNullOrEmpty(layoutLabel))
                layoutTag = layoutLabel;
            Invalidate();
        }

        private void LayoutChanged(object sender, EventArgs e)
        {
            Invalidate();
        }

        protected override void OnEnabledChanged(EventArgs e)
        {
            base.OnEnabledChanged(e);
            Invalidate();
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing && layout != null)
                layout.Changed -= LayoutChanged;
            base.Dispose(disposing);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.Clear(ThemeColors.CCard);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;

            bool dark = ThemeColors.Dark;
            bool active = Enabled;

            int headH = ThemeColors.S(22);
            Color titleColor = active ? ThemeColors.Accent : ThemeColors.Tint(ThemeColors.CSub, 150);
            Color hdrColor = active ? ThemeColors.CSub : ThemeColors.Tint(ThemeColors.CSub, 150);
            TextRenderer.DrawText(g, "LIVE BAR PREVIEW", headerFont,
                new Rectangle(ThemeColors.S(2), 0, ThemeColors.S(160), headH),
                titleColor,
                TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);

            string summary = BuildSummaryText(active);
            TextRenderer.DrawText(g, summary, statusFont,
                new Rectangle(ThemeColors.S(170), 0, Width - ThemeColors.S(172), headH),
                hdrColor,
                TextFormatFlags.Right | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);

            int barH = tallBar ? ThemeColors.S(88) : ThemeColors.S(76);
            int barY = headH + ThemeColors.S(4) + (Height - headH - ThemeColors.S(4) - barH) / 2;
            Rectangle frame = new Rectangle(1, barY, Math.Max(40, Width - 3), barH);
            int rad = ThemeColors.S(10);

            Color barBorder = active
                ? (micaEnabled
                    ? (dark ? Color.FromArgb(145, 92, 98, 134) : Color.FromArgb(200, 198, 206, 232))
                    : ThemeColors.CBorder)
                : ThemeColors.Dim(ThemeColors.CBorder, false);

            using (GraphicsPath barPath = ThemeColors.RoundRect(frame, rad))
            {
                // Title bar / window backdrop is controlled by Mica setting
                if (micaEnabled && active)
                {
                    Color g1 = dark ? Color.FromArgb(44, 52, 82) : Color.FromArgb(228, 237, 253);
                    Color g2 = dark ? Color.FromArgb(62, 46, 86) : Color.FromArgb(243, 229, 249);
                    using (LinearGradientBrush lg = new LinearGradientBrush(frame, g1, g2, LinearGradientMode.Horizontal))
                        g.FillPath(lg, barPath);
                }
                else
                {
                    Color solidTitle = active
                        ? (dark ? Color.FromArgb(28, 30, 40) : Color.FromArgb(234, 237, 244))
                        : (dark ? Color.FromArgb(24, 26, 36) : Color.FromArgb(238, 240, 245));
                    using (SolidBrush sb = new SolidBrush(solidTitle))
                        g.FillPath(sb, barPath);
                }

                Region oldClip = g.Clip;
                g.SetClip(barPath, CombineMode.Intersect);

                int capH = tallBar ? ThemeColors.S(28) : ThemeColors.S(24);
                Rectangle navRect = new Rectangle(frame.X, frame.Y + capH, frame.Width, frame.Height - capH);

                if (micaEnabled && active)
                {
                    Color streak = Color.FromArgb(dark ? 16 : 95, Color.White);
                    using (SolidBrush sb1 = new SolidBrush(streak))
                    {
                        Point[] p1 = new Point[]
                        {
                            new Point(frame.X + ThemeColors.S(115), frame.Y),
                            new Point(frame.X + ThemeColors.S(165), frame.Y),
                            new Point(frame.X + ThemeColors.S(230), frame.Bottom),
                            new Point(frame.X + ThemeColors.S(180), frame.Bottom)
                        };
                        g.FillPolygon(sb1, p1);
                        Point[] p2 = new Point[]
                        {
                            new Point(frame.X + ThemeColors.S(245), frame.Y),
                            new Point(frame.X + ThemeColors.S(270), frame.Y),
                            new Point(frame.X + ThemeColors.S(335), frame.Bottom),
                            new Point(frame.X + ThemeColors.S(310), frame.Bottom)
                        };
                        g.FillPolygon(sb1, p2);
                    }
                    using (Pen topGlow = new Pen(Color.FromArgb(dark ? 45 : 190, Color.White), 1f))
                        g.DrawLine(topGlow, frame.X + ThemeColors.S(8), frame.Y + 1, frame.Right - ThemeColors.S(8), frame.Y + 1);
                }

                // "Glass on navigation bar" ONLY removes the navigation bar background
                if (!glassBar)
                {
                    Color navBg = active
                        ? (dark ? Color.FromArgb(35, 38, 52) : Color.FromArgb(248, 249, 252))
                        : (dark ? Color.FromArgb(26, 28, 38) : Color.FromArgb(240, 242, 247));
                    using (SolidBrush nb = new SolidBrush(navBg))
                        g.FillRectangle(nb, navRect);
                    using (Pen sep = new Pen(active ? (dark ? Color.FromArgb(56, 60, 82) : Color.FromArgb(222, 226, 236)) : ThemeColors.Dim(ThemeColors.CBorder, false), 1f))
                        g.DrawLine(sep, navRect.X, navRect.Y, navRect.Right, navRect.Y);
                }

                DrawBarContent(g, frame, capH, dark, active);
                g.Clip = oldClip;

                using (Pen bp = new Pen(barBorder, 1f))
                    g.DrawPath(bp, barPath);
            }
        }

        private string BuildSummaryText(bool active)
        {
            if (!active) return layoutTag + " (extension & classic layout required)";
            List<string> parts = new List<string>();
            parts.Add(layoutTag == "Windows 7 Command bar" ? "Win7 Bar" : layoutTag);
            parts.Add(micaEnabled ? "Mica Title" : "Solid Title");
            parts.Add(glassBar ? "Glass Nav" : "Opaque Nav");
            parts.Add(captionButtonsLeft ? "Left Buttons" : "Right Buttons");
            if (tallBar) parts.Add("Tall Bar");
            if (hoverHighlight) parts.Add("Hover Highlight");
            if (iconColorWin32 >= 0) parts.Add("Custom Tint");
            return string.Join("  ·  ", parts.ToArray());
        }

        private void DrawBarContent(Graphics g, Rectangle bar, int capH, bool dark, bool active)
        {
            if (layout == null) return;

            DrawCaptionButtons(g, new Rectangle(bar.X, bar.Y, bar.Width, capH), dark, active, captionButtonsLeft);

            Rectangle navRow = new Rectangle(bar.X, bar.Y + capH, bar.Width, bar.Height - capH);
            int padX = ThemeColors.S(14);
            int contentLeft = navRow.X + padX;
            int contentRight = navRow.Right - padX;
            int contentWidth = Math.Max(80, contentRight - contentLeft);

            List<BarToken> leftTokens = BuildTokens(layout.DisplayItems(0));
            List<BarToken> midTokens = BuildTokens(layout.DisplayItems(1));
            List<BarToken> rightTokens = BuildTokens(layout.DisplayItems(2));

            int itemGap = ThemeColors.S(4);
            int zoneGap = ThemeColors.S(12);

            int leftFixed = MeasureZone(leftTokens, itemGap);
            int midFixed = MeasureZone(midTokens, itemGap);
            int rightFixed = MeasureZone(rightTokens, itemGap);

            bool hasAddr = ContainsId(leftTokens, ToolbarLayoutState.Address)
                || ContainsId(midTokens, ToolbarLayoutState.Address)
                || ContainsId(rightTokens, ToolbarLayoutState.Address);
            bool hasSearch = ContainsId(leftTokens, ToolbarLayoutState.Search)
                || ContainsId(midTokens, ToolbarLayoutState.Search)
                || ContainsId(rightTokens, ToolbarLayoutState.Search);

            int totalUsed = leftFixed + midFixed + rightFixed + zoneGap * 2;
            int remaining = Math.Max(0, contentWidth - totalUsed);

            int addrMin = ThemeColors.S(160);
            int searchMin = ThemeColors.S(140);
            int addrExtra = 0;
            int searchExtra = 0;
            if (hasAddr && hasSearch)
            {
                addrExtra = (remaining * 72) / 100;
                searchExtra = Math.Min(ThemeColors.S(54), remaining - addrExtra);
                addrExtra = remaining - searchExtra;
            }
            else if (hasAddr)
            {
                addrExtra = remaining;
            }
            else if (hasSearch)
            {
                searchExtra = Math.Min(ThemeColors.S(120), remaining);
            }

            ApplyBoxExpansion(leftTokens, addrMin + addrExtra, searchMin + searchExtra);
            ApplyBoxExpansion(midTokens, addrMin + addrExtra, searchMin + searchExtra);
            ApplyBoxExpansion(rightTokens, addrMin + addrExtra, searchMin + searchExtra);

            int leftW = MeasureZone(leftTokens, itemGap);
            int midW = MeasureZone(midTokens, itemGap);
            int rightW = MeasureZone(rightTokens, itemGap);

            int totalNeed = leftW + midW + rightW + zoneGap * 2;
            if (totalNeed > contentWidth)
            {
                float scale = (float)Math.Max(40, contentWidth - zoneGap * 2) / Math.Max(1, leftW + midW + rightW);
                ShrinkFlexTokens(leftTokens, scale);
                ShrinkFlexTokens(midTokens, scale);
                ShrinkFlexTokens(rightTokens, scale);
                leftW = MeasureZone(leftTokens, itemGap);
                midW = MeasureZone(midTokens, itemGap);
                rightW = MeasureZone(rightTokens, itemGap);
            }

            int boxH = tallBar ? ThemeColors.S(34) : ThemeColors.S(29);
            int boxY = navRow.Y + (navRow.Height - boxH) / 2 - ThemeColors.S(1);

            int hoverIdx = PickHoverTarget(leftTokens, midTokens, rightTokens);
            int globalIdx = 0;

            int lx = contentLeft;
            lx = DrawTokens(g, leftTokens, lx, boxY, boxH, itemGap, dark, active, hoverIdx, ref globalIdx);

            int rightStart = Math.Max(lx + zoneGap, contentRight - rightW);
            int midAvailStart = lx + zoneGap;
            int midAvailEnd = rightStart - zoneGap;
            int midStart = midAvailStart + Math.Max(0, (midAvailEnd - midAvailStart - midW) / 2);
            if (midTokens.Count > 0)
                DrawTokens(g, midTokens, midStart, boxY, boxH, itemGap, dark, active, hoverIdx, ref globalIdx);

            if (rightTokens.Count > 0)
                DrawTokens(g, rightTokens, rightStart, boxY, boxH, itemGap, dark, active, hoverIdx, ref globalIdx);
        }

        private static int PickHoverTarget(List<BarToken> l, List<BarToken> m, List<BarToken> r)
        {
            int idx = 0;
            int firstCmd = -1;
            int secondCmd = -1;
            foreach (List<BarToken> zone in new List<BarToken>[] { l, m, r })
            {
                for (int i = 0; i < zone.Count; i++)
                {
                    if (zone[i].IsCommand)
                    {
                        if (firstCmd < 0) firstCmd = idx;
                        else if (secondCmd < 0) { secondCmd = idx; break; }
                    }
                    idx++;
                }
                if (secondCmd >= 0) break;
            }
            return secondCmd >= 0 ? secondCmd : firstCmd;
        }

        private void DrawCaptionButtons(Graphics g, Rectangle strip, bool dark, bool active, bool onLeft)
        {
            int btnD = ThemeColors.S(10);
            int gap = ThemeColors.S(6);
            int totalW = btnD * 3 + gap * 2;
            int startX = onLeft ? (strip.X + ThemeColors.S(14)) : (strip.Right - ThemeColors.S(14) - totalW);
            int y = strip.Y + ThemeColors.S(9);

            Color muted = dark ? Color.FromArgb(active ? 200 : 100, 96, 102, 126) : Color.FromArgb(active ? 200 : 100, 178, 185, 202);
            Color close = Color.FromArgb(active ? 235 : 120, 239, 68, 68);
            Color min = Color.FromArgb(active ? 235 : 120, 245, 158, 11);
            Color max = Color.FromArgb(active ? 235 : 120, 34, 197, 94);
            Color[] colors = onLeft
                ? new Color[] { close, min, max }
                : new Color[] { muted, muted, close };

            for (int i = 0; i < 3; i++)
            {
                using (SolidBrush sb = new SolidBrush(colors[i]))
                    g.FillEllipse(sb, startX + i * (btnD + gap), y, btnD, btnD);
            }
        }

        private List<BarToken> BuildTokens(int[] ids)
        {
            List<BarToken> list = new List<BarToken>();
            if (ids == null) return list;
            int iconW = ThemeColors.S(28);
            int navW = ThemeColors.S(24);
            for (int i = 0; i < ids.Length; i++)
            {
                int id = ids[i];
                BarToken t = new BarToken { Id = id };
                if (ToolbarLayoutState.IsSpacer(id))
                {
                    t.IsSpacer = true;
                    t.Width = ThemeColors.S(24);
                }
                else if (id == ToolbarLayoutState.Address)
                {
                    t.IsAddress = true;
                    t.Width = ThemeColors.S(160);
                }
                else if (id == ToolbarLayoutState.Search)
                {
                    t.IsSearch = true;
                    t.Width = ThemeColors.S(140);
                }
                else if (id >= ToolbarLayoutState.Back && id <= ToolbarLayoutState.Up)
                {
                    t.IsNav = true;
                    t.Width = id == ToolbarLayoutState.History ? ThemeColors.S(16) : navW;
                }
                else if (id >= 0 && id < ToolbarConfig.Count)
                {
                    t.IsCommand = true;
                    t.Width = iconW;
                }
                else
                {
                    continue;
                }
                list.Add(t);
            }
            return list;
        }

        private static bool ContainsId(List<BarToken> list, int id)
        {
            for (int i = 0; i < list.Count; i++)
                if (list[i].Id == id) return true;
            return false;
        }

        private static int MeasureZone(List<BarToken> list, int gap)
        {
            if (list.Count == 0) return 0;
            int w = 0;
            for (int i = 0; i < list.Count; i++)
                w += list[i].Width + (i > 0 ? gap : 0);
            return w;
        }

        private static void ApplyBoxExpansion(List<BarToken> list, int addrW, int searchW)
        {
            for (int i = 0; i < list.Count; i++)
            {
                if (list[i].IsAddress) list[i].Width = addrW;
                else if (list[i].IsSearch) list[i].Width = searchW;
            }
        }

        private static void ShrinkFlexTokens(List<BarToken> list, float scale)
        {
            for (int i = 0; i < list.Count; i++)
            {
                if (list[i].IsAddress) list[i].Width = Math.Max(ThemeColors.S(100), (int)(list[i].Width * scale));
                else if (list[i].IsSearch) list[i].Width = Math.Max(ThemeColors.S(88), (int)(list[i].Width * scale));
                else if (list[i].IsSpacer) list[i].Width = Math.Max(ThemeColors.S(14), (int)(list[i].Width * scale));
            }
        }

        private int DrawTokens(Graphics g, List<BarToken> tokens, int x, int y, int h, int gap, bool dark, bool active, int hoverIdx, ref int globalIdx)
        {
            Color textC = active ? ThemeColors.CText : ThemeColors.Dim(ThemeColors.CText, false);
            Color subC = active ? ThemeColors.CSub : ThemeColors.Dim(ThemeColors.CSub, false);
            Color boxFill = active
                ? (dark ? Color.FromArgb(228, 22, 24, 34) : Color.FromArgb(250, 255, 255, 255))
                : (dark ? Color.FromArgb(140, 32, 34, 46) : Color.FromArgb(195, 245, 247, 252));
            Color boxBorder = active
                ? (dark ? Color.FromArgb(165, 76, 82, 110) : Color.FromArgb(215, 210, 216, 232))
                : ThemeColors.Dim(ThemeColors.CBorder, false);
            Color cmdTint = (!active || iconColorWin32 < 0)
                ? (active ? ThemeColors.CText : subC)
                : ColorTranslator.FromWin32(iconColorWin32);

            for (int i = 0; i < tokens.Count; i++)
            {
                BarToken tok = tokens[i];
                Rectangle r = new Rectangle(x, y, tok.Width, h);
                int rad = ThemeColors.S(6);

                if (tok.IsSpacer)
                {
                    Rectangle sr = new Rectangle(x + ThemeColors.S(1), y + ThemeColors.S(4), tok.Width - ThemeColors.S(2), h - ThemeColors.S(8));
                    using (GraphicsPath sp = ThemeColors.RoundRect(sr, ThemeColors.S(5)))
                    using (Pen dp = new Pen(Color.FromArgb(active ? 115 : 55, ThemeColors.CSub), 1f))
                    {
                        dp.DashStyle = DashStyle.Dash;
                        g.DrawPath(dp, sp);
                    }
                }
                else if (tok.IsAddress)
                {
                    using (GraphicsPath bp = ThemeColors.RoundRect(r, rad))
                    {
                        using (SolidBrush sb = new SolidBrush(boxFill)) g.FillPath(sb, bp);
                        using (Pen p = new Pen(boxBorder, 1f)) g.DrawPath(p, bp);
                    }
                    Rectangle fIcon = new Rectangle(r.X + ThemeColors.S(8), r.Y, ThemeColors.S(16), r.Height);
                    TextRenderer.DrawText(g, ThemeColors.Glyph(0xE7F4), smallGlyphFont, fIcon,
                        active ? ThemeColors.Accent : subC,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                    Rectangle pathRect = new Rectangle(r.X + ThemeColors.S(28), r.Y, Math.Max(10, r.Width - ThemeColors.S(50)), r.Height);
                    TextRenderer.DrawText(g, "›   This PC   ›", boxFont, pathRect, textC,
                        TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                    Rectangle dropIcon = new Rectangle(r.Right - ThemeColors.S(22), r.Y, ThemeColors.S(16), r.Height);
                    TextRenderer.DrawText(g, ThemeColors.Glyph(0xE70D), smallGlyphFont, dropIcon, subC,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                }
                else if (tok.IsSearch)
                {
                    using (GraphicsPath bp = ThemeColors.RoundRect(r, rad))
                    {
                        using (SolidBrush sb = new SolidBrush(boxFill)) g.FillPath(sb, bp);
                        using (Pen p = new Pen(boxBorder, 1f)) g.DrawPath(p, bp);
                    }
                    Rectangle lblR = new Rectangle(r.X + ThemeColors.S(10), r.Y, Math.Max(8, r.Width - ThemeColors.S(32)), r.Height);
                    TextRenderer.DrawText(g, "Search This PC", boxFont, lblR, subC,
                        TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                    Rectangle sIcon = new Rectangle(r.Right - ThemeColors.S(22), r.Y, ThemeColors.S(16), r.Height);
                    TextRenderer.DrawText(g, ThemeColors.Glyph(0xE721), smallGlyphFont, sIcon, subC,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                }
                else if (tok.IsNav)
                {
                    TextRenderer.DrawText(g, NativeGlyph(tok.Id), navGlyphFont, r, subC,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                }
                else if (tok.IsCommand)
                {
                    bool showHover = active && hoverHighlight && globalIdx == hoverIdx;
                    if (showHover)
                    {
                        int sq = Math.Min(r.Width, h - ThemeColors.S(2));
                        Rectangle hr = new Rectangle(r.X + (r.Width - sq) / 2, r.Y + (r.Height - sq) / 2, sq, sq);
                        using (GraphicsPath hp = ThemeColors.RoundRect(hr, ThemeColors.S(6)))
                        {
                            using (SolidBrush hb = new SolidBrush(Color.FromArgb(dark ? 78 : 42, ThemeColors.Accent)))
                                g.FillPath(hb, hp);
                            using (Pen hpPen = new Pen(Color.FromArgb(dark ? 200 : 145, ThemeColors.Accent), 1f))
                                g.DrawPath(hpPen, hp);
                        }
                    }

                    int iconSize = ThemeColors.S(16);
                    Rectangle iconR = new Rectangle(r.X + (r.Width - iconSize) / 2, r.Y + (r.Height - iconSize) / 2, iconSize, iconSize);
                    Image thumb = tok.Id >= 0 && tok.Id < iconPaths.Length ? FluentMenus.LoadIconThumbnail(iconPaths[tok.Id]) : null;
                    if (thumb != null)
                    {
                        g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                        g.DrawImage(thumb, iconR);
                    }
                    else
                    {
                        Color glyphC = showHover ? ThemeColors.Accent : cmdTint;
                        TextRenderer.DrawText(g, CommandGlyph(tok.Id), glyphFont, r, glyphC,
                            TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                    }
                }

                globalIdx++;
                x += tok.Width + gap;
            }
            return x;
        }

        private static string CommandGlyph(int id)
        {
            switch (id)
            {
                case 0: return ThemeColors.Glyph(0xE8C8);
                case 1: return ThemeColors.Glyph(0xE77F);
                case 2: return ThemeColors.Glyph(0xE8C6);
                case 3: return ThemeColors.Glyph(0xE74D);
                case 4: return ThemeColors.Glyph(0xE8AC);
                case 5: return ThemeColors.Glyph(0xE72C);
                case 6: return ThemeColors.Glyph(0xE8F4);
                case 7: return ThemeColors.Glyph(0xE762);
                case 8: return ThemeColors.Glyph(0xE8A9);
                default: return ThemeColors.Glyph(0xE8B7);
            }
        }

        private static string NativeGlyph(int id)
        {
            switch (id)
            {
                case ToolbarLayoutState.Back: return ThemeColors.Glyph(0xE72B);
                case ToolbarLayoutState.Forward: return ThemeColors.Glyph(0xE72A);
                case ToolbarLayoutState.History: return ThemeColors.Glyph(0xE70D);
                case ToolbarLayoutState.Up: return ThemeColors.Glyph(0xE74A);
                default: return "";
            }
        }
    }
}
