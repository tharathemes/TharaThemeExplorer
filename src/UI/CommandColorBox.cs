using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    public sealed class CommandColorBox : Control
    {
        private int colorValue = -1;
        public event EventHandler ColorPickRequested;
        public int ColorValue
        {
            get { return colorValue; }
            set { if (colorValue != value) { colorValue = value; Invalidate(); } }
        }

        public CommandColorBox()
        {
            SetStyle(ControlStyles.UserPaint | ControlStyles.ResizeRedraw | ControlStyles.Selectable |
                     ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);
            Size = new Size(ThemeColors.S(23), ThemeColors.S(23));
            Cursor = Cursors.Hand;
            TabStop = true;
            AccessibleName = "Navigation command icon color";
        }

        protected override void OnEnabledChanged(EventArgs e) { base.OnEnabledChanged(e); Invalidate(); }
        private void RequestColor()
        {
            EventHandler handler = ColorPickRequested;
            if (Enabled && handler != null) handler(this, EventArgs.Empty);
        }
        protected override void OnMouseClick(MouseEventArgs e)
        {
            base.OnMouseClick(e);
            if (e.Button == MouseButtons.Left) RequestColor();
        }
        protected override void OnKeyDown(KeyEventArgs e)
        {
            if (Enabled && (e.KeyCode == Keys.Enter || e.KeyCode == Keys.Space)) { RequestColor(); e.Handled = true; }
            base.OnKeyDown(e);
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            Rectangle rect = new Rectangle(1, 1, Width - 3, Height - 3);
            Color swatch = colorValue < 0 ? ThemeColors.CSub : ColorTranslator.FromWin32(colorValue);
            using (GraphicsPath shape = ThemeColors.RoundRect(rect, ThemeColors.S(4)))
            {
                using (SolidBrush brush = new SolidBrush(ThemeColors.Dim(swatch, Enabled))) e.Graphics.FillPath(brush, shape);
                using (Pen border = new Pen(ThemeColors.CBorder)) e.Graphics.DrawPath(border, shape);
            }
            if (colorValue < 0)
            {
                Color text = (swatch.R * 299 + swatch.G * 587 + swatch.B * 114) >= 128000 ? Color.Black : Color.White;
                TextRenderer.DrawText(e.Graphics, "A", ThemeColors.F("Segoe UI Semibold", 8f), rect, text,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding);
            }
        }
    }
}
