using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    internal enum MiniPreviewKind
    {
        ThemeSync,
        CaptionButtons,
        TallNavBar,
        DetailsBottom,
        NavGlass,
        StatusBar,
        HideTitleText,
        HideTitleIcon
    }

    internal sealed class OptionMiniPreview : Control
    {
        private MiniPreviewKind kind;
        private bool checkedState;

        public OptionMiniPreview(MiniPreviewKind kind, int width, int height)
        {
            this.kind = kind;
            Size = new Size(width, height);
            BackColor = ThemeColors.CCard;
            SetStyle(
                ControlStyles.UserPaint |
                ControlStyles.AllPaintingInWmPaint |
                ControlStyles.OptimizedDoubleBuffer |
                ControlStyles.ResizeRedraw,
                true);
        }

        public MiniPreviewKind Kind
        {
            get { return kind; }
            set
            {
                if (kind != value)
                {
                    kind = value;
                    Invalidate();
                }
            }
        }

        public bool Checked
        {
            get { return checkedState; }
            set
            {
                if (checkedState != value)
                {
                    checkedState = value;
                    Invalidate();
                }
            }
        }

        protected override void OnEnabledChanged(EventArgs e)
        {
            base.OnEnabledChanged(e);
            Invalidate();
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.Clear(ThemeColors.CCard);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;

            bool dark = ThemeColors.Dark;
            bool on = checkedState;
            bool active = Enabled;

            Rectangle frame = new Rectangle(1, 1, Math.Max(4, Width - 3), Math.Max(4, Height - 3));
            float radius = ThemeColors.S(6);

            Color bg = on
                ? (dark ? Color.FromArgb(active ? 255 : 150, 22, 24, 34) : Color.FromArgb(active ? 255 : 170, 246, 247, 252))
                : (dark ? Color.FromArgb(active ? 255 : 140, 20, 22, 30) : Color.FromArgb(active ? 255 : 165, 240, 242, 248));
            Color border = on
                ? (active ? Color.FromArgb(dark ? 175 : 145, ThemeColors.Accent) : ThemeColors.CBorder)
                : ThemeColors.CBorder;
            Color chrome = dark ? Color.FromArgb(active ? 255 : 140, 34, 37, 50) : Color.FromArgb(active ? 255 : 170, 226, 230, 242);
            Color mutedBar = dark ? Color.FromArgb(active ? 255 : 130, 62, 66, 86) : Color.FromArgb(active ? 255 : 150, 196, 202, 218);
            Color subtleLine = dark ? Color.FromArgb(active ? 255 : 120, 46, 49, 64) : Color.FromArgb(active ? 255 : 140, 214, 219, 232);
            Color accentFill = active ? ThemeColors.Accent : mutedBar;
            Color accentSoft = active
                ? Color.FromArgb(dark ? 115 : 85, ThemeColors.Accent)
                : subtleLine;

            using (GraphicsPath path = RoundPath(frame, radius))
            using (SolidBrush bgBrush = new SolidBrush(bg))
            {
                g.FillPath(bgBrush, path);

                Region saved = g.Clip;
                g.SetClip(path, CombineMode.Intersect);
                DrawKind(g, frame, dark, on, active, chrome, mutedBar, subtleLine, accentFill, accentSoft);
                g.Clip = saved;

                using (Pen borderPen = new Pen(border, 1f))
                    g.DrawPath(borderPen, path);
            }
        }

        private void DrawKind(Graphics g, Rectangle r, bool dark, bool on, bool active,
            Color chrome, Color mutedBar, Color subtleLine, Color accentFill, Color accentSoft)
        {
            int pad = ThemeColors.S(4);
            switch (kind)
            {
                case MiniPreviewKind.ThemeSync:
                {
                    int w = (r.Width - pad * 3) / 2;
                    int h = r.Height - pad * 2;
                    Rectangle leftWin = new Rectangle(r.X + pad, r.Y + pad, w, h);
                    Rectangle rightWin = new Rectangle(leftWin.Right + pad, r.Y + pad, w, h);

                    Color leftBg = dark ? Color.FromArgb(30, 33, 46) : Color.FromArgb(252, 253, 255);
                    Color leftTop = on ? accentSoft : subtleLine;
                    DrawMiniWindow(g, leftWin, leftBg, leftTop, accentFill, subtleLine, true);

                    Color rightBg = on
                        ? (dark ? Color.FromArgb(30, 33, 46) : Color.FromArgb(250, 251, 255))
                        : Color.FromArgb(245, 247, 250);
                    Color rightTop = on ? accentSoft : Color.FromArgb(215, 222, 234);
                    Color rightAccent = on ? accentFill : Color.FromArgb(148, 163, 184);
                    Color rightBody = on ? subtleLine : Color.FromArgb(212, 218, 228);
                    DrawMiniWindow(g, rightWin, rightBg, rightTop, rightAccent, rightBody, on);
                    break;
                }
                case MiniPreviewKind.CaptionButtons:
                {
                    int topH = Math.Max(10, r.Height * 38 / 100);
                    Rectangle topBand = new Rectangle(r.X, r.Y, r.Width, topH);
                    using (SolidBrush br = new SolidBrush(chrome))
                        g.FillRectangle(br, topBand);

                    int dotD = Math.Max(4, ThemeColors.S(5));
                    int dotY = r.Y + (topH - dotD) / 2;
                    int dotGap = ThemeColors.S(3);
                    int dotsW = dotD * 3 + dotGap * 2;
                    int dotsX = on ? (r.X + ThemeColors.S(6)) : (r.Right - ThemeColors.S(6) - dotsW);

                    Color[] dots = on
                        ? new Color[]
                        {
                            Color.FromArgb(active ? 235 : 140, 239, 68, 68),
                            Color.FromArgb(active ? 235 : 140, 245, 158, 11),
                            Color.FromArgb(active ? 235 : 140, 34, 197, 94)
                        }
                        : new Color[] { mutedBar, mutedBar, Color.FromArgb(active ? 235 : 140, 239, 68, 68) };
                    for (int i = 0; i < 3; i++)
                    {
                        using (SolidBrush db = new SolidBrush(dots[i]))
                            g.FillEllipse(db, dotsX + i * (dotD + dotGap), dotY, dotD, dotD);
                    }

                    int addrH = Math.Max(5, ThemeColors.S(6));
                    int addrW = Math.Max(20, r.Width - dotsW - ThemeColors.S(18));
                    int addrX = on ? (dotsX + dotsW + ThemeColors.S(6)) : (r.X + ThemeColors.S(6));
                    int addrY = r.Y + (topH - addrH) / 2;
                    FillPill(g, new RectangleF(addrX, addrY, addrW, addrH), subtleLine, addrH / 2f);

                    int bodyY = topBand.Bottom + ThemeColors.S(5);
                    FillPill(g, new RectangleF(r.X + ThemeColors.S(6), bodyY, r.Width * 0.42f, ThemeColors.S(4)),
                        on ? accentSoft : mutedBar, ThemeColors.S(2));
                    FillPill(g, new RectangleF(r.X + ThemeColors.S(6), bodyY + ThemeColors.S(7), r.Width * 0.28f, ThemeColors.S(4)),
                        subtleLine, ThemeColors.S(2));
                    break;
                }
                case MiniPreviewKind.TallNavBar:
                {
                    int barH = on ? Math.Max(16, r.Height * 54 / 100) : Math.Max(10, r.Height * 33 / 100);
                    Rectangle bar = new Rectangle(r.X, r.Y, r.Width, barH);
                    using (SolidBrush br = new SolidBrush(on ? Color.FromArgb(dark ? 40 : 216, dark ? 44 : 223, dark ? 60 : 244) : chrome))
                        g.FillRectangle(br, bar);
                    using (Pen p = new Pen(on ? accentSoft : subtleLine, 1f))
                        g.DrawLine(p, bar.X, bar.Bottom, bar.Right, bar.Bottom);

                    int boxH = on ? ThemeColors.S(10) : ThemeColors.S(6);
                    int boxY = r.Y + (barH - boxH) / 2;
                    int btnD = on ? ThemeColors.S(7) : ThemeColors.S(5);
                    int btnY = r.Y + (barH - btnD) / 2;
                    using (SolidBrush ab = new SolidBrush(on ? accentFill : mutedBar))
                    {
                        g.FillEllipse(ab, r.X + ThemeColors.S(6), btnY, btnD, btnD);
                        g.FillEllipse(ab, r.X + ThemeColors.S(15), btnY, btnD, btnD);
                    }
                    int addrX = r.X + ThemeColors.S(26);
                    int addrW = Math.Max(18, r.Width - ThemeColors.S(54));
                    FillPill(g, new RectangleF(addrX, boxY, addrW, boxH), on ? accentSoft : subtleLine, ThemeColors.S(3));
                    FillPill(g, new RectangleF(addrX + addrW + ThemeColors.S(4), boxY, ThemeColors.S(18), boxH), subtleLine, ThemeColors.S(3));

                    int lineY = bar.Bottom + ThemeColors.S(5);
                    if (lineY + ThemeColors.S(4) < r.Bottom)
                        FillPill(g, new RectangleF(r.X + ThemeColors.S(6), lineY, r.Width * 0.48f, ThemeColors.S(4)), subtleLine, ThemeColors.S(2));
                    break;
                }
                case MiniPreviewKind.DetailsBottom:
                {
                    int navH = Math.Max(7, ThemeColors.S(8));
                    using (SolidBrush br = new SolidBrush(chrome))
                        g.FillRectangle(br, r.X, r.Y, r.Width, navH);

                    int navWidth = Math.Max(16, r.Width * 24 / 100);
                    using (SolidBrush sb = new SolidBrush(subtleLine))
                        g.FillRectangle(sb, r.X, r.Y + navH, navWidth, r.Height - navH);

                    if (on)
                    {
                        int botH = Math.Max(9, r.Height * 30 / 100);
                        Rectangle bot = new Rectangle(r.X, r.Bottom - botH, r.Width, botH);
                        using (SolidBrush bb = new SolidBrush(accentSoft))
                            g.FillRectangle(bb, bot);
                        using (Pen bp = new Pen(accentFill, 1f))
                            g.DrawLine(bp, bot.X, bot.Y, bot.Right, bot.Y);
                        int sq = Math.Max(4, botH - ThemeColors.S(4));
                        FillPill(g, new RectangleF(bot.X + ThemeColors.S(5), bot.Y + (botH - sq) / 2f, sq, sq), accentFill, ThemeColors.S(1.5f));
                        FillPill(g, new RectangleF(bot.X + ThemeColors.S(7) + sq, bot.Y + botH / 2f - 1.5f, r.Width * 0.45f, ThemeColors.S(3)), mutedBar, ThemeColors.S(1.5f));
                    }
                    else
                    {
                        int sideW = Math.Max(18, r.Width * 28 / 100);
                        Rectangle side = new Rectangle(r.Right - sideW, r.Y + navH, sideW, r.Height - navH);
                        using (SolidBrush sb = new SolidBrush(Color.FromArgb(dark ? 48 : 225, dark ? 52 : 230, dark ? 68 : 244)))
                            g.FillRectangle(sb, side);
                        using (Pen bp = new Pen(mutedBar, 1f))
                            g.DrawLine(bp, side.X, side.Y, side.X, side.Bottom);
                        FillPill(g, new RectangleF(side.X + ThemeColors.S(4), side.Y + ThemeColors.S(4), sideW - ThemeColors.S(8), ThemeColors.S(7)), mutedBar, ThemeColors.S(2));
                        FillPill(g, new RectangleF(side.X + ThemeColors.S(4), side.Y + ThemeColors.S(14), sideW * 0.6f, ThemeColors.S(3)), subtleLine, ThemeColors.S(1.5f));
                    }
                    break;
                }
                case MiniPreviewKind.NavGlass:
                {
                    int capH = Math.Max(6, ThemeColors.S(7));
                    int navH = Math.Max(10, ThemeColors.S(12));
                    Rectangle topArea = new Rectangle(r.X, r.Y, r.Width, capH + navH);
                    Rectangle navArea = new Rectangle(r.X, r.Y + capH, r.Width, navH);

                    Color micaG1 = dark ? Color.FromArgb(62, 74, 118) : Color.FromArgb(204, 224, 254);
                    Color micaG2 = dark ? Color.FromArgb(80, 54, 118) : Color.FromArgb(232, 214, 252);
                    using (LinearGradientBrush lg = new LinearGradientBrush(topArea, micaG1, micaG2, LinearGradientMode.Horizontal))
                        g.FillRectangle(lg, topArea);

                    if (!on)
                    {
                        using (SolidBrush br = new SolidBrush(chrome))
                            g.FillRectangle(br, navArea);
                        using (Pen div = new Pen(subtleLine, 1f))
                            g.DrawLine(div, navArea.X, navArea.Y, navArea.Right, navArea.Y);
                    }
                    else
                    {
                        using (Pen shine = new Pen(Color.FromArgb(dark ? 65 : 165, Color.White), 1f))
                        {
                            g.DrawLine(shine, topArea.X + ThemeColors.S(16), topArea.Y + 1, topArea.X + ThemeColors.S(26), topArea.Bottom - 1);
                            g.DrawLine(shine, topArea.X + ThemeColors.S(38), topArea.Y + 1, topArea.X + ThemeColors.S(52), topArea.Bottom - 1);
                        }
                    }

                    FillPill(g, new RectangleF(r.X + ThemeColors.S(7), navArea.Y + (navH - ThemeColors.S(6)) / 2f, r.Width - ThemeColors.S(26), ThemeColors.S(6)),
                        on ? Color.FromArgb(dark ? 160 : 225, dark ? 24 : 255, dark ? 26 : 255, dark ? 38 : 255) : subtleLine, ThemeColors.S(3f));
                    int itemY = topArea.Bottom + ThemeColors.S(4);
                    FillPill(g, new RectangleF(r.X + ThemeColors.S(7), itemY, r.Width * 0.35f, ThemeColors.S(4)), subtleLine, ThemeColors.S(2));
                    FillPill(g, new RectangleF(r.X + ThemeColors.S(7), itemY + ThemeColors.S(6), r.Width * 0.55f, ThemeColors.S(4)), subtleLine, ThemeColors.S(2));
                    break;
                }
                case MiniPreviewKind.StatusBar:
                {
                    int topH = Math.Max(6, ThemeColors.S(7));
                    using (SolidBrush br = new SolidBrush(chrome))
                        g.FillRectangle(br, r.X, r.Y, r.Width, topH);

                    FillPill(g, new RectangleF(r.X + ThemeColors.S(6), r.Y + topH + ThemeColors.S(4), r.Width * 0.48f, ThemeColors.S(3.5f)), subtleLine, ThemeColors.S(1.5f));
                    FillPill(g, new RectangleF(r.X + ThemeColors.S(6), r.Y + topH + ThemeColors.S(10), r.Width * 0.34f, ThemeColors.S(3.5f)), subtleLine, ThemeColors.S(1.5f));

                    int footerH = Math.Max(8, ThemeColors.S(10));
                    if (on)
                    {
                        Rectangle foot = new Rectangle(r.X, r.Bottom - footerH, r.Width, footerH);
                        using (SolidBrush fb = new SolidBrush(accentSoft))
                            g.FillRectangle(fb, foot);
                        using (Pen fp = new Pen(accentFill, 1f))
                            g.DrawLine(fp, foot.X, foot.Y, foot.Right, foot.Y);
                        FillPill(g, new RectangleF(foot.X + ThemeColors.S(5), foot.Y + (footerH - ThemeColors.S(3)) / 2f, r.Width * 0.42f, ThemeColors.S(3)), accentFill, ThemeColors.S(1.5f));
                        FillPill(g, new RectangleF(foot.Right - ThemeColors.S(14), foot.Y + (footerH - ThemeColors.S(3)) / 2f, ThemeColors.S(8), ThemeColors.S(3)), mutedBar, ThemeColors.S(1.5f));
                    }
                    break;
                }
                case MiniPreviewKind.HideTitleText:
                {
                    int capH = Math.Max(12, r.Height * 44 / 100);
                    using (SolidBrush br = new SolidBrush(chrome))
                        g.FillRectangle(br, r.X, r.Y, r.Width, capH);

                    int iconS = Math.Max(6, ThemeColors.S(7));
                    int iconX = r.X + ThemeColors.S(6);
                    int iconY = r.Y + (capH - iconS) / 2;
                    FillPill(g, new RectangleF(iconX, iconY, iconS, iconS), Color.FromArgb(245, 185, 66), ThemeColors.S(1.5f));

                    if (!on)
                    {
                        FillPill(g, new RectangleF(iconX + iconS + ThemeColors.S(4), r.Y + (capH - ThemeColors.S(4)) / 2f, r.Width * 0.40f, ThemeColors.S(4)),
                            active ? ThemeColors.CText : mutedBar, ThemeColors.S(2));
                    }
                    else
                    {
                        using (Pen p = new Pen(Color.FromArgb(95, mutedBar), 1f))
                        {
                            p.DashStyle = DashStyle.Dot;
                            float midY = r.Y + capH / 2f;
                            g.DrawLine(p, iconX + iconS + ThemeColors.S(4), midY, iconX + iconS + r.Width * 0.36f, midY);
                        }
                    }

                    FillPill(g, new RectangleF(r.X + ThemeColors.S(6), r.Y + capH + ThemeColors.S(5), r.Width * 0.50f, ThemeColors.S(4)), subtleLine, ThemeColors.S(2));
                    break;
                }
                case MiniPreviewKind.HideTitleIcon:
                {
                    int capH = Math.Max(12, r.Height * 44 / 100);
                    using (SolidBrush br = new SolidBrush(chrome))
                        g.FillRectangle(br, r.X, r.Y, r.Width, capH);

                    int iconS = Math.Max(6, ThemeColors.S(7));
                    int iconX = r.X + ThemeColors.S(6);
                    int iconY = r.Y + (capH - iconS) / 2;
                    int textX = iconX;
                    if (!on)
                    {
                        FillPill(g, new RectangleF(iconX, iconY, iconS, iconS), Color.FromArgb(245, 185, 66), ThemeColors.S(1.5f));
                        textX = iconX + iconS + ThemeColors.S(4);
                    }
                    FillPill(g, new RectangleF(textX, r.Y + (capH - ThemeColors.S(4)) / 2f, r.Width * 0.40f, ThemeColors.S(4)),
                        mutedBar, ThemeColors.S(2));

                    FillPill(g, new RectangleF(r.X + ThemeColors.S(6), r.Y + capH + ThemeColors.S(5), r.Width * 0.50f, ThemeColors.S(4)), subtleLine, ThemeColors.S(2));
                    break;
                }
            }
        }

        private static void DrawMiniWindow(Graphics g, Rectangle win, Color bg, Color topBand, Color dot, Color lines, bool themed)
        {
            float rad = ThemeColors.S(3.5f);
            using (GraphicsPath p = RoundPath(win, rad))
            using (SolidBrush b = new SolidBrush(bg))
            {
                g.FillPath(b, p);
                Region old = g.Clip;
                g.SetClip(p, CombineMode.Intersect);
                int th = Math.Max(5, ThemeColors.S(6));
                using (SolidBrush tb = new SolidBrush(topBand))
                    g.FillRectangle(tb, win.X, win.Y, win.Width, th);
                FillPill(g, new RectangleF(win.X + ThemeColors.S(4), win.Y + th + ThemeColors.S(4), win.Width * 0.58f, ThemeColors.S(3)), dot, ThemeColors.S(1.5f));
                FillPill(g, new RectangleF(win.X + ThemeColors.S(4), win.Y + th + ThemeColors.S(10), win.Width * 0.72f, ThemeColors.S(3)), lines, ThemeColors.S(1.5f));
                g.Clip = old;
                using (Pen bp = new Pen(themed ? Color.FromArgb(120, dot) : Color.FromArgb(180, 190, 206), 1f))
                    g.DrawPath(bp, p);
            }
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
