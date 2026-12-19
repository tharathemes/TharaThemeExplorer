using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    internal sealed class UnavailableTabOverlay : Control
    {
        private Bitmap snapshot;
        private string title;
        private string explanation;

        public UnavailableTabOverlay()
        {
            SetStyle(ControlStyles.UserPaint | ControlStyles.ResizeRedraw |
                     ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);
            AccessibleRole = AccessibleRole.StaticText;
            TabStop = false;
            Visible = false;
        }

        public void ShowFor(Control page, string selectedWindows, string currentWindows)
        {
            Bounds = page.Bounds;
            title = selectedWindows + " settings are unavailable";
            explanation = "This PC is running " + currentWindows + ". Select the " + currentWindows +
                          " tab to change its Explorer settings.";
            AccessibleName = title + ". " + explanation;
            CapturePage(page);
            Visible = true;
            BringToFront();
            Invalidate();
        }

        public void CapturePage(Control page)
        {
            Bitmap next = null;
            try
            {
                if (page.Width > 0 && page.Height > 0)
                {
                    next = new Bitmap(page.Width, page.Height);
                    page.DrawToBitmap(next, new Rectangle(0, 0, next.Width, next.Height));
                }
            }
            catch
            {
                if (next != null) next.Dispose();
                next = null;
            }
            if (snapshot != null) snapshot.Dispose();
            snapshot = next;
            Invalidate();
        }

        public void HideOverlay()
        {
            Visible = false;
            if (snapshot != null) { snapshot.Dispose(); snapshot = null; }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            if (snapshot != null) g.DrawImageUnscaled(snapshot, 0, 0);
            else ThemeColors.FillBodyBackground(g, ClientSize.Width, 0, ClientRectangle);

            Color shadeColor = ThemeColors.Dark ? Color.FromArgb(165, 0, 0, 0) : Color.FromArgb(125, 228, 231, 244);
            using (SolidBrush shade = new SolidBrush(shadeColor))
                g.FillRectangle(shade, ClientRectangle);

            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;
            int width = Math.Min(ThemeColors.S(520), Math.Max(ThemeColors.S(180), Width - ThemeColors.S(48)));
            int height = ThemeColors.S(142);
            Rectangle card = new Rectangle((Width - width) / 2, (Height - height) / 2, width, height);
            using (GraphicsPath path = ThemeColors.RoundRect(card, ThemeColors.S(14)))
            {
                using (SolidBrush background = new SolidBrush(ThemeColors.Tint(ThemeColors.CCard, 248))) g.FillPath(background, path);
                using (Pen border = new Pen(ThemeColors.CCardBorder)) g.DrawPath(border, path);
            }

            Rectangle titleRect = new Rectangle(card.X + ThemeColors.S(20), card.Y + ThemeColors.S(23),
                card.Width - ThemeColors.S(40), ThemeColors.S(28));
            Rectangle messageRect = new Rectangle(card.X + ThemeColors.S(28), card.Y + ThemeColors.S(59),
                card.Width - ThemeColors.S(56), ThemeColors.S(58));
            TextRenderer.DrawText(g, title, ThemeColors.F("Segoe UI Semibold", 12f), titleRect, ThemeColors.CText,
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.SingleLine | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPrefix);
            TextRenderer.DrawText(g, explanation, ThemeColors.F("Segoe UI", 9.5f), messageRect, ThemeColors.CSub,
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix);
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing && snapshot != null) { snapshot.Dispose(); snapshot = null; }
            base.Dispose(disposing);
        }
    }
}
