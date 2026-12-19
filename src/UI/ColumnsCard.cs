using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    public class ColumnPanel : Panel
    {
        private class TileInfo
        {
            public string Text;
            public string Glyph;
            public Rectangle Rect;
            public Control Right;
            public Control Extra;
            public Control Extra2;
            public ToggleSwitch Toggle;
            public Func<bool> IsModified;
        }

        private readonly string glyph;
        private readonly string heading;
        private int currentY;
        private int hoverTile = -1;
        private Control headerButton;
        private readonly List<TileInfo> tiles = new List<TileInfo>();
        private readonly DdbSurface ddbCache = new DdbSurface();

        private static readonly Font glyphFont = ThemeColors.IconFont(9.5f);
        private static readonly Font tileGlyphFont = ThemeColors.IconFont(9.5f);
        private static readonly Font headingFont = ThemeColors.F("Segoe UI Semibold", 9.25f);
        private static readonly Font labelFont = ThemeColors.F("Segoe UI Semibold", 9.25f);

        public ColumnPanel(string glyph, string heading, int widthPx)
        {
            this.glyph = glyph;
            this.heading = heading;

            SetStyle(ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw |
                     ControlStyles.SupportsTransparentBackColor |
                     ControlStyles.AllPaintingInWmPaint |
                     ControlStyles.OptimizedDoubleBuffer, true);

            BackColor = ThemeColors.CCard;
            Width = ThemeColors.S(widthPx);
            currentY = ThemeColors.S(string.IsNullOrEmpty(heading) ? 0 : 40);
            Height = currentY;
        }

        private int HitInteractiveTile(Point pt)
        {
            if (!Enabled) return -1;
            for (int i = 0; i < tiles.Count; i++)
            {
                TileInfo t = tiles[i];
                if (t.Toggle != null && t.Toggle.Enabled && t.Rect.Contains(pt)) return i;
            }
            return -1;
        }

        protected override void OnEnabledChanged(EventArgs e)
        {
            base.OnEnabledChanged(e);
            if (!Enabled && hoverTile != -1) { hoverTile = -1; Cursor = Cursors.Default; }
            Invalidate();
        }

        protected override void OnInvalidated(InvalidateEventArgs e)
        {
            ddbCache.Invalidate();
            base.OnInvalidated(e);
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) ddbCache.Dispose();
            base.Dispose(disposing);
        }

        internal void PreloadSurface()
        {
            if (IsDisposed || Width <= 1 || Height <= 1) return;
            ddbCache.Ensure(Width, Height, ThemeColors.Dark, Enabled, hoverTile + 1,
                delegate(Graphics sg) { RenderSurface(sg, ClientRectangle); });
        }

        private void InvalidateTile(int idx)
        {
            if (idx >= 0 && idx < tiles.Count)
                Invalidate(Rectangle.Inflate(tiles[idx].Rect, 2, 2));
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            int idx = HitInteractiveTile(e.Location);
            if (idx != hoverTile)
            {
                int prev = hoverTile;
                hoverTile = idx;
                Cursor = idx >= 0 ? Cursors.Hand : Cursors.Default;
                InvalidateTile(prev);
                InvalidateTile(hoverTile);
            }
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            base.OnMouseLeave(e);
            if (hoverTile != -1)
            {
                int prev = hoverTile;
                hoverTile = -1;
                Cursor = Cursors.Default;
                InvalidateTile(prev);
            }
        }

        protected override void OnMouseUp(MouseEventArgs e)
        {
            base.OnMouseUp(e);
            if (e.Button != MouseButtons.Left) return;
            int idx = HitInteractiveTile(e.Location);
            if (idx >= 0)
            {
                ToggleSwitch toggle = tiles[idx].Toggle;
                if (toggle != null && toggle.Enabled) toggle.Checked = !toggle.Checked;
            }
        }

        public void SetHeaderButton(Control button)
        {
            headerButton = button;
            button.BackColor = ThemeColors.CCard;
            PositionHeaderButton();
            Controls.Add(button);
            Invalidate();
        }

        private void PositionHeaderButton()
        {
            if (headerButton == null) return;
            headerButton.Left = Width - headerButton.Width - ThemeColors.S(2);
            headerButton.Top = ThemeColors.S(3);
        }

        protected override void OnSizeChanged(EventArgs e)
        {
            ddbCache.Invalidate();
            base.OnSizeChanged(e);
            PositionHeaderButton();
        }

        public void Tile(string text, Control right)
        {
            Tile(text, right, null, null, null, null);
        }

        public void Tile(string text, Control right, Control extra)
        {
            Tile(text, right, extra, null, null, null);
        }

        public void Tile(string text, Control right, Control extra, Control extra2)
        {
            Tile(text, right, extra, extra2, null, null);
        }

        public void Tile(string text, Control right, Control extra, Control extra2, string tileGlyph, Func<bool> isModified)
        {
            ToggleSwitch toggle = right as ToggleSwitch;
            TileInfo tile = new TileInfo
            {
                Text = text,
                Glyph = tileGlyph,
                Right = right,
                Extra = extra,
                Extra2 = extra2,
                Toggle = toggle,
                IsModified = isModified
            };
            tiles.Add(tile);
            if (toggle != null) toggle.CheckedChanged += delegate { Invalidate(Rectangle.Inflate(tile.Rect, 2, 2)); };

            right.BackColor = Color.Transparent;
            Controls.Add(right);
            if (extra != null)
            {
                extra.BackColor = Color.Transparent;
                Controls.Add(extra);
            }
            if (extra2 != null)
            {
                extra2.BackColor = Color.Transparent;
                Controls.Add(extra2);
            }
            LayoutTiles();
        }

        public void RemoveTile(Control right)
        {
            TileInfo found = null;
            foreach (TileInfo tile in tiles)
                if (tile.Right == right) { found = tile; break; }
            if (found == null) return;
            tiles.Remove(found);
            Controls.Remove(found.Right);
            found.Right.Dispose();
            if (found.Extra != null) { Controls.Remove(found.Extra); found.Extra.Dispose(); }
            if (found.Extra2 != null) { Controls.Remove(found.Extra2); found.Extra2.Dispose(); }
            LayoutTiles();
        }

        private void LayoutTiles()
        {
            int y = ThemeColors.S(string.IsNullOrEmpty(heading) ? 0 : 40);
            for (int i = 0; i < tiles.Count; i++)
            {
                TileInfo tile = tiles[i];
                int tileHeight = ThemeColors.S(46);
                tile.Rect = new Rectangle(1, y, Width - 3, tileHeight);
                tile.Right.Left = tile.Rect.Right - ThemeColors.S(14) - tile.Right.Width;
                tile.Right.Top = tile.Rect.Y + (tile.Rect.Height - tile.Right.Height) / 2;
                if (tile.Extra != null)
                {
                    tile.Extra.Left = tile.Right.Left - ThemeColors.S(7) - tile.Extra.Width;
                    tile.Extra.Top = tile.Rect.Y + (tile.Rect.Height - tile.Extra.Height) / 2;
                }
                if (tile.Extra2 != null)
                {
                    tile.Extra2.Left = (tile.Extra != null ? tile.Extra.Left : tile.Right.Left) - ThemeColors.S(7) - tile.Extra2.Width;
                    tile.Extra2.Top = tile.Rect.Y + (tile.Rect.Height - tile.Extra2.Height) / 2;
                }
                y += tileHeight + ThemeColors.S(10);
            }
            currentY = y;
            Height = currentY + ThemeColors.S(2);
            Invalidate();
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            if (Width <= 1 || Height <= 1) return;
            Rectangle clip = (e.ClipRectangle.Width > 0 && e.ClipRectangle.Height > 0)
                ? Rectangle.Intersect(ClientRectangle, e.ClipRectangle)
                : ClientRectangle;
            if (clip.Width <= 0 || clip.Height <= 0) return;

            ddbCache.Ensure(Width, Height, ThemeColors.Dark, Enabled, hoverTile + 1,
                delegate(Graphics sg) { RenderSurface(sg, ClientRectangle); });

            if (!ddbCache.Blit(e.Graphics, clip))
                RenderSurface(e.Graphics, clip);
        }

        private void RenderSurface(Graphics g, Rectangle clip)
        {
            g.SmoothingMode = SmoothingMode.None;
            using (SolidBrush cardBg = new SolidBrush(ThemeColors.CCard))
                g.FillRectangle(cardBg, clip);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;

            if (!string.IsNullOrEmpty(heading) && clip.Top < ThemeColors.S(36))
            {
                int headerH = ThemeColors.S(24);
                int glyphYOffset = (heading.IndexOf("add", StringComparison.OrdinalIgnoreCase) >= 0 ||
                                    heading.IndexOf("order", StringComparison.OrdinalIgnoreCase) >= 0)
                                    ? ThemeColors.S(2) : 0;
                Rectangle glyphRect = new Rectangle(ThemeColors.S(2), ThemeColors.S(5) + glyphYOffset, ThemeColors.S(16), headerH);
                int headerWidth = headerButton == null ? Width - ThemeColors.S(24) : Math.Max(1, headerButton.Left - ThemeColors.S(28));
                Rectangle headTextRect = new Rectangle(ThemeColors.S(22), ThemeColors.S(5), headerWidth, headerH);
                TextRenderer.DrawText(g, glyph, glyphFont, glyphRect, ThemeColors.Dim(ThemeColors.CSub, Enabled),
                    TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding);
                TextRenderer.DrawText(g, heading, headingFont, headTextRect, Enabled ? ThemeColors.CText : ThemeColors.Tint(ThemeColors.CSub, 160),
                    TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.EndEllipsis | TextFormatFlags.SingleLine);
            }

            // Tiles (culled to clip)
            for (int i = 0; i < tiles.Count; i++)
            {
                TileInfo t = tiles[i];
                if (!clip.IntersectsWith(Rectangle.Inflate(t.Rect, 2, 2))) continue;
                bool tileEnabled = Enabled && (t.Toggle == null || t.Toggle.Enabled);
                bool isActive = t.Toggle != null && t.Toggle.Checked && tileEnabled;
                bool isHovered = (i == hoverTile && tileEnabled);

                using (GraphicsPath path = ThemeColors.RoundRect(t.Rect, ThemeColors.S(10)))
                {
                    using (SolidBrush brush = new SolidBrush(ThemeColors.Dim(ThemeColors.CTile, tileEnabled)))
                    {
                        g.FillPath(brush, path);
                    }
                    if (isActive)
                    {
                        using (SolidBrush activeBrush = new SolidBrush(ThemeColors.Tint(ThemeColors.Accent, ThemeColors.Dark ? 20 : 12)))
                        {
                            g.FillPath(activeBrush, path);
                        }
                    }
                    if (isHovered)
                    {
                        using (SolidBrush hoverBrush = new SolidBrush(ThemeColors.Tint(ThemeColors.CText, ThemeColors.Dark ? 12 : 7)))
                        {
                            g.FillPath(hoverBrush, path);
                        }
                    }
                    Color borderC = !tileEnabled
                        ? ThemeColors.Dim(ThemeColors.CTileBorder, false)
                        : (isHovered ? ThemeColors.Tint(ThemeColors.Accent, 165) : (isActive ? ThemeColors.Tint(ThemeColors.Accent, 95) : ThemeColors.CTileBorder));
                    using (Pen pen = new Pen(borderC))
                    {
                        g.DrawPath(pen, path);
                    }
                }

                if (isActive)
                {
                    int barW = ThemeColors.S(3);
                    int barH = t.Rect.Height - ThemeColors.S(22);
                    Rectangle accentBar = new Rectangle(t.Rect.X + ThemeColors.S(4), t.Rect.Y + (t.Rect.Height - barH) / 2, barW, barH);
                    using (GraphicsPath barPath = ThemeColors.RoundRect(accentBar, Math.Max(1, barW / 2)))
                    using (SolidBrush barBrush = new SolidBrush(ThemeColors.Accent))
                    {
                        g.FillPath(barBrush, barPath);
                    }
                }

                int leftInset = ThemeColors.S(14);
                if (!string.IsNullOrEmpty(t.Glyph))
                {
                    Rectangle tgRect = new Rectangle(t.Rect.X + ThemeColors.S(12), t.Rect.Y + (t.Rect.Height - ThemeColors.S(18)) / 2, ThemeColors.S(18), ThemeColors.S(18));
                    Color gFg = ThemeColors.Dim(isActive ? ThemeColors.Accent : ThemeColors.CSub, tileEnabled);
                    TextRenderer.DrawText(g, t.Glyph, tileGlyphFont, tgRect, gFg,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                    leftInset = ThemeColors.S(35);
                }

                // Tile Text & Modified Indicator
                int rightEdge = t.Extra2 != null ? t.Extra2.Left : (t.Extra != null ? t.Extra.Left : t.Right.Left);
                bool modified = t.IsModified != null && t.IsModified();
                if (modified)
                {
                    int dotSz = ThemeColors.S(6);
                    int dotX = rightEdge - ThemeColors.S(10);
                    int dotY = t.Rect.Y + (t.Rect.Height - dotSz) / 2;
                    using (SolidBrush dotBrush = new SolidBrush(ThemeColors.Dim(ThemeColors.Accent, tileEnabled)))
                    {
                        g.FillEllipse(dotBrush, dotX, dotY, dotSz, dotSz);
                    }
                    rightEdge = dotX - ThemeColors.S(2);
                }
                int textTop = t.Rect.Y + (t.Rect.Height - ThemeColors.S(20)) / 2;
                Rectangle textRect = new Rectangle(t.Rect.X + leftInset, textTop,
                    Math.Max(1, rightEdge - t.Rect.X - leftInset - ThemeColors.S(8)), ThemeColors.S(20));
                TextRenderer.DrawText(g, t.Text, labelFont, textRect, tileEnabled ? ThemeColors.CText : ThemeColors.Tint(ThemeColors.CSub, 160),
                    TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix | TextFormatFlags.EndEllipsis);
            }
        }
    }

    public class ColumnsCard : Card
    {
        private readonly List<ColumnPanel> columns = new List<ColumnPanel>();
        private int columnTop = ThemeColors.S(68) + ThemeColors.S(18);
        private Control bottomControl;
        private Control topControl;
        private Label columnsHeading;
        private int topOrigin;

        public ColumnsCard(string glyph, string title, string subtitle, Color iconColor, int widthPx)
            : base(glyph, title, subtitle, iconColor, widthPx)
        {
        }

        private int ColumnsTopOffset()
        {
            return topControl == null ? 0 : topControl.Height + ThemeColors.S(16) + (columnsHeading == null ? 0 : ThemeColors.S(34));
        }

        private void LayoutColumnsArea()
        {
            if (topControl != null)
            {
                if (columnsHeading != null)
                {
                    columnsHeading.Left = ThemeColors.S(16);
                    columnsHeading.Top = topControl.Bottom + ThemeColors.S(16);
                    columnsHeading.Width = Width - ThemeColors.S(32);
                }
                columnTop = topOrigin + ColumnsTopOffset();
                foreach (ColumnPanel col in columns) col.Top = columnTop;
            }
            UpdateColumnHeight();
        }

        public void AddColumn(ColumnPanel col)
        {
            col.Left = ThemeColors.S(16) + columns.Count * (col.Width + ThemeColors.S(16));
            col.Top = columnTop;
            columns.Add(col);
            Controls.Add(col);
            col.SizeChanged += (s, e) => UpdateColumnHeight();
            col.VisibleChanged += (s, e) => UpdateColumnHeight();
            UpdateColumnHeight();
        }

        internal Label SetColumnsHeading(string text)
        {
            if (columns.Count != 0) throw new InvalidOperationException("Set the columns heading before adding columns.");
            if (columnsHeading == null)
            {
                columnsHeading = new Label
                {
                    Font = ThemeColors.F("Segoe UI Semibold", 9.25f),
                    ForeColor = ThemeColors.CText,
                    BackColor = ThemeColors.CCard,
                    Height = ThemeColors.S(22),
                    TextAlign = ContentAlignment.MiddleLeft
                };
                Controls.Add(columnsHeading);
            }
            columnsHeading.Text = text;
            LayoutColumnsArea();
            return columnsHeading;
        }

        internal void SetTopControl(Control control, int height)
        {
            if (columns.Count != 0) throw new InvalidOperationException("Add the top control before the columns.");
            control.Left = ThemeColors.S(16);
            control.Top = columnTop;
            control.Width = Width - ThemeColors.S(32);
            control.Height = height;
            Controls.Add(control);
            topControl = control;
            topOrigin = columnTop;
            LayoutColumnsArea();
            control.SizeChanged += (s, e) => LayoutColumnsArea();
        }

        internal void SetBottomControl(Control control)
        {
            if (bottomControl != null) throw new InvalidOperationException("Only one bottom control can be attached.");
            bottomControl = control;
            control.Left = ThemeColors.S(16);
            Controls.Add(control);
            control.SizeChanged += (s, e) => UpdateColumnHeight();
            UpdateColumnHeight();
        }

        private void UpdateColumnHeight()
        {
            int maxH = 0;
            foreach (ColumnPanel c in columns)
            {
                if (c.Visible && c.Height > maxH) maxH = c.Height;
            }
            if (bottomControl != null)
            {
                bottomControl.Top = columnTop + maxH + ThemeColors.S(16);
                Height = bottomControl.Bottom + ThemeColors.S(8);
            }
            else Height = columnTop + maxH + ThemeColors.S(8);
            Invalidate();
        }

        protected override void OnEnabledChanged(EventArgs e)
        {
            base.OnEnabledChanged(e);
            if (columnsHeading != null)
                columnsHeading.ForeColor = Enabled ? ThemeColors.CText : ThemeColors.Tint(ThemeColors.CSub, 160);
            Invalidate();
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            if (columnsHeading != null && topControl != null)
                using (Pen divider = new Pen(ThemeColors.Dim(ThemeColors.CBorder, Enabled)))
                    e.Graphics.DrawLine(divider, ThemeColors.S(16), topControl.Bottom + ThemeColors.S(8),
                        Width - ThemeColors.S(16), topControl.Bottom + ThemeColors.S(8));
            if (bottomControl != null)
                using (Pen divider = new Pen(ThemeColors.Dim(ThemeColors.CBorder, Enabled)))
                    e.Graphics.DrawLine(divider, ThemeColors.S(16), bottomControl.Top - ThemeColors.S(8),
                        Width - ThemeColors.S(16), bottomControl.Top - ThemeColors.S(8));
        }
    }
}
