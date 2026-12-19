using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.IO;
using System.Reflection;
using Microsoft.Win32;

namespace TharaThemeExplorer.Core
{
    internal static class ThemeColors
    {
        public static float ScaleFactor { get; private set; }
        public static bool Dark { get; private set; }
        public static string IconFamily { get; private set; }

        public static Color CBlue { get; private set; }
        public static Color CIndigo { get; private set; }
        public static Color CPurple { get; private set; }
        public static Color CPink { get; private set; }
        public static Color CPinkDark { get; private set; }
        public static Color Accent { get; private set; }
        public static Color CGreen { get; private set; }
        public static Color CRed { get; private set; }
        public static Color CCard { get; private set; }
        public static Color CCardBorder { get; private set; }
        public static Color CBorder { get; private set; }
        public static Color CTile { get; private set; }
        public static Color CTileBorder { get; private set; }
        public static Color CText { get; private set; }
        public static Color CSub { get; private set; }
        public static Color CTrack { get; private set; }
        public static Color CKnobOff { get; private set; }
        public static Color CBar { get; private set; }
        public static Color[] CBody { get; private set; }
        public static Color[] CHead { get; private set; }

        private static readonly Dictionary<string, Font> fontCache = new Dictionary<string, Font>();
        private static Image cachedLogo;

        static ThemeColors()
        {
            RefreshTheme();
        }

        public static void RefreshTheme()
        {
            ScaleFactor = CalculateScale();
            IconFamily = DetectIconFamily();
            SetPalette(DetectDarkTheme());
        }

        public static bool RefreshIfChanged()
        {
            bool dark = DetectDarkTheme();
            if (dark == Dark) return false;
            SetPalette(dark);
            return true;
        }

        private static void SetPalette(bool dark)
        {
            Dark = dark;

            CBlue = !Dark ? Color.FromArgb(0, 102, 254) : Color.FromArgb(96, 165, 250);
            CIndigo = !Dark ? Color.FromArgb(99, 102, 241) : Color.FromArgb(129, 140, 248);
            CPurple = !Dark ? Color.FromArgb(135, 85, 246) : Color.FromArgb(167, 139, 250);
            CPink = !Dark ? Color.FromArgb(236, 72, 153) : Color.FromArgb(244, 114, 182);
            CPinkDark = !Dark ? Color.FromArgb(219, 39, 119) : Color.FromArgb(236, 72, 153);
            Accent = !Dark ? CPurple : CPink;
            CGreen = Color.FromArgb(52, 199, 89);
            CRed = Color.FromArgb(255, 95, 87);
            CCard = !Dark ? Color.FromArgb(253, 253, 255) : Color.FromArgb(28, 28, 38);
            CCardBorder = !Dark ? Color.FromArgb(218, 216, 240) : Color.FromArgb(70, 58, 106);
            CBorder = !Dark ? Color.FromArgb(221, 225, 238) : Color.FromArgb(48, 49, 62);
            CTile = !Dark ? Color.FromArgb(246, 246, 252) : Color.FromArgb(21, 21, 29);
            CTileBorder = !Dark ? Color.FromArgb(225, 227, 240) : Color.FromArgb(52, 52, 68);
            CText = !Dark ? Color.FromArgb(24, 32, 51) : Color.FromArgb(241, 242, 245);
            CSub = !Dark ? Color.FromArgb(109, 113, 131) : Color.FromArgb(154, 158, 173);
            CTrack = !Dark ? Color.FromArgb(228, 231, 242) : Color.FromArgb(52, 52, 63);
            CKnobOff = !Dark ? Color.White : Color.FromArgb(235, 235, 240);
            CBar = !Dark ? Color.FromArgb(250, 250, 254) : Color.FromArgb(22, 22, 29);

            if (Dark)
            {
                CBody = new Color[]
                {
                    Color.FromArgb(22, 22, 27),
                    Color.FromArgb(27, 26, 36),
                    Color.FromArgb(34, 26, 35),
                    Color.FromArgb(27, 26, 36)
                };
                CHead = new Color[]
                {
                    Color.FromArgb(30, 32, 46),
                    Color.FromArgb(34, 28, 50),
                    Color.FromArgb(42, 28, 42),
                    Color.FromArgb(34, 28, 50)
                };
            }
            else
            {
                CBody = new Color[]
                {
                    Color.FromArgb(237, 242, 252),
                    Color.FromArgb(243, 239, 252),
                    Color.FromArgb(252, 240, 246),
                    Color.FromArgb(243, 239, 252)
                };
                CHead = new Color[]
                {
                    Color.FromArgb(248, 251, 255),
                    Color.FromArgb(247, 244, 255),
                    Color.FromArgb(255, 246, 250),
                    Color.FromArgb(247, 244, 255)
                };
            }
        }

        public static Color[] ThemeControlColors()
        {
            return new Color[] { CCard, CTile, CBar, CBorder, CTrack, CText, CSub };
        }

        public static Color RemapControlColor(Color color, Color[] oldColors, Color[] newColors)
        {
            for (int i = 0; i < oldColors.Length && i < newColors.Length; i++)
                if (color.ToArgb() == oldColors[i].ToArgb()) return newColors[i];
            return color;
        }

        public static void ApplyWindowTheme(IntPtr handle)
        {
            if (handle == IntPtr.Zero) return;
            try
            {
                int dark = Dark ? 1 : 0;
                int result = NativeMethods.DwmSetWindowAttribute(handle, 20, ref dark, 4);
                if (result != 0) NativeMethods.DwmSetWindowAttribute(handle, 19, ref dark, 4);

                if (ShellHelper.WinBuild >= 22621)
                {
                    int backdrop = ShellHelper.ReadDword(ShellHelper.MyKey, "DisableMica", 0) == 1 ? 1 : 0;
                    NativeMethods.DwmSetWindowAttribute(handle, 38, ref backdrop, 4);
                }

                int rtl = (NavigationStyle.Read() & NavigationStyle.CaptionLeft) != 0 ? 1 : 0;
                if (NativeMethods.DwmSetWindowAttribute(handle, 6, ref rtl, 4) == 0 && NativeMethods.IsWindowVisible(handle))
                {
                    NativeMethods.SetWindowPos(handle, IntPtr.Zero, 0, 0, 0, 0,
                        NativeMethods.SWP_NOSIZE | NativeMethods.SWP_NOMOVE | NativeMethods.SWP_NOZORDER |
                        NativeMethods.SWP_NOACTIVATE | NativeMethods.SWP_FRAMECHANGED);
                }
            }
            catch { }
        }

        public static int S(double v)
        {
            return (int)Math.Round(v * ScaleFactor);
        }

        private static float CalculateScale()
        {
            try
            {
                using (Graphics g = Graphics.FromHwnd(IntPtr.Zero))
                {
                    return g.DpiX / 96f;
                }
            }
            catch
            {
                return 1f;
            }
        }

        private static bool DetectDarkTheme()
        {
            try
            {
                using (RegistryKey key = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Themes\Personalize"))
                {
                    if (key != null)
                    {
                        object val = key.GetValue("AppsUseLightTheme");
                        if (val is int)
                        {
                            return (int)val == 0;
                        }
                    }
                }
            }
            catch { }
            return false;
        }

        private static string DetectIconFamily()
        {
            try
            {
                using (InstalledFontCollection installed = new InstalledFontCollection())
                {
                    foreach (FontFamily ff in installed.Families)
                    {
                        if (ff.Name == "Segoe Fluent Icons")
                        {
                            return ff.Name;
                        }
                    }
                }
            }
            catch { }
            return "Segoe MDL2 Assets";
        }

        public static Font F(string family, float size, FontStyle style = FontStyle.Regular)
        {
            string key = family + "|" + size + "|" + (int)style;
            Font font;
            if (!fontCache.TryGetValue(key, out font))
            {
                try
                {
                    font = new Font(family, size, style);
                }
                catch
                {
                    font = new Font("Segoe UI", size, style);
                }
                fontCache[key] = font;
            }
            return font;
        }

        public static Font IconFont(float pt)
        {
            return F(IconFamily, pt);
        }

        public static string Glyph(int code)
        {
            return char.ConvertFromUtf32(code);
        }

        public static Color Tint(Color c, int alpha)
        {
            return Color.FromArgb(Math.Max(0, Math.Min(255, alpha)), c);
        }

        public static Color Dim(Color c, bool enabled)
        {
            return !enabled ? Color.FromArgb(Math.Max(40, (int)(c.A * 45 / 100)), c) : c;
        }

        public static GraphicsPath RoundRect(Rectangle r, int rad)
        {
            int d = Math.Max(2, rad * 2);
            GraphicsPath path = new GraphicsPath();
            path.AddArc(r.X, r.Y, d, d, 180f, 90f);
            path.AddArc(r.Right - d, r.Y, d, d, 270f, 90f);
            path.AddArc(r.Right - d, r.Bottom - d, d, d, 0f, 90f);
            path.AddArc(r.X, r.Bottom - d, d, d, 90f, 90f);
            path.CloseFigure();
            return path;
        }

        private static Bitmap bodyStripCache;
        private static int bodyStripWidth;
        private static bool bodyStripDark;

        private static Bitmap GetBodyStrip(int hostWidth)
        {
            if (hostWidth <= 1 || CBody == null || CBody.Length < 4) return null;
            if (bodyStripCache != null && bodyStripWidth == hostWidth && bodyStripDark == Dark)
                return bodyStripCache;

            if (bodyStripCache != null)
            {
                bodyStripCache.Dispose();
                bodyStripCache = null;
            }

            Bitmap bmp = new Bitmap(hostWidth, 1, PixelFormat.Format32bppPArgb);
            using (Graphics bg = Graphics.FromImage(bmp))
            using (LinearGradientBrush brush = new LinearGradientBrush(new Rectangle(0, 0, hostWidth, 1), CBody[0], CBody[3], 0f))
            {
                brush.WrapMode = WrapMode.TileFlipXY;
                brush.InterpolationColors = new ColorBlend(4)
                {
                    Colors = CBody,
                    Positions = new float[] { 0f, 0.34f, 0.67f, 1f }
                };
                bg.FillRectangle(brush, 0, 0, hostWidth, 1);
            }

            bodyStripCache = bmp;
            bodyStripWidth = hostWidth;
            bodyStripDark = Dark;
            return bodyStripCache;
        }

        public static void FillBodyBackground(Graphics g, int hostWidth, int offsetX, Rectangle destRect)
        {
            if (destRect.Width <= 0 || destRect.Height <= 0) return;
            if (CBody == null || CBody.Length == 0) return;

            Bitmap strip = GetBodyStrip(hostWidth);
            if (strip == null)
            {
                using (SolidBrush fallback = new SolidBrush(CBody[0]))
                    g.FillRectangle(fallback, destRect);
                return;
            }

            int srcX = destRect.X + offsetX;
            int drawLeft = destRect.X;
            int drawWidth = destRect.Width;

            if (srcX < 0)
            {
                int leftPad = Math.Min(drawWidth, -srcX);
                using (SolidBrush lb = new SolidBrush(CBody[0]))
                    g.FillRectangle(lb, drawLeft, destRect.Y, leftPad, destRect.Height);
                drawLeft += leftPad;
                drawWidth -= leftPad;
                srcX = 0;
            }

            if (drawWidth <= 0) return;

            int stripAvail = Math.Min(drawWidth, hostWidth - srcX);
            if (stripAvail > 0)
            {
                CompositingMode oldComp = g.CompositingMode;
                InterpolationMode oldInterp = g.InterpolationMode;
                PixelOffsetMode oldPixel = g.PixelOffsetMode;
                g.CompositingMode = CompositingMode.SourceCopy;
                g.InterpolationMode = InterpolationMode.NearestNeighbor;
                g.PixelOffsetMode = PixelOffsetMode.Half;
                g.DrawImage(strip,
                    new Rectangle(drawLeft, destRect.Y, stripAvail, destRect.Height),
                    srcX, 0, stripAvail, 1, GraphicsUnit.Pixel);
                g.CompositingMode = oldComp;
                g.InterpolationMode = oldInterp;
                g.PixelOffsetMode = oldPixel;
                drawLeft += stripAvail;
                drawWidth -= stripAvail;
            }

            if (drawWidth > 0)
            {
                using (SolidBrush rb = new SolidBrush(CBody[CBody.Length - 1]))
                    g.FillRectangle(rb, drawLeft, destRect.Y, drawWidth, destRect.Height);
            }
        }

        public static void FillCornerBackground(Graphics g, int hostWidth, int childLeft, int width, int height, int radius, Rectangle clipRect)
        {
            if (width <= 0 || height <= 0) return;
            Rectangle bounds = new Rectangle(0, 0, width, height);
            Rectangle effectiveClip = (clipRect.Width > 0 && clipRect.Height > 0) ? Rectangle.Intersect(bounds, clipRect) : bounds;
            if (effectiveClip.Width <= 0 || effectiveClip.Height <= 0) return;

            int pad = Math.Max(4, radius + 2);
            int innerW = Math.Max(0, width - pad * 2);
            int innerH = Math.Max(0, height - pad * 2);

            Rectangle[] strips = new Rectangle[]
            {
                new Rectangle(0, 0, pad, pad),
                new Rectangle(Math.Max(0, width - pad), 0, pad, pad),
                new Rectangle(0, Math.Max(0, height - pad), pad, pad),
                new Rectangle(Math.Max(0, width - pad), Math.Max(0, height - pad), pad, pad),
                new Rectangle(pad, 0, innerW, 2),
                new Rectangle(pad, Math.Max(0, height - 2), innerW, 2),
                new Rectangle(0, pad, 2, innerH),
                new Rectangle(Math.Max(0, width - 2), pad, 2, innerH)
            };

            for (int i = 0; i < strips.Length; i++)
            {
                Rectangle hit = Rectangle.Intersect(strips[i], effectiveClip);
                if (hit.Width > 0 && hit.Height > 0)
                    FillBodyBackground(g, hostWidth, childLeft, hit);
            }
        }

        public static void FillSoftGradient(Graphics g, Rectangle r, Color[] colors, float angle)
        {
            if (r.Width <= 0 || r.Height <= 0) return;
            using (LinearGradientBrush brush = new LinearGradientBrush(r, colors[0], colors[3], angle))
            {
                brush.InterpolationColors = new ColorBlend(4)
                {
                    Colors = colors,
                    Positions = new float[] { 0f, 0.34f, 0.67f, 1f }
                };
                g.FillRectangle(brush, r);
            }
        }

        public static void DrawGradientLine(Graphics g, Rectangle line)
        {
            if (line.Width <= 0 || line.Height <= 0) return;
            using (LinearGradientBrush brush = new LinearGradientBrush(line, Color.Transparent, Color.Transparent, 0f))
            {
                Color cBlue = Color.FromArgb(96, 165, 250);
                Color cPurple = Color.FromArgb(167, 139, 250);
                Color cPink = Color.FromArgb(244, 114, 182);

                brush.InterpolationColors = new ColorBlend(6)
                {
                    Colors = new Color[]
                    {
                        Color.FromArgb(0, cBlue),
                        cBlue,
                        cPurple,
                        cPurple,
                        cPink,
                        Color.FromArgb(0, cPink)
                    },
                    Positions = new float[] { 0f, 0.2f, 0.4f, 0.6f, 0.8f, 1f }
                };
                g.FillRectangle(brush, line);
            }
        }

        public static Image LoadLogo()
        {
            if (cachedLogo != null) return cachedLogo;
            try
            {
                Assembly asm = Assembly.GetExecutingAssembly();
                string[] resNames = asm.GetManifestResourceNames();
                foreach (string name in resNames)
                {
                    if (name.EndsWith("logo.png", StringComparison.OrdinalIgnoreCase))
                    {
                        using (Stream s = asm.GetManifestResourceStream(name))
                        {
                            if (s != null)
                            {
                                using (Bitmap bmp = new Bitmap(s))
                                {
                                    cachedLogo = new Bitmap(bmp);
                                    return cachedLogo;
                                }
                            }
                        }
                    }
                }
            }
            catch { }
            return null;
        }
    }

    // Native screen-compatible GDI DDB cache so TextRenderer ClearType matches live UI without alpha corruption.
    internal sealed class DdbSurface : IDisposable
    {
        private IntPtr memDc;
        private IntPtr hBmp;
        private IntPtr oldBmp;
        private int width;
        private int height;
        private bool dark;
        private bool enabled;
        private int extraState;
        private bool dirty = true;

        public void Invalidate()
        {
            dirty = true;
        }

        public void Ensure(int w, int h, bool isDark, bool isEnabled, int extra, Action<Graphics> render)
        {
            if (w <= 0 || h <= 0) return;
            if (!dirty && memDc != IntPtr.Zero && width == w && height == h &&
                dark == isDark && enabled == isEnabled && extraState == extra)
            {
                return;
            }

            if (memDc == IntPtr.Zero || width != w || height != h)
            {
                ReleaseGdi();
                IntPtr screenDc = NativeMethods.GetDC(IntPtr.Zero);
                try
                {
                    memDc = NativeMethods.CreateCompatibleDC(screenDc);
                    if (memDc != IntPtr.Zero)
                    {
                        hBmp = NativeMethods.CreateCompatibleBitmap(screenDc, w, h);
                        if (hBmp != IntPtr.Zero)
                            oldBmp = NativeMethods.SelectObject(memDc, hBmp);
                    }
                }
                finally
                {
                    if (screenDc != IntPtr.Zero) NativeMethods.ReleaseDC(IntPtr.Zero, screenDc);
                }
                if (memDc == IntPtr.Zero || hBmp == IntPtr.Zero)
                {
                    ReleaseGdi();
                    return;
                }
                width = w;
                height = h;
            }

            using (Graphics g = Graphics.FromHdc(memDc))
            {
                g.Clear(ThemeColors.CCard);
                render(g);
            }

            dark = isDark;
            enabled = isEnabled;
            extraState = extra;
            dirty = false;
        }

        public bool Blit(Graphics target, Rectangle clip)
        {
            if (memDc == IntPtr.Zero || clip.Width <= 0 || clip.Height <= 0) return false;
            int offX = 0, offY = 0;
            using (Matrix m = target.Transform)
            {
                float[] el = m.Elements;
                if (Math.Abs(el[0] - 1f) > 0.01f || Math.Abs(el[3] - 1f) > 0.01f ||
                    Math.Abs(el[1]) > 0.01f || Math.Abs(el[2]) > 0.01f)
                {
                    return false;
                }
                offX = (int)Math.Round(el[4]);
                offY = (int)Math.Round(el[5]);
            }

            IntPtr destDc = target.GetHdc();
            try
            {
                return NativeMethods.BitBlt(destDc, clip.X + offX, clip.Y + offY, clip.Width, clip.Height,
                    memDc, clip.X, clip.Y, NativeMethods.SRCCOPY);
            }
            finally
            {
                target.ReleaseHdc(destDc);
            }
        }

        private void ReleaseGdi()
        {
            if (memDc != IntPtr.Zero && oldBmp != IntPtr.Zero)
            {
                NativeMethods.SelectObject(memDc, oldBmp);
                oldBmp = IntPtr.Zero;
            }
            if (hBmp != IntPtr.Zero)
            {
                NativeMethods.DeleteObject(hBmp);
                hBmp = IntPtr.Zero;
            }
            if (memDc != IntPtr.Zero)
            {
                NativeMethods.DeleteDC(memDc);
                memDc = IntPtr.Zero;
            }
            width = 0;
            height = 0;
        }

        public void Dispose()
        {
            ReleaseGdi();
        }
    }
}
