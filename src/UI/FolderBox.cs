using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    public class FolderBox : Control
    {
        private readonly string[] names = new string[] { "Desktop", "Downloads", "Documents", "Pictures", "Music", "Videos" };
        private readonly int[] glyphs = new int[] { 0xE770, 0xE896, 0xE8A5, 0xE8B9, 0xE8D6, 0xE714 };

        public FolderBox()
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);
            BackColor = ThemeColors.CCard;
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;

            g.Clear(ThemeColors.CCard);
            Rectangle rect = new Rectangle(0, 0, Width - 1, Height - 1);
            using (GraphicsPath path = ThemeColors.RoundRect(rect, ThemeColors.S(10)))
            {
                using (SolidBrush brush = new SolidBrush(ThemeColors.Dim(ThemeColors.CTile, Enabled)))
                {
                    g.FillPath(brush, path);
                }
                using (Pen pen = new Pen(ThemeColors.Dim(ThemeColors.CTileBorder, Enabled)))
                {
                    g.DrawPath(pen, path);
                }
            }

            Font headerFont = ThemeColors.F("Segoe UI Semibold", 7.5f);
            TextRenderer.DrawText(g, "INCLUDED VIRTUAL SHELL FOLDERS", headerFont,
                new Point(ThemeColors.S(14), ThemeColors.S(10)), ThemeColors.CSub, TextFormatFlags.NoPadding);

            int padX = ThemeColors.S(12);
            int gapX = ThemeColors.S(8);
            int gapY = ThemeColors.S(6);
            int chipW = Math.Max(ThemeColors.S(60), (Width - padX * 2 - gapX * 2) / 3);
            int chipH = ThemeColors.S(25);
            Font itemFont = ThemeColors.F("Segoe UI Semibold", 8.25f);
            Font iconFont = ThemeColors.IconFont(8.5f);

            for (int i = 0; i < names.Length; i++)
            {
                int col = i % 3;
                int row = i / 3;
                int x = padX + col * (chipW + gapX);
                int y = ThemeColors.S(32) + row * (chipH + gapY);
                Rectangle chip = new Rectangle(x, y, col == 2 ? (Width - padX - x) : chipW, chipH);

                using (GraphicsPath chipPath = ThemeColors.RoundRect(chip, ThemeColors.S(7)))
                {
                    using (SolidBrush cb = new SolidBrush(ThemeColors.Dim(ThemeColors.CCard, Enabled))) g.FillPath(cb, chipPath);
                    using (Pen cp = new Pen(ThemeColors.Dim(ThemeColors.CTileBorder, Enabled))) g.DrawPath(cp, chipPath);
                }

                Rectangle iconRect = new Rectangle(chip.X + ThemeColors.S(7), chip.Y, ThemeColors.S(16), chip.Height);
                TextRenderer.DrawText(g, ThemeColors.Glyph(glyphs[i]), iconFont, iconRect, ThemeColors.Dim(ThemeColors.Accent, Enabled),
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);

                Rectangle textRect = new Rectangle(iconRect.Right + ThemeColors.S(4), chip.Y, Math.Max(1, chip.Right - iconRect.Right - ThemeColors.S(8)), chip.Height);
                TextRenderer.DrawText(g, names[i], itemFont, textRect, ThemeColors.Dim(ThemeColors.CText, Enabled),
                    TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
            }
        }
    }
}
