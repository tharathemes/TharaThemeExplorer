using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    public class HeaderPanel : Panel
    {
        public Image Logo { get; set; }

        public HeaderPanel()
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.InterpolationMode = InterpolationMode.HighQualityBicubic;

            ThemeColors.FillSoftGradient(g, new Rectangle(0, 0, Width, Height), ThemeColors.CHead, 8f);

            int logoSize = ThemeColors.S(54);
            Rectangle logoRect = new Rectangle(ThemeColors.S(24), (Height - logoSize) / 2, logoSize, logoSize);
            Rectangle borderRect = Rectangle.Inflate(logoRect, ThemeColors.S(3), ThemeColors.S(3));

            using (GraphicsPath path = ThemeColors.RoundRect(borderRect, ThemeColors.S(16)))
            {
                using (LinearGradientBrush brush = new LinearGradientBrush(borderRect, ThemeColors.CPink, ThemeColors.CBlue, 45f))
                {
                    using (Pen pen = new Pen(brush, (float)ThemeColors.S(2)))
                    {
                        g.DrawPath(pen, path);
                    }
                }
            }

            if (Logo != null)
            {
                g.DrawImage(Logo, logoRect);
            }
        }
    }

    public class ToolbarPanel : Panel
    {
        public ToolbarPanel()
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.Clear(ThemeColors.CBar);
            ThemeColors.DrawGradientLine(g, new Rectangle(0, 0, Width, 1));
            ThemeColors.DrawGradientLine(g, new Rectangle(0, Height - 1, Width, 1));
        }
    }

    public class BodyPanel : Panel
    {
        private int wheelRemainder;
        private int smoothTargetY;
        private Timer smoothTimer;

        public BodyPanel()
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);

            DoubleBuffered = true;
            BackColor = (ThemeColors.CBody != null && ThemeColors.CBody.Length > 0) ? ThemeColors.CBody[0] : SystemColors.Window;
            AutoScrollMargin = new Size(0, ThemeColors.S(16));
        }

        public void ApplyScrollTheme()
        {
            if (ThemeColors.CBody != null && ThemeColors.CBody.Length > 0)
                BackColor = ThemeColors.CBody[0];
            if (!IsHandleCreated) return;
            try { NativeMethods.SetWindowTheme(Handle, ThemeColors.Dark ? "DarkMode_Explorer" : "Explorer", null); }
            catch { }
        }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            ApplyScrollTheme();
        }

        private void StopSmoothScroll()
        {
            if (smoothTimer != null && smoothTimer.Enabled) smoothTimer.Stop();
            smoothTargetY = -AutoScrollPosition.Y;
        }

        protected override void OnVisibleChanged(EventArgs e)
        {
            base.OnVisibleChanged(e);
            if (!Visible) StopSmoothScroll();
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing && smoothTimer != null)
            {
                smoothTimer.Stop();
                smoothTimer.Dispose();
                smoothTimer = null;
            }
            base.Dispose(disposing);
        }

        protected override void OnMouseWheel(MouseEventArgs e)
        {
            if (!AutoScroll || !VerticalScroll.Visible)
            {
                base.OnMouseWheel(e);
                return;
            }

            int scrollLines = SystemInformation.MouseWheelScrollLines;
            if (scrollLines <= 0) scrollLines = 3;
            int pxPerNotch = Math.Max(ThemeColors.S(24), scrollLines * ThemeColors.S(16));
            int maxY = Math.Max(0, DisplayRectangle.Height - ClientSize.Height);
            int curY = -AutoScrollPosition.Y;

            // High-resolution precision touchpad sends fine deltas (< 40): scroll 1:1 immediately
            if (Math.Abs(e.Delta) < 40)
            {
                StopSmoothScroll();
                wheelRemainder += e.Delta;
                int movePx = (wheelRemainder * pxPerNotch) / 120;
                if (movePx != 0)
                {
                    wheelRemainder -= (movePx * 120) / pxPerNotch;
                    int nextY = Math.Max(0, Math.Min(maxY, curY - movePx));
                    if (nextY != curY)
                    {
                        AutoScrollPosition = new Point(-AutoScrollPosition.X, nextY);
                        FlushAtomicScroll();
                    }
                }
            }
            else
            {
                // Notched mouse wheel: glide smoothly toward target over ~15ms ticks
                wheelRemainder = 0;
                int baseTarget = (smoothTimer != null && smoothTimer.Enabled) ? smoothTargetY : curY;
                int deltaPx = (e.Delta * pxPerNotch) / 120;
                smoothTargetY = Math.Max(0, Math.Min(maxY, baseTarget - deltaPx));
                if (smoothTargetY != curY)
                {
                    if (smoothTimer == null)
                    {
                        smoothTimer = new Timer { Interval = 15 };
                        smoothTimer.Tick += OnSmoothScrollTick;
                    }
                    if (!smoothTimer.Enabled) smoothTimer.Start();
                }
            }

            HandledMouseEventArgs args = e as HandledMouseEventArgs;
            if (args != null) args.Handled = true;
        }

        private void OnSmoothScrollTick(object sender, EventArgs e)
        {
            if (IsDisposed || !Visible || !AutoScroll)
            {
                StopSmoothScroll();
                return;
            }
            int curY = -AutoScrollPosition.Y;
            int maxY = Math.Max(0, DisplayRectangle.Height - ClientSize.Height);
            int target = Math.Max(0, Math.Min(maxY, smoothTargetY));
            int diff = target - curY;
            if (diff == 0)
            {
                smoothTimer.Stop();
                return;
            }
            int step = Math.Max(2, (int)Math.Ceiling(Math.Abs(diff) * 0.34));
            if (step > Math.Abs(diff)) step = Math.Abs(diff);
            int nextY = curY + (diff > 0 ? step : -step);
            AutoScrollPosition = new Point(-AutoScrollPosition.X, nextY);
            FlushAtomicScroll();
            if (nextY == target) smoothTimer.Stop();
        }

        protected override void OnScroll(ScrollEventArgs se)
        {
            StopSmoothScroll();
            base.OnScroll(se);
            FlushAtomicScroll();
        }

        internal void FlushAtomicScroll()
        {
            if (IsHandleCreated && Visible)
            {
                NativeMethods.RedrawWindow(Handle, IntPtr.Zero, IntPtr.Zero,
                    NativeMethods.RDW_UPDATENOW | NativeMethods.RDW_ALLCHILDREN);
            }
        }

        protected override void OnPaintBackground(PaintEventArgs e)
        {
            Rectangle r = ClientRectangle;
            if (r.Width < 2 || r.Height < 2) return;
            Rectangle clip = (e.ClipRectangle.Width > 0 && e.ClipRectangle.Height > 0)
                ? Rectangle.Intersect(r, e.ClipRectangle) : r;
            if (clip.Width <= 0 || clip.Height <= 0) return;
            ThemeColors.FillBodyBackground(e.Graphics, r.Width, 0, clip);
        }
    }
}
