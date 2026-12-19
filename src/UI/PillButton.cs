using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    public class PillButton : Control
    {
        private bool hover;

        public bool Primary { get; set; }
        public bool IconOnly { get; set; }
        public bool TextOnly { get; set; }
        public bool TabStyle { get; set; }
        public bool TabActive { get; set; }
        public bool KeepAccentOnHover { get; set; }
        public bool EmphasizedBorder { get; set; }
        public int BackgroundInset { get; set; }
        public int CornerRadius { get; set; }
        public float IconSize { get; set; }
        public string IconGlyph { get; set; }
        public Color IconColor { get; set; }
        public Image IconImage { get; set; }

        public PillButton(string text, bool primary, int widthPx)
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.Selectable |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);

            BackColor = Color.Transparent;
            Text = text;
            Primary = primary;
            IconSize = 11f;
            Size = new Size(ThemeColors.S(widthPx), ThemeColors.S(34));
            Cursor = Cursors.Hand;
            Font = ThemeColors.F("Segoe UI Semibold", 9.25f);
            TabStop = true;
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

        protected override void OnEnabledChanged(EventArgs e)
        {
            base.OnEnabledChanged(e);
            Invalidate();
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

        protected override void OnKeyDown(KeyEventArgs e)
        {
            if ((e.KeyCode == Keys.Space || e.KeyCode == Keys.Return) && Enabled)
            {
                OnClick(EventArgs.Empty);
                e.Handled = true;
            }
            base.OnKeyDown(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
            g.InterpolationMode = InterpolationMode.HighQualityBicubic;

            Rectangle rect = new Rectangle(0, 0, Width - 1, Height - 1);
            Color bg, fg, border;

            if (Primary)
            {
                if (Enabled)
                {
                    bg = !hover || KeepAccentOnHover ? ThemeColors.Accent : (!ThemeColors.Dark ? ThemeColors.CIndigo : ThemeColors.CPinkDark);
                    fg = Color.White;
                    border = bg;
                }
                else
                {
                    bg = ThemeColors.CTrack;
                    fg = ThemeColors.CSub;
                    border = ThemeColors.CTrack;
                }
            }
            else if (TabStyle)
            {
                bool lit = Enabled && (hover || TabActive);
                bg = !lit ? Color.Transparent : ThemeColors.Tint(ThemeColors.CText, !ThemeColors.Dark ? 10 : 18);
                border = Color.Transparent;
                fg = !Enabled ? ThemeColors.Tint(ThemeColors.CSub, 120) : (lit ? ThemeColors.CText : ThemeColors.CSub);
            }
            else if (TextOnly)
            {
                bg = (!hover || !Enabled) ? Color.Transparent : ThemeColors.Tint(ThemeColors.CText, 16);
                border = Color.Transparent;
                fg = !Enabled ? ThemeColors.Tint(ThemeColors.CSub, 120) : (!hover ? ThemeColors.CSub : ThemeColors.CText);
            }
            else
            {
                bg = (!hover || !Enabled)
                    ? (EmphasizedBorder && Enabled ? ThemeColors.Tint(ThemeColors.Accent, ThemeColors.Dark ? 20 : 12) : ThemeColors.Tint(ThemeColors.CText, 6))
                    : ThemeColors.Tint(ThemeColors.CText, 18);
                border = !Enabled ? ThemeColors.CBorder
                    : (hover ? ThemeColors.Tint(ThemeColors.Accent, 165)
                             : (EmphasizedBorder ? ThemeColors.Tint(ThemeColors.Accent, 130) : ThemeColors.Tint(ThemeColors.CText, !ThemeColors.Dark ? 50 : 60)));
                fg = !Enabled ? ThemeColors.CSub : ThemeColors.CText;
            }

            int inset = Math.Max(0, ThemeColors.S(BackgroundInset));
            Rectangle background = Rectangle.Inflate(rect, -inset, -inset);
            int defaultRad = !IconOnly ? Math.Min(ThemeColors.S(10), Math.Min(background.Width, background.Height) / 2) : (background.Height / 2);
            int radius = CornerRadius > 0 ? Math.Min(ThemeColors.S(CornerRadius), Math.Min(background.Width, background.Height) / 2) : defaultRad;
            using (GraphicsPath path = ThemeColors.RoundRect(background, radius))
            {
                if (bg.A > 0)
                {
                    using (SolidBrush brush = new SolidBrush(bg))
                    {
                        g.FillPath(brush, path);
                    }
                }
                if (border.A > 0)
                {
                    using (Pen pen = new Pen(border))
                    {
                        g.DrawPath(pen, path);
                    }
                }
            }

            if (Focused && Enabled)
            {
                Rectangle focusRect = Rectangle.Inflate(background, -1, -1);
                using (GraphicsPath focusPath = ThemeColors.RoundRect(focusRect, Math.Max(2, radius - 1)))
                using (Pen focusPen = new Pen(ThemeColors.Tint(Primary ? Color.White : ThemeColors.Accent, Primary ? 200 : 185), 1.4f))
                {
                    g.DrawPath(focusPen, focusPath);
                }
            }

            Color glyphFg = IconColor.IsEmpty ? fg : ThemeColors.Dim(IconColor, Enabled);

            if (IconOnly)
            {
                if (IconImage != null)
                {
                    int imgSize = Math.Min(Math.Max(ThemeColors.S(12), Width - ThemeColors.S(10)), Height - ThemeColors.S(10));
                    int ix = (Width - imgSize) / 2;
                    int iy = (Height - imgSize) / 2;
                    g.DrawImage(IconImage, ix, iy, imgSize, imgSize);
                }
                else
                {
                    Font font = ThemeColors.IconFont(IconSize);
                    TextRenderer.DrawText(g, Text, font, new Rectangle(0, 0, Width, Height), glyphFg,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                }
            }
            else if (IconGlyph != null)
            {
                int textW = TextRenderer.MeasureText(Text, Font, new Size(int.MaxValue, Height), TextFormatFlags.NoPadding).Width;
                int iconGap = TabStyle ? ThemeColors.S(18) : ThemeColors.S(20);
                int startX = TabStyle ? ThemeColors.S(10) : Math.Max(ThemeColors.S(8), (Width - (iconGap + textW)) / 2);
                Font iconF = ThemeColors.IconFont(IconSize <= 0f ? 10f : Math.Min(IconSize, 10.5f));
                TextRenderer.DrawText(g, IconGlyph, iconF, new Rectangle(startX, 0, ThemeColors.S(16), Height), glyphFg,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                TextRenderer.DrawText(g, Text, Font, new Rectangle(startX + iconGap, 0, Math.Max(1, Width - startX - iconGap - ThemeColors.S(6)), Height), fg,
                    TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix | TextFormatFlags.EndEllipsis);
            }
            else
            {
                TextRenderer.DrawText(g, Text, Font, rect, fg,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
            }
        }
    }
}
