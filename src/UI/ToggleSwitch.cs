using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    public class ToggleSwitch : Control
    {
        private bool isOn;
        private bool isHovered;
        private float progress;
        private Timer animTimer;

        public event EventHandler CheckedChanged;

        public bool Checked
        {
            get { return isOn; }
            set
            {
                if (isOn != value)
                {
                    isOn = value;
                    if (IsHandleCreated && Visible)
                    {
                        StartAnimation();
                    }
                    else
                    {
                        progress = isOn ? 1f : 0f;
                        Invalidate();
                    }
                    if (CheckedChanged != null) CheckedChanged(this, EventArgs.Empty);
                }
            }
        }

        public ToggleSwitch()
        {
            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.Selectable |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);

            BackColor = Color.Transparent;
            Size = new Size(ThemeColors.S(40), ThemeColors.S(22));
            Cursor = Cursors.Hand;
            TabStop = true;
        }

        private void StartAnimation()
        {
            if (animTimer == null)
            {
                animTimer = new Timer { Interval = 15 };
                animTimer.Tick += OnAnimTick;
            }
            if (!animTimer.Enabled) animTimer.Start();
        }

        private void OnAnimTick(object sender, EventArgs e)
        {
            float target = isOn ? 1f : 0f;
            float step = 0.18f;
            if (Math.Abs(progress - target) <= step)
            {
                progress = target;
                animTimer.Stop();
            }
            else
            {
                progress += (target > progress ? step : -step);
            }
            Invalidate();
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing && animTimer != null)
            {
                animTimer.Stop();
                animTimer.Tick -= OnAnimTick;
                animTimer.Dispose();
                animTimer = null;
            }
            base.Dispose(disposing);
        }

        protected override void OnMouseEnter(EventArgs e)
        {
            isHovered = true;
            Invalidate();
            base.OnMouseEnter(e);
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            isHovered = false;
            Invalidate();
            base.OnMouseLeave(e);
        }

        protected override void OnClick(EventArgs e)
        {
            base.OnClick(e);
            if (Enabled) Checked = !isOn;
        }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            if ((e.KeyCode == Keys.Space || e.KeyCode == Keys.Return) && Enabled)
            {
                Checked = !isOn;
                e.Handled = true;
            }
            base.OnKeyDown(e);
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

        private static Color Blend(Color a, Color b, float t)
        {
            int r = (int)Math.Round(a.R + (b.R - a.R) * t);
            int g = (int)Math.Round(a.G + (b.G - a.G) * t);
            int bl = (int)Math.Round(a.B + (b.B - a.B) * t);
            int al = (int)Math.Round(a.A + (b.A - a.A) * t);
            return Color.FromArgb(Math.Max(0, Math.Min(255, al)), Math.Max(0, Math.Min(255, r)),
                Math.Max(0, Math.Min(255, g)), Math.Max(0, Math.Min(255, bl)));
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;

            float t = IsHandleCreated ? progress : (isOn ? 1f : 0f);
            Rectangle rect = new Rectangle(0, 0, Width - 1, Height - 1);
            using (GraphicsPath path = ThemeColors.RoundRect(rect, rect.Height / 2))
            {
                Color offTrack = ThemeColors.Dim(!isHovered ? ThemeColors.CTrack : ThemeColors.Tint(ThemeColors.CText, !ThemeColors.Dark ? 42 : 58), Enabled);
                if (t <= 0.001f)
                {
                    using (SolidBrush brush = new SolidBrush(offTrack))
                    {
                        g.FillPath(brush, path);
                    }
                }
                else
                {
                    Color c1 = Blend(offTrack, ThemeColors.Dim(!ThemeColors.Dark ? ThemeColors.CPurple : ThemeColors.CPink, Enabled), t);
                    Color c2 = Blend(offTrack, ThemeColors.Dim(!ThemeColors.Dark ? ThemeColors.CPink : ThemeColors.CPurple, Enabled), t);
                    using (LinearGradientBrush brush = new LinearGradientBrush(rect, c1, c2, 0f))
                    {
                        g.FillPath(brush, path);
                    }
                }
            }

            int knobSize = Height - ThemeColors.S(8);
            int minX = ThemeColors.S(4);
            int maxX = Width - knobSize - ThemeColors.S(4) - 1;
            int knobX = (int)Math.Round(minX + (maxX - minX) * t);
            int knobY = (Height - knobSize) / 2;

            Color knobColor = ThemeColors.Dim(t > 0.5f ? Color.White : ThemeColors.CKnobOff, Enabled);
            using (SolidBrush knobBrush = new SolidBrush(knobColor))
            {
                g.FillEllipse(knobBrush, knobX, knobY, knobSize, knobSize);
            }

            if (Focused && Enabled)
            {
                Rectangle focusRect = new Rectangle(1, 1, Width - 3, Height - 3);
                using (GraphicsPath focusPath = ThemeColors.RoundRect(focusRect, Math.Max(2, focusRect.Height / 2)))
                using (Pen focusPen = new Pen(ThemeColors.Tint(isOn ? Color.White : ThemeColors.Accent, 210), 1.4f))
                {
                    g.DrawPath(focusPen, focusPath);
                }
            }
        }
    }
}
