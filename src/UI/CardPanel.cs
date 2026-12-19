using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    public class CardPanel : Panel
    {
        private class CardRowInfo
        {
            public string Title;
            public string Desc;
            public string Glyph;
            public Rectangle RowRect;
            public Rectangle TitleRect;
            public Rectangle DescRect;
            public Rectangle GlyphRect;
            public Control Right;
            public ToggleSwitch Toggle;
            public Func<bool> IsModified;
            public int TitleWidth;
            public int DividerY;
        }

        private class NoteInfo
        {
            public string Text;
            public Rectangle Rect;
        }

        private readonly string glyph;
        private readonly string title;
        private readonly string subtitle;
        private readonly Color iconColor;
        private readonly bool useThemeAccent;
        private int currentY;
        private int rowCount;
        private int hoverRow = -1;
        private Control headerControl;
        private Control optionalStatus;
        private int optionalStatusExtra;
        private bool optionalStatusVisible;
        internal bool HideHeaderDivider;
        private readonly DdbSurface ddbCache = new DdbSurface();

        public event EventHandler ContentHeightChanged;
        public int ContentHeight { get { return currentY + ThemeColors.S(8); } }

        private readonly List<CardRowInfo> rows = new List<CardRowInfo>();
        private readonly List<NoteInfo> notes = new List<NoteInfo>();
        private readonly List<int> dividers = new List<int>();

        private static readonly Font titleFont = ThemeColors.F("Segoe UI Semibold", 11f);
        private static readonly Font subtitleFont = ThemeColors.F("Segoe UI", 8.25f);
        private static readonly Font rowTitleFont = ThemeColors.F("Segoe UI Semibold", 9.25f);
        private static readonly Font descFont = ThemeColors.F("Segoe UI", 8.25f);
        private static readonly Font badgeFont = ThemeColors.F("Segoe UI Semibold", 7.25f);

        public CardPanel(string glyph, string title, string subtitle, Color iconColor, int widthPx)
        {
            this.glyph = glyph;
            this.title = title;
            this.subtitle = subtitle;
            this.iconColor = iconColor;
            useThemeAccent = iconColor.ToArgb() == ThemeColors.Accent.ToArgb();

            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);

            BackColor = ThemeColors.CCard;
            Width = ThemeColors.S(widthPx);
            currentY = ThemeColors.S(68);
            Height = currentY + ThemeColors.S(10);
        }

        private static ToggleSwitch FindToggle(Control control)
        {
            ToggleSwitch direct = control as ToggleSwitch;
            if (direct != null) return direct;
            if (control == null) return null;
            foreach (Control child in control.Controls)
            {
                ToggleSwitch found = FindToggle(child);
                if (found != null) return found;
            }
            return null;
        }

        private int HitInteractiveRow(Point pt)
        {
            if (!Enabled) return -1;
            for (int i = 0; i < rows.Count; i++)
            {
                CardRowInfo r = rows[i];
                if (r.Toggle != null && r.Toggle.Enabled && r.RowRect.Contains(pt)) return i;
            }
            return -1;
        }

        protected override void OnInvalidated(InvalidateEventArgs e)
        {
            ddbCache.Invalidate();
            base.OnInvalidated(e);
        }

        protected override void OnSizeChanged(EventArgs e)
        {
            ddbCache.Invalidate();
            base.OnSizeChanged(e);
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) ddbCache.Dispose();
            base.Dispose(disposing);
        }

        internal void PreloadSurface()
        {
            if (IsDisposed || Width <= 1 || Height <= 1) return;
            int hostWidth = Parent != null ? Parent.ClientSize.Width : Width;
            int extra = ((hostWidth & 0x7FFF) << 12) ^ (HideHeaderDivider ? 0x800 : 0) ^ ((hoverRow + 1) & 0xFF);
            ddbCache.Ensure(Width, Height, ThemeColors.Dark, Enabled, extra,
                delegate(Graphics sg) { RenderSurface(sg, hostWidth, ClientRectangle); });
        }

        protected override void OnEnabledChanged(EventArgs e)
        {
            base.OnEnabledChanged(e);
            if (!Enabled && hoverRow != -1) { hoverRow = -1; Cursor = Cursors.Default; }
            Invalidate();
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            int idx = HitInteractiveRow(e.Location);
            if (idx != hoverRow)
            {
                int prev = hoverRow;
                hoverRow = idx;
                Cursor = idx >= 0 ? Cursors.Hand : Cursors.Default;
                if (prev >= 0 && prev < rows.Count) Invalidate(rows[prev].RowRect);
                if (hoverRow >= 0 && hoverRow < rows.Count) Invalidate(rows[hoverRow].RowRect);
            }
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            base.OnMouseLeave(e);
            if (hoverRow != -1)
            {
                int prev = hoverRow;
                hoverRow = -1;
                Cursor = Cursors.Default;
                if (prev >= 0 && prev < rows.Count) Invalidate(rows[prev].RowRect);
            }
        }

        protected override void OnMouseUp(MouseEventArgs e)
        {
            base.OnMouseUp(e);
            if (e.Button != MouseButtons.Left) return;
            int idx = HitInteractiveRow(e.Location);
            if (idx >= 0)
            {
                ToggleSwitch toggle = rows[idx].Toggle;
                if (toggle != null && toggle.Enabled) toggle.Checked = !toggle.Checked;
            }
        }

        private int MeasureDescHeight(string text, int width)
        {
            if (string.IsNullOrEmpty(text)) return 0;
            return TextRenderer.MeasureText(text, descFont,
                new Size(Math.Max(10, width), 4000),
                TextFormatFlags.WordBreak | TextFormatFlags.NoPadding).Height + ThemeColors.S(3);
        }

        public void Row(string text, string desc, Control right, Control below)
        {
            Row(text, desc, right, below, null, null, null);
        }

        public void Row(string text, string desc, Control right, Control below, string rowGlyph, Func<bool> isModified)
        {
            Row(text, desc, right, below, rowGlyph, isModified, null);
        }

        public void Row(string text, string desc, Control right, Control below, string rowGlyph, Func<bool> isModified, Control inlinePreview)
        {
            bool hasDesc = !string.IsNullOrEmpty(desc);
            bool hasGlyph = !string.IsNullOrEmpty(rowGlyph);
            int previewGap = ThemeColors.S(12);
            int rightReserve = right.Width + (inlinePreview != null ? (previewGap + inlinePreview.Width) : 0);
            int textLeft = ThemeColors.S(hasGlyph ? 54 : 16);
            int textW = Width - textLeft - ThemeColors.S(16) - rightReserve - ThemeColors.S(16);
            int descH = hasDesc ? MeasureDescHeight(desc, textW - ThemeColors.S(2)) : 0;

            int rowH = Math.Max(
                inlinePreview != null ? Math.Max(ThemeColors.S(48), inlinePreview.Height + ThemeColors.S(14)) : ThemeColors.S(48),
                ThemeColors.S(10) + ThemeColors.S(20) +
                (hasDesc ? (ThemeColors.S(2) + descH) : 0) +
                (below != null ? (ThemeColors.S(8) + below.Height) : 0) +
                ThemeColors.S(12));

            int divY = currentY;
            if (rowCount > 0)
            {
                dividers.Add(divY);
            }
            rowCount++;

            int titleY = (!hasDesc && below == null)
                ? (currentY + (rowH - ThemeColors.S(20)) / 2)
                : (currentY + ThemeColors.S(10));

            int iconSize = ThemeColors.S(28);
            int glyphY = (below == null)
                ? (currentY + (rowH - iconSize) / 2)
                : (titleY + ThemeColors.S(1));

            CardRowInfo rowInfo = new CardRowInfo
            {
                Title = text,
                Desc = desc,
                Glyph = rowGlyph,
                RowRect = new Rectangle(ThemeColors.S(6), currentY + ThemeColors.S(3), Width - ThemeColors.S(12), rowH - ThemeColors.S(6)),
                TitleRect = new Rectangle(textLeft, titleY, textW, ThemeColors.S(20)),
                DescRect = hasDesc ? new Rectangle(textLeft, titleY + ThemeColors.S(22), textW, descH) : Rectangle.Empty,
                GlyphRect = hasGlyph ? new Rectangle(ThemeColors.S(16), glyphY, iconSize, iconSize) : Rectangle.Empty,
                Right = right,
                Toggle = FindToggle(right),
                IsModified = isModified,
                TitleWidth = TextRenderer.MeasureText(text, rowTitleFont).Width,
                DividerY = divY
            };
            rows.Add(rowInfo);

            if (below != null)
            {
                below.BackColor = ThemeColors.CCard;
                below.Left = textLeft;
                below.Top = titleY + ThemeColors.S(22) + (hasDesc ? (descH + ThemeColors.S(6)) : 0);
                Controls.Add(below);
            }

            right.BackColor = (right is ToggleSwitch || right is PillButton || FindToggle(right) != null) ? Color.Transparent : ThemeColors.CCard;
            if (rowInfo.Toggle != null)
            {
                rowInfo.Toggle.EnabledChanged += delegate
                {
                    if (inlinePreview != null && !inlinePreview.IsDisposed)
                        inlinePreview.Enabled = rowInfo.Toggle.Enabled && Enabled;
                    Invalidate();
                };
            }
            right.Left = Width - ThemeColors.S(16) - right.Width;
            if (inlinePreview != null && below == null)
            {
                right.Top = currentY + (rowH - right.Height) / 2;
            }
            else if (hasDesc || below != null)
            {
                right.Top = titleY + (ThemeColors.S(20) - right.Height) / 2;
            }
            else
            {
                right.Top = currentY + (rowH - right.Height) / 2;
            }
            Controls.Add(right);

            if (inlinePreview != null)
            {
                inlinePreview.BackColor = ThemeColors.CCard;
                inlinePreview.Left = right.Left - previewGap - inlinePreview.Width;
                inlinePreview.Top = currentY + (rowH - inlinePreview.Height) / 2;
                if (rowInfo.Toggle != null)
                {
                    inlinePreview.Enabled = rowInfo.Toggle.Enabled && Enabled;
                    inlinePreview.Cursor = Cursors.Hand;
                    inlinePreview.MouseUp += delegate(object s, MouseEventArgs me)
                    {
                        if (me.Button == MouseButtons.Left && rowInfo.Toggle != null && rowInfo.Toggle.Enabled && Enabled)
                            rowInfo.Toggle.Checked = !rowInfo.Toggle.Checked;
                    };
                }
                Controls.Add(inlinePreview);
            }

            currentY += rowH;
            Height = currentY + ThemeColors.S(8);
        }

        public void SetHeaderControl(Control control)
        {
            if (control == null || headerControl != null)
                throw new InvalidOperationException("Only one header control can be attached to a card.");
            headerControl = control;
            control.BackColor = ThemeColors.CCard;
            control.Left = Width - ThemeColors.S(16) - control.Width;
            control.Top = (ThemeColors.S(67) - control.Height) / 2;
            control.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            Controls.Add(control);
            Invalidate();
        }

        public void AddOptionalStatus(Control status)
        {
            if (status == null || optionalStatus != null)
                throw new InvalidOperationException("Only one optional status can be attached to a card.");
            optionalStatus = status;
            optionalStatusExtra = ThemeColors.S(8) + status.Height;
            optionalStatusVisible = false;
            status.BackColor = ThemeColors.CCard;
            status.Left = ThemeColors.S(16);
            status.Top = currentY - ThemeColors.S(6);
            status.Visible = false;
            Controls.Add(status);
        }

        public void SetOptionalStatusVisible(bool visible)
        {
            if (optionalStatus == null || optionalStatusVisible == visible) return;
            optionalStatusVisible = visible;
            currentY += visible ? optionalStatusExtra : -optionalStatusExtra;
            optionalStatus.Visible = visible;
            Height = ContentHeight;
            if (ContentHeightChanged != null) ContentHeightChanged(this, EventArgs.Empty);
            Invalidate();
        }

        public void Note(string text)
        {
            int noteH = MeasureDescHeight(text, Width - ThemeColors.S(34));
            NoteInfo n = new NoteInfo
            {
                Text = text,
                Rect = new Rectangle(ThemeColors.S(16), currentY - ThemeColors.S(4), Width - ThemeColors.S(32), noteH)
            };
            notes.Add(n);
            currentY += noteH + ThemeColors.S(6);
            Height = currentY + ThemeColors.S(8);
        }

        public void Section(string sectionTitle, Control control, int heightPx)
        {
            int divY = currentY;
            if (rowCount > 0)
            {
                dividers.Add(divY);
            }
            rowCount++;

            int titleH = ThemeColors.S(22);
            if (!string.IsNullOrEmpty(sectionTitle))
            {
                CardRowInfo info = new CardRowInfo
                {
                    Title = sectionTitle,
                    Desc = null,
                    TitleRect = new Rectangle(ThemeColors.S(16), currentY + ThemeColors.S(8), Width - ThemeColors.S(32), titleH),
                    DescRect = Rectangle.Empty,
                    TitleWidth = TextRenderer.MeasureText(sectionTitle, rowTitleFont).Width,
                    DividerY = divY
                };
                rows.Add(info);
                currentY += titleH + ThemeColors.S(10);
            }

            control.BackColor = ThemeColors.CCard;
            control.Left = ThemeColors.S(16);
            control.Top = currentY;
            control.Width = Width - ThemeColors.S(32);
            control.Height = heightPx;
            Controls.Add(control);

            currentY += heightPx + ThemeColors.S(8);
            Height = currentY + ThemeColors.S(8);
        }

        public void Free(Control c, int heightPx)
        {
            if (rowCount > 0)
            {
                dividers.Add(currentY);
            }
            rowCount++;

            c.BackColor = ThemeColors.CCard;
            c.Left = ThemeColors.S(16);
            c.Top = currentY + ThemeColors.S(10);
            c.Width = Width - ThemeColors.S(32);
            c.Height = heightPx;
            Controls.Add(c);

            currentY += heightPx + ThemeColors.S(20);
            Height = currentY + ThemeColors.S(8);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            if (Width <= 1 || Height <= 1) return;
            Rectangle clip = (e.ClipRectangle.Width > 0 && e.ClipRectangle.Height > 0)
                ? Rectangle.Intersect(ClientRectangle, e.ClipRectangle)
                : ClientRectangle;
            if (clip.Width <= 0 || clip.Height <= 0) return;

            int hostWidth = Parent != null ? Parent.ClientSize.Width : Width;
            int extra = ((hostWidth & 0x7FFF) << 12) ^ (HideHeaderDivider ? 0x800 : 0) ^ ((hoverRow + 1) & 0xFF);
            ddbCache.Ensure(Width, Height, ThemeColors.Dark, Enabled, extra,
                delegate(Graphics sg) { RenderSurface(sg, hostWidth, ClientRectangle); });

            if (!ddbCache.Blit(e.Graphics, clip))
                RenderSurface(e.Graphics, hostWidth, clip);
        }

        private void RenderSurface(Graphics g, int hostWidth, Rectangle clip)
        {
            g.SmoothingMode = SmoothingMode.None;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;

            int radius = ThemeColors.S(14);
            bool touchesBorder = clip.Top < radius + 2 || clip.Bottom > Height - radius - 2 ||
                                 clip.Left < 2 || clip.Right > Width - 2;
            if (touchesBorder)
            {
                ThemeColors.FillCornerBackground(g, hostWidth, Left, Width, Height, radius, clip);
                g.SmoothingMode = SmoothingMode.AntiAlias;

                Rectangle cardRect = new Rectangle(0, 0, Width - 1, Height - 1);
                using (GraphicsPath cardPath = ThemeColors.RoundRect(cardRect, radius))
                {
                    using (SolidBrush bgBrush = new SolidBrush(ThemeColors.CCard))
                    {
                        g.FillPath(bgBrush, cardPath);
                    }
                    if (clip.Top <= 2)
                    {
                        using (Pen rimPen = new Pen(Color.FromArgb(ThemeColors.Dark ? 18 : 185, 255, 255, 255)))
                        {
                            g.DrawLine(rimPen, ThemeColors.S(14), 1, Width - ThemeColors.S(15), 1);
                        }
                    }
                    using (Pen borderPen = new Pen(ThemeColors.CCardBorder))
                    {
                        g.DrawPath(borderPen, cardPath);
                    }
                }
            }
            g.SmoothingMode = SmoothingMode.AntiAlias;

            if (clip.Top < ThemeColors.S(68))
            {
                // Top Icon Badge
                Rectangle iconCircle = new Rectangle(ThemeColors.S(16), ThemeColors.S(15), ThemeColors.S(38), ThemeColors.S(38));
                Color currentIconColor = ThemeColors.Dim(useThemeAccent ? ThemeColors.Accent : iconColor, Enabled);
                using (SolidBrush iconBg = new SolidBrush(ThemeColors.Dim(ThemeColors.Tint(useThemeAccent ? ThemeColors.Accent : iconColor, !ThemeColors.Dark ? 30 : 38), Enabled)))
                {
                    g.FillEllipse(iconBg, iconCircle);
                }
                using (Pen iconBorder = new Pen(ThemeColors.Dim(ThemeColors.Tint(useThemeAccent ? ThemeColors.Accent : iconColor, 70), Enabled)))
                {
                    g.DrawEllipse(iconBorder, iconCircle);
                }
                Font glyphF = ThemeColors.IconFont(11.5f);
                TextRenderer.DrawText(g, glyph, glyphF, iconCircle, currentIconColor,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding);

                // Leave room for an optional action on the right of the header.
                int headerWidth = Math.Max(0, Width - ThemeColors.S(82) -
                    (headerControl == null ? 0 : headerControl.Width + ThemeColors.S(12)));
                TextRenderer.DrawText(g, title, titleFont,
                    new Rectangle(ThemeColors.S(66), ThemeColors.S(14), headerWidth, ThemeColors.S(22)),
                    Enabled ? ThemeColors.CText : ThemeColors.Tint(ThemeColors.CSub, 170), TextFormatFlags.NoPadding);

                if (!string.IsNullOrEmpty(subtitle))
                {
                    TextRenderer.DrawText(g, subtitle, subtitleFont,
                        new Rectangle(ThemeColors.S(66), ThemeColors.S(37), headerWidth, ThemeColors.S(18)),
                        Enabled ? ThemeColors.CSub : ThemeColors.Tint(ThemeColors.CSub, 145), TextFormatFlags.NoPadding);
                }
            }

            // Interactive Row Hover Highlight
            if (Enabled && hoverRow >= 0 && hoverRow < rows.Count)
            {
                Rectangle hr = rows[hoverRow].RowRect;
                if (clip.IntersectsWith(hr))
                {
                    using (GraphicsPath hp = ThemeColors.RoundRect(hr, ThemeColors.S(8)))
                    using (SolidBrush hb = new SolidBrush(ThemeColors.Tint(ThemeColors.CText, ThemeColors.Dark ? 14 : 7)))
                    {
                        g.FillPath(hb, hp);
                    }
                }
            }

            // Divider lines
            using (Pen divPen = new Pen(ThemeColors.Dim(ThemeColors.Tint(ThemeColors.CBorder, 200), Enabled)))
            {
                int headerDiv = ThemeColors.S(67);
                if (!HideHeaderDivider && headerDiv >= clip.Top - 1 && headerDiv <= clip.Bottom + 1)
                {
                    g.DrawLine(divPen, ThemeColors.S(16), headerDiv, Width - ThemeColors.S(16), headerDiv);
                }
                foreach (int dy in dividers)
                {
                    if (dy >= clip.Top - 1 && dy <= clip.Bottom + 1)
                        g.DrawLine(divPen, ThemeColors.S(16), dy, Width - ThemeColors.S(16), dy);
                }
            }

            // Render Row Labels, Glyphs & Modified Badges (culled to clip)
            Font rowGlyphFont = ThemeColors.IconFont(9.5f);
            for (int i = 0; i < rows.Count; i++)
            {
                CardRowInfo r = rows[i];
                Rectangle rowBounds = !r.RowRect.IsEmpty ? r.RowRect : r.TitleRect;
                if (rowBounds.Bottom < clip.Top || rowBounds.Top > clip.Bottom) continue;

                bool rowEnabled = Enabled && (r.Toggle == null || r.Toggle.Enabled);
                bool isOn = r.Toggle != null && r.Toggle.Checked && rowEnabled;

                if (!string.IsNullOrEmpty(r.Glyph) && clip.IntersectsWith(r.GlyphRect))
                {
                    Color gBg = ThemeColors.Dim(ThemeColors.Tint(ThemeColors.Accent, isOn ? (ThemeColors.Dark ? 34 : 24) : (ThemeColors.Dark ? 16 : 12)), rowEnabled);
                    Color gBorder = ThemeColors.Dim(ThemeColors.Tint(ThemeColors.Accent, isOn ? 110 : 45), rowEnabled);
                    using (GraphicsPath gp = ThemeColors.RoundRect(r.GlyphRect, ThemeColors.S(7)))
                    {
                        using (SolidBrush gb = new SolidBrush(gBg)) g.FillPath(gb, gp);
                        using (Pen gPen = new Pen(gBorder)) g.DrawPath(gPen, gp);
                    }
                    Color gFg = ThemeColors.Dim(isOn ? ThemeColors.Accent : ThemeColors.CSub, rowEnabled);
                    TextRenderer.DrawText(g, r.Glyph, rowGlyphFont, r.GlyphRect, gFg,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                }

                if (clip.IntersectsWith(r.TitleRect))
                {
                    Color titleColor = rowEnabled ? ThemeColors.CText : ThemeColors.Tint(ThemeColors.CSub, 165);
                    TextRenderer.DrawText(g, r.Title, rowTitleFont, r.TitleRect, titleColor,
                        TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);

                    if (r.IsModified != null && r.IsModified())
                    {
                        int titleW = r.TitleWidth > 0 ? r.TitleWidth : TextRenderer.MeasureText(r.Title, rowTitleFont).Width;
                        int badgeW = ThemeColors.S(50);
                        int badgeH = ThemeColors.S(15);
                        if (r.TitleRect.X + titleW + ThemeColors.S(8) + badgeW <= r.TitleRect.Right)
                        {
                            Rectangle br = new Rectangle(r.TitleRect.X + titleW + ThemeColors.S(8),
                                r.TitleRect.Y + (ThemeColors.S(20) - badgeH) / 2, badgeW, badgeH);
                            using (GraphicsPath bp = ThemeColors.RoundRect(br, badgeH / 2))
                            using (SolidBrush bb = new SolidBrush(ThemeColors.Dim(ThemeColors.Tint(ThemeColors.Accent, ThemeColors.Dark ? 36 : 24), rowEnabled)))
                            {
                                g.FillPath(bb, bp);
                            }
                            TextRenderer.DrawText(g, "Edited", badgeFont, br, ThemeColors.Dim(ThemeColors.Accent, rowEnabled),
                                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                        }
                        else
                        {
                            int dot = ThemeColors.S(6);
                            using (SolidBrush db = new SolidBrush(ThemeColors.Dim(ThemeColors.Accent, rowEnabled)))
                                g.FillEllipse(db, r.TitleRect.Right - dot, r.TitleRect.Y + (ThemeColors.S(20) - dot) / 2, dot, dot);
                        }
                    }
                }

                if (!string.IsNullOrEmpty(r.Desc) && clip.IntersectsWith(r.DescRect))
                {
                    Color descColor = rowEnabled ? ThemeColors.CSub : ThemeColors.Tint(ThemeColors.CSub, 145);
                    TextRenderer.DrawText(g, r.Desc, descFont, r.DescRect, descColor,
                        TextFormatFlags.WordBreak | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                }
            }

            // Render Notes (culled to clip)
            foreach (NoteInfo n in notes)
            {
                if (!clip.IntersectsWith(n.Rect)) continue;
                TextRenderer.DrawText(g, n.Text, descFont, n.Rect, Enabled ? ThemeColors.CSub : ThemeColors.Tint(ThemeColors.CSub, 145),
                    TextFormatFlags.WordBreak | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
            }
        }
    }

    public class Card : CardPanel
    {
        public Card(string glyph, string title, string subtitle, Color iconColor, int widthPx)
            : base(glyph, title, subtitle, iconColor, widthPx)
        {
        }
    }
}
