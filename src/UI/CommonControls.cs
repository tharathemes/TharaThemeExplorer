using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.IO;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    public class StatusDot : Control
    {
        private Color dotColor = ThemeColors.CBlue;

        public Color DotColor
        {
            get { return dotColor; }
            set
            {
                if (dotColor != value)
                {
                    dotColor = value;
                    Invalidate();
                }
            }
        }

        public StatusDot()
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);
            BackColor = Color.Transparent;
            Size = new Size(ThemeColors.S(14), ThemeColors.S(14));
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;

            using (SolidBrush glowBrush = new SolidBrush(ThemeColors.Tint(dotColor, 70)))
            {
                g.FillEllipse(glowBrush, 0, 0, Width - 1, Height - 1);
            }
            int pad = ThemeColors.S(3);
            using (SolidBrush centerBrush = new SolidBrush(dotColor))
            {
                g.FillEllipse(centerBrush, pad, pad, Width - pad * 2 - 1, Height - pad * 2 - 1);
            }
        }
    }

    public class LinkChip : Control
    {
        private readonly string url;
        private bool hover;
        private readonly Font font = ThemeColors.F("Segoe UI Semibold", 8f);

        public LinkChip(string text, string url)
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);
            BackColor = Color.Transparent;
            Text = text;
            this.url = url;
            Cursor = Cursors.Hand;
            int textW = TextRenderer.MeasureText(text, font).Width;
            Size = new Size(textW + ThemeColors.S(38), ThemeColors.S(24));
        }

        protected override void OnMouseEnter(EventArgs e)
        {
            hover = true;
            Invalidate();
            base.OnMouseEnter(e);
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            hover = false;
            Invalidate();
            base.OnMouseLeave(e);
        }

        protected override void OnClick(EventArgs e)
        {
            base.OnClick(e);
            try
            {
                Process.Start(new ProcessStartInfo(url) { UseShellExecute = true });
            }
            catch { }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;

            Rectangle rect = new Rectangle(0, 0, Width - 1, Height - 1);
            using (GraphicsPath path = ThemeColors.RoundRect(rect, rect.Height / 2))
            {
                using (SolidBrush bg = new SolidBrush(ThemeColors.Tint(ThemeColors.CText, !hover ? 10 : 22)))
                {
                    g.FillPath(bg, path);
                }
                using (Pen pen = new Pen(!hover ? ThemeColors.Tint(ThemeColors.CText, 46) : ThemeColors.Tint(ThemeColors.Accent, 160)))
                {
                    g.DrawPath(pen, path);
                }
            }

            Font iconFont = ThemeColors.IconFont(8f);
            TextRenderer.DrawText(g, ThemeColors.Glyph(59559), iconFont, new Point(ThemeColors.S(10), (Height - ThemeColors.S(13)) / 2), ThemeColors.Accent, TextFormatFlags.NoPadding);
            TextRenderer.DrawText(g, Text, font, new Point(ThemeColors.S(27), (Height - ThemeColors.S(14)) / 2), ThemeColors.CText, TextFormatFlags.NoPadding);
        }
    }

    public class StatusBadge : Control
    {
        public Color BadgeColor { get; set; }
        public string GlyphText { get; set; }
        public bool Neutral { get; set; }

        private readonly Font smallFont = ThemeColors.F("Segoe UI Semibold", 8f);

        public StatusBadge(string text, Color color, string glyphText = null)
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);
            BackColor = Color.Transparent;
            Text = text;
            BadgeColor = color;
            GlyphText = glyphText;
            int textW = TextRenderer.MeasureText(text, smallFont).Width;
            int extraW = glyphText != null ? 38 : 32;
            Size = new Size(textW + ThemeColors.S(extraW), ThemeColors.S(26));
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;

            Rectangle rect = new Rectangle(0, 0, Width - 1, Height - 1);
            using (GraphicsPath path = ThemeColors.RoundRect(rect, rect.Height / 2))
            {
                Color bg = !Neutral ? ThemeColors.Tint(BadgeColor, !ThemeColors.Dark ? 22 : 28) : ThemeColors.Tint(ThemeColors.CText, !ThemeColors.Dark ? 8 : 12);
                Color border = !Neutral ? ThemeColors.Tint(BadgeColor, 110) : ThemeColors.Tint(ThemeColors.CText, 40);

                using (SolidBrush brush = new SolidBrush(bg))
                {
                    g.FillPath(brush, path);
                }
                using (Pen pen = new Pen(border))
                {
                    g.DrawPath(pen, path);
                }
            }

            int curX = ThemeColors.S(11);
            if (GlyphText != null)
            {
                Font iconF = ThemeColors.IconFont(9f);
                TextRenderer.DrawText(g, GlyphText, iconF, new Point(curX, (Height - ThemeColors.S(14)) / 2), BadgeColor, TextFormatFlags.NoPadding);
                curX += ThemeColors.S(18);
            }
            else
            {
                using (SolidBrush dotBrush = new SolidBrush(BadgeColor))
                {
                    g.FillEllipse(dotBrush, curX, (Height - ThemeColors.S(7)) / 2, ThemeColors.S(7), ThemeColors.S(7));
                }
                curX += ThemeColors.S(15);
            }

            Color textC = !Neutral ? BadgeColor : ThemeColors.CText;
            TextRenderer.DrawText(g, Text, smallFont, new Point(curX, (Height - ThemeColors.S(14)) / 2), textC, TextFormatFlags.NoPadding);
        }
    }

    internal sealed class FluentMenuColorTable : ProfessionalColorTable
    {
        public override Color ToolStripDropDownBackground { get { return ThemeColors.CCard; } }
        public override Color MenuBorder { get { return ThemeColors.CBorder; } }
        public override Color MenuItemBorder { get { return Color.Transparent; } }
        public override Color MenuItemSelected { get { return ThemeColors.Tint(ThemeColors.Accent, ThemeColors.Dark ? 36 : 24); } }
        public override Color ImageMarginGradientBegin { get { return ThemeColors.CCard; } }
        public override Color ImageMarginGradientMiddle { get { return ThemeColors.CCard; } }
        public override Color ImageMarginGradientEnd { get { return ThemeColors.CCard; } }
        public override Color SeparatorDark { get { return ThemeColors.CBorder; } }
        public override Color SeparatorLight { get { return ThemeColors.CBorder; } }
    }

    public sealed class FluentMenuRenderer : ToolStripProfessionalRenderer
    {
        public FluentMenuRenderer() : base(new FluentMenuColorTable()) { RoundedEdges = true; }

        protected override void OnRenderToolStripBackground(ToolStripRenderEventArgs e)
        {
            e.Graphics.Clear(ThemeColors.CCard);
        }

        protected override void OnRenderToolStripBorder(ToolStripRenderEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            Rectangle r = new Rectangle(0, 0, e.ToolStrip.Width - 1, e.ToolStrip.Height - 1);
            using (Pen p = new Pen(ThemeColors.CBorder)) g.DrawRectangle(p, r);
        }

        protected override void OnRenderImageMargin(ToolStripRenderEventArgs e)
        {
            using (SolidBrush b = new SolidBrush(ThemeColors.CCard)) e.Graphics.FillRectangle(b, e.AffectedBounds);
        }

        private static int SafeItemLeftPad(ToolStripItem item)
        {
            int itemLeft = item != null ? item.Bounds.Left : 0;
            return Math.Max(0, ThemeColors.S(5) - itemLeft);
        }

        private static int SafeItemRightLimit(ToolStrip strip, ToolStripItem item)
        {
            int itemLeft = item != null ? item.Bounds.Left : 0;
            int stripRight = strip != null ? strip.Width - itemLeft : (item != null ? item.Width : 0);
            int rightByItem = item != null ? item.Width : stripRight;
            return Math.Min(rightByItem, stripRight - ThemeColors.S(5));
        }

        protected override void OnRenderItemImage(ToolStripItemImageRenderEventArgs e)
        {
            if (e.Item == null) return;
            int rx = SafeItemLeftPad(e.Item);
            int glyphCode = e.Item.Tag is int ? (int)e.Item.Tag : 0;
            if (glyphCode > 0)
            {
                Rectangle iconRect = new Rectangle(rx + ThemeColors.S(7), 0, ThemeColors.S(18), e.Item.Height);
                Color fg = !e.Item.Enabled ? ThemeColors.CSub : (e.Item.Selected ? ThemeColors.CText : ThemeColors.Accent);
                TextRenderer.DrawText(e.Graphics, ThemeColors.Glyph(glyphCode), ThemeColors.IconFont(9.5f), iconRect, fg,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                return;
            }
            if (e.Image != null)
            {
                e.Graphics.InterpolationMode = InterpolationMode.HighQualityBicubic;
                int sz = ThemeColors.S(16);
                Rectangle dest = new Rectangle(rx + ThemeColors.S(8), (e.Item.Height - sz) / 2, sz, sz);
                e.Graphics.DrawImage(e.Image, dest);
            }
        }

        protected override void OnRenderMenuItemBackground(ToolStripItemRenderEventArgs e)
        {
            if (e.Item == null || !e.Item.Selected || !e.Item.Enabled) return;
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            int rx = SafeItemLeftPad(e.Item);
            int rightLimit = SafeItemRightLimit(e.ToolStrip, e.Item);
            int rw = Math.Max(4, rightLimit - rx);
            Rectangle r = new Rectangle(rx, ThemeColors.S(1), rw, Math.Max(4, e.Item.Height - ThemeColors.S(2)));
            using (GraphicsPath path = ThemeColors.RoundRect(r, ThemeColors.S(6)))
            {
                using (SolidBrush bg = new SolidBrush(ThemeColors.Tint(ThemeColors.Accent, ThemeColors.Dark ? 34 : 24)))
                    g.FillPath(bg, path);
                using (Pen pen = new Pen(ThemeColors.Tint(ThemeColors.Accent, ThemeColors.Dark ? 110 : 85)))
                    g.DrawPath(pen, path);
            }
        }

        protected override void OnRenderItemText(ToolStripItemTextRenderEventArgs e)
        {
            e.Graphics.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
            Color fg = !e.Item.Enabled ? ThemeColors.CSub : ThemeColors.CText;
            int rx = SafeItemLeftPad(e.Item);
            int rightLimit = SafeItemRightLimit(e.ToolStrip, e.Item) - ThemeColors.S(8);
            ToolStripDropDownMenu drop = e.ToolStrip as ToolStripDropDownMenu;
            int tx = (drop != null && drop.ShowImageMargin) ? Math.Max(e.TextRectangle.X, rx + ThemeColors.S(29)) : Math.Max(e.TextRectangle.X, rx + ThemeColors.S(8));
            int tw = Math.Max(1, rightLimit - tx);
            Rectangle tr = new Rectangle(tx, 0, tw, e.Item.Height);
            TextRenderer.DrawText(e.Graphics, e.Text, e.TextFont, tr, fg,
                TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.NoPadding);
        }

        protected override void OnRenderSeparator(ToolStripSeparatorRenderEventArgs e)
        {
            int y = e.Item.Height / 2;
            using (Pen p = new Pen(ThemeColors.CBorder))
                e.Graphics.DrawLine(p, ThemeColors.S(10), y, e.Item.Width - ThemeColors.S(10), y);
        }
    }

    public static class FluentMenus
    {
        private static readonly FluentMenuRenderer renderer = new FluentMenuRenderer();
        private static readonly Dictionary<string, Image> iconCache = new Dictionary<string, Image>(StringComparer.OrdinalIgnoreCase);

        public static ContextMenuStrip Create()
        {
            ContextMenuStrip menu = new ContextMenuStrip
            {
                Renderer = renderer,
                Font = ThemeColors.F("Segoe UI", 9.25f),
                ShowImageMargin = false,
                Padding = new Padding(ThemeColors.S(1), ThemeColors.S(4), ThemeColors.S(1), ThemeColors.S(4))
            };
            return menu;
        }

        public static void AddItem(ContextMenuStrip menu, string text, int glyphCode, EventHandler onClick)
        {
            ToolStripMenuItem item = new ToolStripMenuItem(text, null, onClick);
            item.Padding = new Padding(ThemeColors.S(10), ThemeColors.S(6), ThemeColors.S(18), ThemeColors.S(6));
            if (glyphCode > 0)
            {
                item.Tag = glyphCode;
                item.Image = RenderGlyphImage(glyphCode);
                item.ImageScaling = ToolStripItemImageScaling.None;
                menu.ShowImageMargin = true;
            }
            menu.Items.Add(item);
        }

        private static Image RenderGlyphImage(int code)
        {
            string key = "glyph_v2|" + code + "|" + (ThemeColors.Dark ? "d" : "l");
            Image cached;
            if (iconCache.TryGetValue(key, out cached)) return cached;
            int sz = ThemeColors.S(16);
            Bitmap bmp = new Bitmap(sz, sz);
            using (Graphics g = Graphics.FromImage(bmp))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias;
                g.TextRenderingHint = TextRenderingHint.AntiAlias;
                using (SolidBrush b = new SolidBrush(ThemeColors.Accent))
                using (StringFormat sf = new StringFormat { Alignment = StringAlignment.Center, LineAlignment = StringAlignment.Center })
                {
                    g.DrawString(ThemeColors.Glyph(code), ThemeColors.IconFont(8.5f), b,
                        new RectangleF(0f, 0f, sz, sz), sf);
                }
            }
            iconCache[key] = bmp;
            return bmp;
        }

        public static void ConfigureToolTip(ToolTip tip)
        {
            if (tip == null) return;
            tip.OwnerDraw = true;
            Font tipFont = ThemeColors.F("Segoe UI", 8.5f);
            tip.Popup += delegate(object s, PopupEventArgs e)
            {
                string txt = tip.GetToolTip(e.AssociatedControl);
                if (string.IsNullOrEmpty(txt)) return;
                Size measured = TextRenderer.MeasureText(txt, tipFont, new Size(ThemeColors.S(340), 1000),
                    TextFormatFlags.WordBreak | TextFormatFlags.NoPadding);
                e.ToolTipSize = new Size(measured.Width + ThemeColors.S(16), measured.Height + ThemeColors.S(10));
            };
            tip.Draw += delegate(object s, DrawToolTipEventArgs e)
            {
                e.Graphics.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
                using (SolidBrush bg = new SolidBrush(ThemeColors.CCard))
                    e.Graphics.FillRectangle(bg, e.Bounds);
                using (Pen border = new Pen(ThemeColors.CBorder))
                    e.Graphics.DrawRectangle(border, e.Bounds.X, e.Bounds.Y, e.Bounds.Width - 1, e.Bounds.Height - 1);
                Rectangle textRect = Rectangle.Inflate(e.Bounds, -ThemeColors.S(8), -ThemeColors.S(5));
                TextRenderer.DrawText(e.Graphics, e.ToolTipText, tipFont, textRect, ThemeColors.CText,
                    TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.WordBreak | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
            };
        }

        public static void RefreshMenuTheme(ContextMenuStrip menu)
        {
            if (menu == null || menu.IsDisposed) return;
            menu.Renderer = renderer;
            menu.BackColor = ThemeColors.CCard;
            menu.ForeColor = ThemeColors.CText;
            foreach (ToolStripItem item in menu.Items)
            {
                if (item.Tag is int)
                {
                    item.Image = RenderGlyphImage((int)item.Tag);
                }
            }
            menu.Invalidate();
        }

        public static Image LoadIconThumbnail(string path)
        {
            if (string.IsNullOrEmpty(path)) return null;
            string clean = path.Trim();
            int comma = clean.LastIndexOf(',');
            string filePath = clean;
            if (comma > 0)
            {
                string maybeNum = clean.Substring(comma + 1).Trim();
                int idx;
                if (int.TryParse(maybeNum, out idx)) filePath = clean.Substring(0, comma).Trim();
            }
            Image cached;
            if (iconCache.TryGetValue(filePath, out cached)) return cached;
            try
            {
                if (!File.Exists(filePath)) return null;
                int sz = ThemeColors.S(16);
                using (Icon ico = new Icon(filePath, new Size(sz, sz)))
                {
                    Bitmap bmp = new Bitmap(sz, sz);
                    using (Graphics g = Graphics.FromImage(bmp))
                    {
                        g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                        g.DrawIcon(ico, new Rectangle(0, 0, sz, sz));
                    }
                    iconCache[filePath] = bmp;
                    return bmp;
                }
            }
            catch { return null; }
        }
    }
}
