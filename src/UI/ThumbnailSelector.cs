using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    public enum ThumbnailStyle
    {
        ExplorerWin7,
        ExplorerWin10,
        ExplorerWin11,
        MenuWin10,
        MenuWin11
    }

    public class ThumbnailOption
    {
        public string Title { get; set; }
        public string Subtitle { get; set; }
        public ThumbnailStyle Style { get; set; }

        public ThumbnailOption(string title, string subtitle, ThumbnailStyle style)
        {
            Title = title;
            Subtitle = subtitle;
            Style = style;
        }
    }

    public class ThumbnailSelector : Control
    {
        private readonly List<ThumbnailOption> items = new List<ThumbnailOption>();
        private int selectedIndex = 0;
        private int hoverIndex = -1;
        private bool takeOwnershipEnabled = false;
        private bool disableMica = false;

        public event EventHandler SelectedChanged;

        public int SelectedIndex
        {
            get { return selectedIndex; }
            set
            {
                if (items.Count == 0) return;
                int clamped = Math.Max(0, Math.Min(items.Count - 1, value));
                if (selectedIndex != clamped)
                {
                    selectedIndex = clamped;
                    Invalidate();
                    if (SelectedChanged != null) SelectedChanged(this, EventArgs.Empty);
                }
            }
        }

        public bool TakeOwnershipEnabled
        {
            get { return takeOwnershipEnabled; }
            set
            {
                if (takeOwnershipEnabled != value)
                {
                    takeOwnershipEnabled = value;
                    Invalidate();
                }
            }
        }

        public bool DisableMica
        {
            get { return disableMica; }
            set
            {
                if (disableMica != value)
                {
                    disableMica = value;
                    Invalidate();
                }
            }
        }

        public int Count { get { return items.Count; } }

        public ThumbnailSelector()
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.Selectable, true);

            BackColor = ThemeColors.CCard;
            TabStop = true;
            Cursor = Cursors.Hand;
        }

        public void AddItem(string title, string subtitle, ThumbnailStyle style)
        {
            items.Add(new ThumbnailOption(title, subtitle, style));
            Invalidate();
        }

        public Rectangle GetItemRect(int index)
        {
            if (index < 0 || index >= items.Count) return Rectangle.Empty;

            if (items.Count == 1)
            {
                int singleW = Math.Min(Width, ThemeColors.S(248));
                int sx = Math.Max(0, (Width - singleW) / 2);
                return new Rectangle(sx, 1, Math.Max(1, singleW), Math.Max(1, Height - 2));
            }

            int gap = ThemeColors.S(10);
            int n = items.Count;
            int itemW = (Width - gap * (n - 1)) / n;
            int x = index * (itemW + gap);
            int w = (index == n - 1) ? (Width - x) : itemW;
            return new Rectangle(x, 1, Math.Max(1, w), Math.Max(1, Height - 2));
        }

        private int HitTest(Point pt)
        {
            for (int i = 0; i < items.Count; i++)
            {
                Rectangle r = GetItemRect(i);
                if (r.Contains(pt)) return i;
            }
            return -1;
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            int idx = HitTest(e.Location);
            if (idx != hoverIndex)
            {
                hoverIndex = idx;
                Cursor = idx >= 0 ? Cursors.Hand : Cursors.Default;
                Invalidate();
            }
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            base.OnMouseLeave(e);
            if (hoverIndex != -1)
            {
                hoverIndex = -1;
                Cursor = Cursors.Default;
                Invalidate();
            }
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            Focus();
            int idx = HitTest(e.Location);
            if (idx >= 0) SelectedIndex = idx;
        }

        protected override void OnGotFocus(EventArgs e)
        {
            base.OnGotFocus(e);
            Invalidate();
        }

        protected override void OnLostFocus(EventArgs e)
        {
            base.OnLostFocus(e);
            Invalidate();
        }

        protected override bool IsInputKey(Keys keyData)
        {
            switch (keyData & Keys.KeyCode)
            {
                case Keys.Left:
                case Keys.Right:
                case Keys.Up:
                case Keys.Down:
                case Keys.Home:
                case Keys.End:
                    return true;
            }
            return base.IsInputKey(keyData);
        }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            if (items.Count == 0) return;

            switch (e.KeyCode)
            {
                case Keys.Left:
                case Keys.Up:
                    SelectedIndex = Math.Max(0, selectedIndex - 1);
                    e.Handled = true;
                    break;
                case Keys.Right:
                case Keys.Down:
                    SelectedIndex = Math.Min(items.Count - 1, selectedIndex + 1);
                    e.Handled = true;
                    break;
                case Keys.Home:
                    SelectedIndex = 0;
                    e.Handled = true;
                    break;
                case Keys.End:
                    SelectedIndex = items.Count - 1;
                    e.Handled = true;
                    break;
            }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.Clear(ThemeColors.CCard);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;

            if (items.Count == 0) return;

            Font titleFont = ThemeColors.F("Segoe UI Semibold", 9.25f);
            Font subFont = ThemeColors.F("Segoe UI", 8.25f);
            Font badgeFont = ThemeColors.F("Segoe UI Semibold", 7.3f);

            int rad = ThemeColors.S(14);
            bool dark = ThemeColors.Dark;

            for (int i = 0; i < items.Count; i++)
            {
                Rectangle itemR = GetItemRect(i);
                bool isSelected = (i == selectedIndex);
                bool isHovered = (i == hoverIndex && !isSelected);

                int divY = itemR.Bottom - ThemeColors.S(48);
                Rectangle imgBox = new Rectangle(
                    itemR.X + ThemeColors.S(8),
                    itemR.Top + ThemeColors.S(8),
                    Math.Max(10, itemR.Width - ThemeColors.S(16)),
                    Math.Max(10, divY - itemR.Top - ThemeColors.S(14)));

                using (GraphicsPath cardPath = ThemeColors.RoundRect(itemR, rad))
                {
                    using (SolidBrush bgBrush = new SolidBrush(ThemeColors.CTile))
                        g.FillPath(bgBrush, cardPath);

                    if (isSelected)
                    {
                        Rectangle borderR = new Rectangle(itemR.X + 1, itemR.Y + 1, itemR.Width - 2, itemR.Height - 2);
                        using (GraphicsPath bPath = ThemeColors.RoundRect(borderR, Math.Max(2, rad - 1)))
                        using (Pen p = new Pen(ThemeColors.CPink, 2f))
                            g.DrawPath(p, bPath);
                    }
                    else if (isHovered)
                    {
                        using (Pen p = new Pen(ThemeColors.Tint(ThemeColors.Accent, 180), 1.25f))
                            g.DrawPath(p, cardPath);
                    }
                    else
                    {
                        using (Pen p = new Pen(ThemeColors.CTileBorder, 1f))
                            g.DrawPath(p, cardPath);
                    }

                    using (Pen divPen = new Pen(isSelected ? ThemeColors.Tint(ThemeColors.CPink, 70) : ThemeColors.CTileBorder, 1f))
                        g.DrawLine(divPen, itemR.X + ThemeColors.S(8), divY, itemR.Right - ThemeColors.S(8), divY);

                    DrawVectorPreview(g, items[i].Style, imgBox, dark, isSelected, takeOwnershipEnabled, disableMica);
                }

                if (isSelected && Focused && Enabled)
                {
                    Rectangle focusR = new Rectangle(itemR.X + 3, itemR.Y + 3, Math.Max(4, itemR.Width - 6), Math.Max(4, itemR.Height - 6));
                    using (GraphicsPath fPath = ThemeColors.RoundRect(focusR, Math.Max(2, rad - 3)))
                    using (Pen fPen = new Pen(ThemeColors.Tint(ThemeColors.Accent, 210), 1.25f))
                    {
                        fPen.DashStyle = DashStyle.Dot;
                        g.DrawPath(fPen, fPath);
                    }
                }

                if (isSelected)
                {
                    string badgeText = "✓ Active";
                    Size bTextSz = TextRenderer.MeasureText(badgeText, badgeFont, new Size(200, 30), TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                    int badgeW = bTextSz.Width + ThemeColors.S(10);
                    int badgeH = ThemeColors.S(16);
                    Rectangle badgeR = new Rectangle(itemR.Right - badgeW - ThemeColors.S(6), itemR.Top + ThemeColors.S(6), badgeW, badgeH);

                    using (GraphicsPath badgePath = ThemeColors.RoundRect(badgeR, ThemeColors.S(8)))
                    using (SolidBrush badgeBrush = new SolidBrush(ThemeColors.CPink))
                        g.FillPath(badgeBrush, badgePath);

                    TextRenderer.DrawText(g, badgeText, badgeFont, badgeR, Color.White,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                }

                int titleY = divY + ThemeColors.S(5);
                Rectangle titleR = new Rectangle(itemR.X + ThemeColors.S(4), titleY, itemR.Width - ThemeColors.S(8), ThemeColors.S(18));
                TextRenderer.DrawText(g, items[i].Title, titleFont, titleR, ThemeColors.CText,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);

                int subY = titleY + ThemeColors.S(16);
                Rectangle subR = new Rectangle(itemR.X + ThemeColors.S(4), subY, itemR.Width - ThemeColors.S(8), ThemeColors.S(16));
                Color subColor = isSelected ? ThemeColors.CPink : ThemeColors.CSub;
                TextRenderer.DrawText(g, items[i].Subtitle, subFont, subR, subColor,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
            }
        }

        private static void DrawVectorPreview(Graphics g, ThumbnailStyle style, Rectangle box, bool dark, bool selected, bool takeOwnership, bool disableMica)
        {
            Color winBg = dark ? Color.FromArgb(24, 26, 38) : Color.White;
            Color winBorder = dark ? Color.FromArgb(64, 68, 92) : Color.FromArgb(204, 210, 224);
            Color neutralChrome = dark ? Color.FromArgb(30, 31, 40) : Color.FromArgb(228, 231, 240);
            Color neutralNavPane = dark ? Color.FromArgb(28, 30, 40) : Color.FromArgb(240, 242, 248);
            Color micaStart = dark ? Color.FromArgb(58, 74, 122) : Color.FromArgb(196, 220, 254);
            Color micaEnd = dark ? Color.FromArgb(82, 52, 118) : Color.FromArgb(232, 212, 254);
            Color cmdMicaStart = dark ? Color.FromArgb(38, 44, 70) : Color.FromArgb(232, 240, 254);
            Color cmdMicaEnd = dark ? Color.FromArgb(48, 38, 68) : Color.FromArgb(244, 234, 254);
            Color muted = dark ? Color.FromArgb(72, 77, 102) : Color.FromArgb(188, 196, 214);
            Color subtle = dark ? Color.FromArgb(52, 56, 76) : Color.FromArgb(216, 222, 236);
            Color gold = Color.FromArgb(242, 184, 58);
            Color sky = ThemeColors.Accent;

            if (style == ThumbnailStyle.ExplorerWin7 || style == ThumbnailStyle.ExplorerWin10 || style == ThumbnailStyle.ExplorerWin11)
            {
                int w = Math.Min(box.Width - ThemeColors.S(6), ThemeColors.S(184));
                int h = Math.Min(box.Height - ThemeColors.S(4), ThemeColors.S(102));
                Rectangle win = new Rectangle(box.X + (box.Width - w) / 2, box.Y + (box.Height - h) / 2, w, h);

                using (GraphicsPath wp = RoundPath(win, ThemeColors.S(7)))
                {
                    using (SolidBrush wb = new SolidBrush(winBg)) g.FillPath(wb, wp);
                    Region old = g.Clip;
                    g.SetClip(wp, CombineMode.Intersect);

                    if (style == ThumbnailStyle.ExplorerWin7)
                    {
                        int topH = ThemeColors.S(24);
                        Rectangle topRect = new Rectangle(win.X, win.Y, win.Width, topH);
                        if (!disableMica)
                        {
                            using (LinearGradientBrush lb = new LinearGradientBrush(topRect, micaStart, micaEnd, LinearGradientMode.Horizontal))
                                g.FillRectangle(lb, topRect);
                        }
                        else
                        {
                            using (SolidBrush sb = new SolidBrush(neutralChrome))
                                g.FillRectangle(sb, topRect);
                        }
                        using (Pen div = new Pen(subtle, 1f))
                            g.DrawLine(div, win.X, topRect.Bottom, win.Right, topRect.Bottom);

                        // Navigation circles + Address bar + Search box vertically centered (no 3 caption dots, no Organize bar)
                        int navD = ThemeColors.S(7);
                        int navY = win.Y + (topH - navD) / 2;
                        FillCircle(g, win.X + ThemeColors.S(7), navY, navD, sky);
                        FillCircle(g, win.X + ThemeColors.S(16), navY, navD, muted);
                        int pillH = ThemeColors.S(9);
                        int pillY = win.Y + (topH - pillH) / 2;
                        FillPill(g, new RectangleF(win.X + ThemeColors.S(27), pillY, win.Width - ThemeColors.S(63), pillH),
                            dark ? Color.FromArgb(26, 29, 42) : Color.White, ThemeColors.S(4));
                        FillPill(g, new RectangleF(win.Right - ThemeColors.S(32), pillY, ThemeColors.S(25), pillH),
                            dark ? Color.FromArgb(26, 29, 42) : Color.White, ThemeColors.S(4));

                        DrawExplorerBody(g, win, topRect.Bottom, neutralNavPane, subtle, muted, gold, sky);
                    }
                    else if (style == ThumbnailStyle.ExplorerWin10)
                    {
                        // Windows 10 layout NEVER shows Mica effect
                        int capH = ThemeColors.S(15);
                        Rectangle capRect = new Rectangle(win.X, win.Y, win.Width, capH);
                        using (SolidBrush cb = new SolidBrush(neutralChrome)) g.FillRectangle(cb, capRect);
                        FillPill(g, new RectangleF(win.X + ThemeColors.S(7), win.Y + ThemeColors.S(4), ThemeColors.S(20), ThemeColors.S(7)), sky, ThemeColors.S(2));
                        FillPill(g, new RectangleF(win.X + ThemeColors.S(30), win.Y + ThemeColors.S(4), ThemeColors.S(18), ThemeColors.S(7)), muted, ThemeColors.S(2));
                        FillPill(g, new RectangleF(win.X + ThemeColors.S(51), win.Y + ThemeColors.S(4), ThemeColors.S(18), ThemeColors.S(7)), muted, ThemeColors.S(2));

                        int ribY = win.Y + capH;
                        int ribH = ThemeColors.S(25);
                        using (SolidBrush rb = new SolidBrush(dark ? Color.FromArgb(32, 35, 50) : Color.FromArgb(244, 246, 252)))
                            g.FillRectangle(rb, win.X, ribY, win.Width, ribH);
                        using (Pen rp = new Pen(subtle, 1f))
                            g.DrawLine(rp, win.X, ribY + ribH, win.Right, ribY + ribH);

                        int rx = win.X + ThemeColors.S(7);
                        int bw = ThemeColors.S(15);
                        int bh = ThemeColors.S(15);
                        int by = ribY + ThemeColors.S(5);
                        FillPill(g, new RectangleF(rx, by, bw, bh), sky, ThemeColors.S(3));
                        FillPill(g, new RectangleF(rx + ThemeColors.S(19), by, bw, bh), gold, ThemeColors.S(3));
                        FillPill(g, new RectangleF(rx + ThemeColors.S(38), by, bw, bh), muted, ThemeColors.S(3));
                        FillPill(g, new RectangleF(rx + ThemeColors.S(57), by, bw, bh), Color.FromArgb(228, 88, 88), ThemeColors.S(3));
                        FillPill(g, new RectangleF(rx + ThemeColors.S(78), by + ThemeColors.S(3), win.Width - ThemeColors.S(96), ThemeColors.S(9)), subtle, ThemeColors.S(3));

                        DrawExplorerBody(g, win, ribY + ribH, neutralNavPane, subtle, muted, gold, sky);
                    }
                    else
                    {
                        // Windows 11 layout: Mica on top header/command bars ONLY (never on side navigation pane)
                        int tabH = ThemeColors.S(16);
                        Rectangle tabRect = new Rectangle(win.X, win.Y, win.Width, tabH);
                        if (!disableMica)
                        {
                            using (LinearGradientBrush lb = new LinearGradientBrush(tabRect, micaStart, micaEnd, LinearGradientMode.Horizontal))
                                g.FillRectangle(lb, tabRect);
                        }
                        else
                        {
                            using (SolidBrush tb = new SolidBrush(neutralChrome)) g.FillRectangle(tb, tabRect);
                        }
                        FillPill(g, new RectangleF(win.X + ThemeColors.S(7), win.Y + ThemeColors.S(4), ThemeColors.S(42), ThemeColors.S(11)), winBg, ThemeColors.S(4));
                        FillPill(g, new RectangleF(win.X + ThemeColors.S(12), win.Y + ThemeColors.S(8), ThemeColors.S(22), ThemeColors.S(3)), muted, ThemeColors.S(1.5f));

                        int cmdY = win.Y + tabH;
                        int cmdH = ThemeColors.S(20);
                        if (!disableMica)
                        {
                            using (LinearGradientBrush clb = new LinearGradientBrush(new Rectangle(win.X, cmdY, win.Width, cmdH),
                                cmdMicaStart, cmdMicaEnd, LinearGradientMode.Horizontal))
                                g.FillRectangle(clb, win.X, cmdY, win.Width, cmdH);
                        }
                        else
                        {
                            using (SolidBrush cb = new SolidBrush(winBg)) g.FillRectangle(cb, win.X, cmdY, win.Width, cmdH);
                        }
                        using (Pen cp = new Pen(subtle, 1f)) g.DrawLine(cp, win.X, cmdY + cmdH, win.Right, cmdY + cmdH);

                        FillPill(g, new RectangleF(win.X + ThemeColors.S(8), cmdY + ThemeColors.S(4), ThemeColors.S(26), ThemeColors.S(12)), sky, ThemeColors.S(4));
                        int ix = win.X + ThemeColors.S(40);
                        for (int k = 0; k < 4; k++)
                        {
                            FillPill(g, new RectangleF(ix + k * ThemeColors.S(13), cmdY + ThemeColors.S(6), ThemeColors.S(8), ThemeColors.S(8)), muted, ThemeColors.S(2));
                        }

                        DrawExplorerBody(g, win, cmdY + cmdH, neutralNavPane, subtle, muted, gold, sky);
                    }

                    g.Clip = old;
                    using (Pen wpPen = new Pen(selected ? Color.FromArgb(140, ThemeColors.CPink) : winBorder, 1f))
                        g.DrawPath(wpPen, wp);
                }
            }
            else if (style == ThumbnailStyle.MenuWin10)
            {
                int mw = Math.Min(box.Width - ThemeColors.S(16), ThemeColors.S(116));
                int mh = Math.Min(box.Height - ThemeColors.S(4), ThemeColors.S(102));
                Rectangle menu = new Rectangle(box.X + (box.Width - mw) / 2, box.Y + (box.Height - mh) / 2, mw, mh);

                Color mBg = dark ? Color.FromArgb(30, 32, 44) : Color.White;
                using (SolidBrush mb = new SolidBrush(mBg)) g.FillRectangle(mb, menu);

                int y = menu.Y + ThemeColors.S(7);
                int rowH = ThemeColors.S(11);
                FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), y, mw * 0.56f, ThemeColors.S(5)), muted, ThemeColors.S(2));
                y += rowH;

                Rectangle activeRow = new Rectangle(menu.X + ThemeColors.S(3), y - 1, mw - ThemeColors.S(6), ThemeColors.S(14));
                using (SolidBrush ab = new SolidBrush(Color.FromArgb(dark ? 110 : 42, sky)))
                    g.FillRectangle(ab, activeRow);
                FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), y + ThemeColors.S(4), mw * 0.62f, ThemeColors.S(5)), sky, ThemeColors.S(2));
                y += ThemeColors.S(16);

                using (Pen sp = new Pen(subtle, 1f))
                    g.DrawLine(sp, menu.X + ThemeColors.S(7), y, menu.Right - ThemeColors.S(7), y);
                y += ThemeColors.S(6);

                FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), y, mw * 0.48f, ThemeColors.S(5)), muted, ThemeColors.S(2));
                y += rowH;

                if (takeOwnership)
                {
                    Rectangle ownRow = new Rectangle(menu.X + ThemeColors.S(3), y - 1, mw - ThemeColors.S(6), ThemeColors.S(14));
                    using (GraphicsPath op = RoundPath(ownRow, ThemeColors.S(3)))
                    using (SolidBrush ob = new SolidBrush(Color.FromArgb(dark ? 95 : 46, ThemeColors.CPink)))
                        g.FillPath(ob, op);
                    FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), y + ThemeColors.S(3), ThemeColors.S(7), ThemeColors.S(7)), ThemeColors.CPink, ThemeColors.S(2));
                    FillPill(g, new RectangleF(menu.X + ThemeColors.S(20), y + ThemeColors.S(4), mw * 0.58f, ThemeColors.S(5)), ThemeColors.CPink, ThemeColors.S(2));
                    y += ThemeColors.S(16);
                }
                else
                {
                    FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), y, mw * 0.54f, ThemeColors.S(5)), subtle, ThemeColors.S(2));
                    y += rowH;
                }

                if (y + ThemeColors.S(8) < menu.Bottom)
                {
                    using (Pen sp = new Pen(subtle, 1f))
                        g.DrawLine(sp, menu.X + ThemeColors.S(7), y, menu.Right - ThemeColors.S(7), y);
                    y += ThemeColors.S(6);
                    if (y + ThemeColors.S(5) < menu.Bottom)
                        FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), y, mw * 0.42f, ThemeColors.S(5)), muted, ThemeColors.S(2));
                }

                using (Pen bp = new Pen(selected ? Color.FromArgb(140, ThemeColors.CPink) : winBorder, 1f))
                    g.DrawRectangle(bp, menu);
            }
            else
            {
                int mw = Math.Min(box.Width - ThemeColors.S(14), ThemeColors.S(120));
                int mh = Math.Min(box.Height - ThemeColors.S(4), ThemeColors.S(102));
                Rectangle menu = new Rectangle(box.X + (box.Width - mw) / 2, box.Y + (box.Height - mh) / 2, mw, mh);

                Color mBg = dark ? Color.FromArgb(34, 37, 52) : Color.FromArgb(250, 251, 255);
                using (GraphicsPath mp = RoundPath(menu, ThemeColors.S(9)))
                {
                    using (SolidBrush mb = new SolidBrush(mBg)) g.FillPath(mb, mp);

                    int stripH = ThemeColors.S(22);
                    int iy = menu.Y + ThemeColors.S(7);
                    int gap = (mw - ThemeColors.S(16) - 5 * ThemeColors.S(11)) / 4;
                    int ix = menu.X + ThemeColors.S(8);
                    for (int k = 0; k < 5; k++)
                    {
                        Color ic = k == 0 ? sky : (k == 4 ? Color.FromArgb(228, 92, 92) : muted);
                        FillPill(g, new RectangleF(ix, iy, ThemeColors.S(11), ThemeColors.S(11)), ic, ThemeColors.S(3));
                        ix += ThemeColors.S(11) + Math.Max(2, gap);
                    }

                    int div = menu.Y + stripH;
                    using (Pen sp = new Pen(subtle, 1f))
                        g.DrawLine(sp, menu.X + ThemeColors.S(7), div, menu.Right - ThemeColors.S(7), div);

                    int ry = div + ThemeColors.S(6);
                    FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), ry, mw * 0.56f, ThemeColors.S(5)), dark ? Color.FromArgb(195, 200, 222) : Color.FromArgb(52, 58, 76), ThemeColors.S(2.5f));
                    ry += ThemeColors.S(12);
                    FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), ry, mw * 0.44f, ThemeColors.S(5)), muted, ThemeColors.S(2.5f));
                    ry += ThemeColors.S(12);
                    FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), ry, mw * 0.60f, ThemeColors.S(5)), muted, ThemeColors.S(2.5f));
                    ry += ThemeColors.S(13);

                    using (Pen sp = new Pen(subtle, 1f))
                        g.DrawLine(sp, menu.X + ThemeColors.S(7), ry, menu.Right - ThemeColors.S(7), ry);
                    ry += ThemeColors.S(6);

                    Rectangle moreR = new Rectangle(menu.X + ThemeColors.S(5), ry - ThemeColors.S(2), mw - ThemeColors.S(10), ThemeColors.S(14));
                    using (GraphicsPath ap = RoundPath(moreR, ThemeColors.S(4)))
                    using (SolidBrush ab = new SolidBrush(Color.FromArgb(dark ? 90 : 38, sky)))
                        g.FillPath(ab, ap);
                    FillPill(g, new RectangleF(menu.X + ThemeColors.S(9), ry + ThemeColors.S(2), mw * 0.54f, ThemeColors.S(5)), sky, ThemeColors.S(2.5f));

                    using (Pen bp = new Pen(selected ? Color.FromArgb(140, ThemeColors.CPink) : winBorder, 1f))
                        g.DrawPath(bp, mp);
                }
            }
        }

        private static void DrawExplorerBody(Graphics g, Rectangle win, int bodyTop, Color chrome, Color subtle, Color muted, Color gold, Color sky)
        {
            int bodyH = Math.Max(10, win.Bottom - bodyTop);
            int navW = Math.Max(22, win.Width * 28 / 100);
            using (SolidBrush sb = new SolidBrush(chrome))
                g.FillRectangle(sb, win.X, bodyTop, navW, bodyH);
            using (Pen sp = new Pen(subtle, 1f))
                g.DrawLine(sp, win.X + navW, bodyTop, win.X + navW, win.Bottom);

            int ny = bodyTop + ThemeColors.S(7);
            for (int r = 0; r < 3; r++)
            {
                if (ny + ThemeColors.S(5) > win.Bottom - ThemeColors.S(4)) break;
                FillPill(g, new RectangleF(win.X + ThemeColors.S(6), ny, navW - ThemeColors.S(12), ThemeColors.S(4)),
                    r == 1 ? sky : muted, ThemeColors.S(2));
                ny += ThemeColors.S(9);
            }

            int gx = win.X + navW + ThemeColors.S(9);
            int gy = bodyTop + ThemeColors.S(7);
            int boxW = ThemeColors.S(16);
            int boxH = ThemeColors.S(13);
            for (int k = 0; k < 3; k++)
            {
                int fx = gx + k * ThemeColors.S(24);
                if (fx + boxW > win.Right - ThemeColors.S(6)) break;
                FillPill(g, new RectangleF(fx, gy, boxW, boxH), k == 2 ? sky : gold, ThemeColors.S(2.5f));
                FillPill(g, new RectangleF(fx, gy + boxH + ThemeColors.S(3), boxW, ThemeColors.S(3)), muted, ThemeColors.S(1.5f));
            }
        }

        private static void FillCircle(Graphics g, int x, int y, int d, Color color)
        {
            using (SolidBrush sb = new SolidBrush(color))
                g.FillEllipse(sb, x, y, d, d);
        }

        private static void FillPill(Graphics g, RectangleF rect, Color color, float radius)
        {
            if (rect.Width <= 0.5f || rect.Height <= 0.5f) return;
            using (GraphicsPath p = RoundPath(rect, radius))
            using (SolidBrush b = new SolidBrush(color))
                g.FillPath(b, p);
        }

        private static GraphicsPath RoundPath(RectangleF rect, float radius)
        {
            GraphicsPath path = new GraphicsPath();
            float r = Math.Min(radius, Math.Min(rect.Width, rect.Height) / 2f);
            if (r <= 0.4f)
            {
                path.AddRectangle(rect);
                return path;
            }
            float d = r * 2f;
            path.AddArc(rect.X, rect.Y, d, d, 180f, 90f);
            path.AddArc(rect.Right - d, rect.Y, d, d, 270f, 90f);
            path.AddArc(rect.Right - d, rect.Bottom - d, d, d, 0f, 90f);
            path.AddArc(rect.X, rect.Bottom - d, d, d, 90f, 90f);
            path.CloseFigure();
            return path;
        }
    }
}
