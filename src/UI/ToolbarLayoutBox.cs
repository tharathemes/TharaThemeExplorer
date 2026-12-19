using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using TharaThemeExplorer.Core;

namespace TharaThemeExplorer.UI
{
    internal sealed class ToolbarLayoutBox : Control
    {
        private readonly ToolbarLayoutState layout;
        private readonly string[] headings = { "Left", "Middle", "Right" };
        private readonly string[] names = { "Copy", "Paste", "Cut", "Delete", "Rename", "Refresh", "New folder", "Selection", "View mode",
            "Back", "Forward", "History arrow", "Up button", "Address bar", "Search box" };
        private static readonly Font headingFont = ThemeColors.F("Segoe UI Semibold", 9f);
        private static readonly Font itemFont = ThemeColors.F("Segoe UI", 8.25f);
        private static readonly Cursor grabCursor = Cursors.Hand;
        private static readonly Cursor grabbingCursor = Cursors.SizeAll;
        private int selected = -1, candidate = -1, targetPosition = -1, targetItem = -1;
        private int hoveredAdd = -1, pressedAdd = -1;
        private int hoveredRemove = -1, pressedRemove = -1;
        private bool dragging, targetAfter;
        private Point downPoint;
        private ContextMenuStrip spacerMenu;
        private int spacerMenuTarget = -1;

        private bool CanAddSpacer()
        {
            return Enabled && (layout.SpacerEnabled & ToolbarConfig.SpacerMask) != ToolbarConfig.SpacerMask;
        }

        private string ItemName(int id)
        {
            if (ToolbarLayoutState.IsSpacer(id)) return "Space";
            return id >= 0 && id < names.Length ? names[id] : "";
        }

        private void UpdatePointer(Point point)
        {
            if (candidate >= 0) { Cursor = grabbingCursor; return; }
            if (!Enabled) { Cursor = Cursors.Default; return; }
            if ((AddButtonAt(point) >= 0 && CanAddSpacer()) || RemoveButtonAt(point) >= 0)
            {
                Cursor = Cursors.Hand;
                return;
            }
            bool after;
            Cursor = ItemAt(point, PositionAt(point), out after) >= 0 ? grabCursor : Cursors.Default;
        }

        internal ToolbarLayoutBox(ToolbarLayoutState state)
        {
            layout = state;
            SetStyle(ControlStyles.UserPaint | ControlStyles.ResizeRedraw | ControlStyles.Selectable |
                     ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);
            BackColor = ThemeColors.CCard;
            UpdateHeight();
            TabStop = true;
            AccessibleRole = AccessibleRole.Grouping;
            AccessibleName = "Navigation bar command layout";
            AccessibleDescription = "Drag commands, space containers, Back and Forward between Left, Middle and Right. Use + to add a space container. History stays before Up; other Explorer controls are fixed.";
            layout.Changed += LayoutChanged;
        }

        private void LayoutChanged(object sender, EventArgs e)
        {
            if (selected >= 0 && !layout.IsMovableVisible(selected)) selected = -1;
            UpdateHeight();
            Invalidate();
        }
        private void UpdateHeight()
        {
            int rows = 3;
            for (int position = 0; position < 3; ++position)
                rows = Math.Max(rows, (layout.DisplayItems(position).Length + 2) / 3);
            Height = ThemeColors.S(37 + rows * 34 + 9);
        }
        protected override void Dispose(bool disposing)
        {
            if (disposing)
            {
                layout.Changed -= LayoutChanged;
                if (spacerMenu != null && !spacerMenu.IsDisposed) spacerMenu.Dispose();
            }
            base.Dispose(disposing);
        }
        private Rectangle Area(int position)
        {
            int left = position * Width / 3;
            int right = (position + 1) * Width / 3;
            return new Rectangle(left, 0, right - left, Height);
        }
        private Rectangle AddButtonRect(int position)
        {
            Rectangle area = Area(position);
            int size = ThemeColors.S(20);
            return new Rectangle(area.Right - ThemeColors.S(27), ThemeColors.S(5), size, size);
        }
        private Rectangle RemoveSpacerRect(Rectangle rect)
        {
            return new Rectangle(rect.Right - ThemeColors.S(19), rect.Top + ThemeColors.S(4),
                ThemeColors.S(15), Math.Max(1, rect.Height - ThemeColors.S(8)));
        }
        private int AddButtonAt(Point point)
        {
            for (int pos = 0; pos < 3; ++pos)
                if (AddButtonRect(pos).Contains(point)) return pos;
            return -1;
        }
        private int RemoveButtonAt(Point point)
        {
            int position = PositionAt(point);
            if (position < 0) return -1;
            int[] items = layout.DisplayItems(position);
            for (int i = 0; i < items.Length; ++i)
            {
                if (!ToolbarLayoutState.IsSpacer(items[i])) continue;
                if (RemoveSpacerRect(ItemRect(position, i)).Contains(point)) return items[i];
            }
            return -1;
        }
        private Rectangle ItemRect(int position, int index)
        {
            Rectangle area = Area(position);
            int margin = ThemeColors.S(9), gap = ThemeColors.S(5), height = ThemeColors.S(27);
            int width = Math.Max(1, (area.Width - 2 * margin - 2 * gap) / 3);
            return new Rectangle(area.Left + margin + (index % 3) * (width + gap),
                ThemeColors.S(37) + (index / 3) * ThemeColors.S(34), width, height);
        }
        private int ItemAt(Point point, int position, out bool after)
        {
            after = false;
            if (position < 0) return -1;
            int[] items = layout.DisplayItems(position);
            for (int i = 0; i < items.Length; ++i)
            {
                Rectangle rect = ItemRect(position, i);
                if (rect.Contains(point) && ToolbarLayoutState.IsMovableItem(items[i]))
                { after = point.X >= rect.Left + rect.Width / 2; return items[i]; }
            }
            return -1;
        }
        private int DropTargetAt(Point point, int position, out bool after)
        {
            int item = ItemAt(point, position, out after);
            if (item >= 0) return item;
            if (position == 0)
            {
                int[] items = layout.DisplayItems(0);
                for (int i = 0; i < items.Length; ++i)
                {
                    if (items[i] != ToolbarLayoutState.History && items[i] != ToolbarLayoutState.Up) continue;
                    if (ItemRect(0, i).Contains(point))
                    {
                        after = false;
                        return ToolbarLayoutState.History;
                    }
                }
            }
            return -1;
        }
        private int PositionAt(Point point)
        {
            if (!ClientRectangle.Contains(point) || point.Y < ThemeColors.S(28)) return -1;
            return Math.Min(2, point.X * 3 / Math.Max(1, Width));
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.Clear(ThemeColors.CCard);
            Rectangle border = new Rectangle(0, 0, Width - 1, Height - 1);
            using (GraphicsPath shape = ThemeColors.RoundRect(border, ThemeColors.S(9)))
            {
                using (SolidBrush bg = new SolidBrush(ThemeColors.Dim(ThemeColors.CTile, Enabled))) g.FillPath(bg, shape);
                using (Pen pen = new Pen(ThemeColors.CTileBorder)) g.DrawPath(pen, shape);
            }
            using (Pen divider = new Pen(ThemeColors.CBorder))
            {
                for (int i = 1; i < 3; ++i) g.DrawLine(divider, i * Width / 3, ThemeColors.S(1), i * Width / 3, Height - ThemeColors.S(2));
                g.DrawLine(divider, ThemeColors.S(1), ThemeColors.S(30), Width - ThemeColors.S(2), ThemeColors.S(30));
            }
            if (dragging && targetPosition >= 0)
            {
                Rectangle hover = Area(targetPosition);
                hover.Inflate(-ThemeColors.S(3), -ThemeColors.S(3));
                hover.Y += ThemeColors.S(28); hover.Height -= ThemeColors.S(28);
                using (SolidBrush highlight = new SolidBrush(Color.FromArgb(25, ThemeColors.Accent))) g.FillRectangle(highlight, hover);
            }
            bool canAdd = CanAddSpacer();
            for (int position = 0; position < 3; ++position)
            {
                Rectangle area = Area(position);
                Rectangle heading = new Rectangle(area.Left + ThemeColors.S(28), ThemeColors.S(4), area.Width - ThemeColors.S(56), ThemeColors.S(23));
                TextRenderer.DrawText(g, headings[position], headingFont, heading, ThemeColors.Dim(ThemeColors.CText, Enabled),
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding);
                Rectangle addRect = AddButtonRect(position);
                bool addActive = canAdd && (hoveredAdd == position || pressedAdd == position);
                using (GraphicsPath addShape = ThemeColors.RoundRect(addRect, ThemeColors.S(5)))
                {
                    Color addFill = addActive ? ThemeColors.Tint(ThemeColors.Accent, pressedAdd == position ? 42 : 24) :
                        ThemeColors.Dim(ThemeColors.CCard, Enabled);
                    using (SolidBrush bg = new SolidBrush(addFill)) g.FillPath(bg, addShape);
                    using (Pen edge = new Pen(addActive ? ThemeColors.Accent : ThemeColors.Dim(ThemeColors.CTileBorder, Enabled)))
                        g.DrawPath(edge, addShape);
                }
                int cx = addRect.Left + addRect.Width / 2, cy = addRect.Top + addRect.Height / 2;
                int arm = ThemeColors.S(4);
                using (Pen plus = new Pen(ThemeColors.Dim(addActive ? ThemeColors.Accent : ThemeColors.CText, canAdd), Math.Max(1.5f, ThemeColors.S(15) / 10f)))
                {
                    g.DrawLine(plus, cx - arm, cy, cx + arm, cy);
                    g.DrawLine(plus, cx, cy - arm, cx, cy + arm);
                }

                int[] items = layout.DisplayItems(position);
                for (int i = 0; i < items.Length; ++i)
                {
                    Rectangle rect = ItemRect(position, i);
                    bool spacer = ToolbarLayoutState.IsSpacer(items[i]);
                    bool movable = ToolbarLayoutState.IsMovableItem(items[i]);
                    bool isSelected = Focused && selected == items[i];
                    using (GraphicsPath chip = ThemeColors.RoundRect(rect, ThemeColors.S(6)))
                    {
                        Color fill = (spacer || !movable) ? ThemeColors.Dim(ThemeColors.CTile, Enabled) : ThemeColors.Dim(ThemeColors.CCard, Enabled);
                        using (SolidBrush bg = new SolidBrush(fill)) g.FillPath(bg, chip);
                        Color strokeColor = isSelected ? ThemeColors.Accent
                            : (spacer ? ThemeColors.Dim(ThemeColors.CSub, Enabled)
                                      : (movable ? ThemeColors.Dim(ThemeColors.Tint(ThemeColors.Accent, 85), Enabled)
                                                 : ThemeColors.Dim(ThemeColors.CTileBorder, Enabled)));
                        using (Pen stroke = new Pen(strokeColor))
                        {
                            if (spacer) stroke.DashStyle = DashStyle.Dash;
                            g.DrawPath(stroke, chip);
                        }
                    }
                    if (movable)
                    {
                        using (SolidBrush grip = new SolidBrush(ThemeColors.Dim(ThemeColors.Tint(ThemeColors.Accent, 185), Enabled)))
                            for (int x = 0; x < 2; ++x) for (int y = 0; y < 3; ++y)
                                g.FillEllipse(grip, rect.Left + ThemeColors.S(7 + x * 3), rect.Top + ThemeColors.S(8 + y * 4), ThemeColors.S(2), ThemeColors.S(2));
                    }
                    else if (!spacer)
                    {
                        TextRenderer.DrawText(g, ThemeColors.Glyph(0xE72E), ThemeColors.IconFont(7.25f),
                            new Rectangle(rect.Left + ThemeColors.S(5), rect.Top, ThemeColors.S(14), rect.Height),
                            ThemeColors.Dim(ThemeColors.CSub, Enabled),
                            TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                    }
                    int inset = ThemeColors.S(spacer ? 8 : 20);
                    int rightPad = spacer ? ThemeColors.S(21) : ThemeColors.S(4);
                    Rectangle text = new Rectangle(rect.Left + inset, rect.Top, Math.Max(1, rect.Width - inset - rightPad), rect.Height);
                    Color textColor = (spacer || !movable) ? ThemeColors.Dim(ThemeColors.CSub, Enabled) : ThemeColors.Dim(ThemeColors.CText, Enabled);
                    TextRenderer.DrawText(g, ItemName(items[i]), itemFont, text, textColor,
                        TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.EndEllipsis | TextFormatFlags.SingleLine);
                    if (spacer)
                    {
                        Rectangle rm = RemoveSpacerRect(rect);
                        bool rmHot = Enabled && (hoveredRemove == items[i] || pressedRemove == items[i]);
                        int rcx = rm.Left + rm.Width / 2, rcy = rm.Top + rm.Height / 2;
                        int half = ThemeColors.S(3);
                        using (Pen cross = new Pen(ThemeColors.Dim(rmHot ? ThemeColors.Accent : ThemeColors.CSub, Enabled), Math.Max(1.3f, ThemeColors.S(13) / 10f)))
                        {
                            g.DrawLine(cross, rcx - half, rcy - half, rcx + half, rcy + half);
                            g.DrawLine(cross, rcx - half, rcy + half, rcx + half, rcy - half);
                        }
                    }
                    if (dragging && items[i] == targetItem && targetItem != candidate)
                    {
                        int x = targetAfter ? rect.Right + ThemeColors.S(2) : rect.Left - ThemeColors.S(2);
                        using (Pen mark = new Pen(ThemeColors.Accent, Math.Max(1, ThemeColors.S(2))))
                            g.DrawLine(mark, x, rect.Top + ThemeColors.S(3), x, rect.Bottom - ThemeColors.S(3));
                    }
                }
            }
        }
        private void ShowSpacerMenu(int id, Point location)
        {
            if (spacerMenu == null || spacerMenu.IsDisposed)
            {
                spacerMenu = FluentMenus.Create();
                FluentMenus.AddItem(spacerMenu, "Remove space container", 0xE74D, delegate
                {
                    if (spacerMenuTarget >= ToolbarLayoutState.SpacerBase) layout.RemoveSpacer(spacerMenuTarget);
                });
            }
            spacerMenuTarget = id;
            FluentMenus.RefreshMenuTheme(spacerMenu);
            spacerMenu.Show(this, location);
        }
        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            if (!Enabled) return;
            if (e.Button == MouseButtons.Right)
            {
                bool unused;
                int hit = ItemAt(e.Location, PositionAt(e.Location), out unused);
                if (ToolbarLayoutState.IsSpacer(hit))
                {
                    Focus(); selected = hit; Invalidate();
                    ShowSpacerMenu(hit, e.Location);
                }
                return;
            }
            if (e.Button != MouseButtons.Left) return;
            int addPos = AddButtonAt(e.Location);
            if (addPos >= 0 && CanAddSpacer())
            {
                Focus(); pressedAdd = addPos; Capture = true; Invalidate();
                return;
            }
            int removeId = RemoveButtonAt(e.Location);
            if (removeId >= 0)
            {
                Focus(); pressedRemove = removeId; Capture = true; Invalidate();
                return;
            }
            bool after;
            int item = ItemAt(e.Location, PositionAt(e.Location), out after);
            if (item < 0) return;
            Focus(); selected = candidate = item; downPoint = e.Location;
            Capture = true; UpdatePointer(e.Location); Invalidate();
        }
        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            int nextAdd = candidate < 0 && Enabled ? AddButtonAt(e.Location) : -1;
            int nextRemove = candidate < 0 && Enabled ? RemoveButtonAt(e.Location) : -1;
            if (nextAdd != hoveredAdd || nextRemove != hoveredRemove)
            {
                hoveredAdd = nextAdd; hoveredRemove = nextRemove;
                Invalidate();
            }
            UpdatePointer(e.Location);
            if (candidate < 0 || (e.Button & MouseButtons.Left) == 0) return;
            Size threshold = SystemInformation.DragSize;
            if (!dragging && Math.Abs(e.X - downPoint.X) < threshold.Width / 2 && Math.Abs(e.Y - downPoint.Y) < threshold.Height / 2) return;
            dragging = true;
            targetPosition = PositionAt(e.Location);
            targetItem = DropTargetAt(e.Location, targetPosition, out targetAfter);
            Invalidate();
        }
        protected override void OnMouseUp(MouseEventArgs e)
        {
            if (pressedAdd >= 0)
            {
                int addPos = pressedAdd;
                pressedAdd = -1; Capture = false;
                if (AddButtonAt(e.Location) == addPos && CanAddSpacer())
                {
                    int added = layout.AddSpacer(addPos);
                    if (added >= 0) selected = added;
                }
                UpdatePointer(e.Location); Invalidate();
                base.OnMouseUp(e);
                return;
            }
            if (pressedRemove >= 0)
            {
                int removeId = pressedRemove;
                pressedRemove = -1; Capture = false;
                if (RemoveButtonAt(e.Location) == removeId) layout.RemoveSpacer(removeId);
                UpdatePointer(e.Location); Invalidate();
                base.OnMouseUp(e);
                return;
            }
            int source = candidate;
            int position = dragging ? PositionAt(e.Location) : -1;
            bool after;
            int target = DropTargetAt(e.Location, position, out after);
            candidate = targetPosition = targetItem = -1; dragging = false; UpdatePointer(e.Location);
            Capture = false; Invalidate();
            if (source >= 0 && position >= 0) layout.Move(source, position, target, after);
            base.OnMouseUp(e);
        }
        protected override void OnMouseCaptureChanged(EventArgs e)
        {
            if (!Capture && (candidate >= 0 || pressedAdd >= 0 || pressedRemove >= 0))
            {
                candidate = targetPosition = targetItem = pressedAdd = pressedRemove = -1; dragging = false;
                UpdatePointer(PointToClient(System.Windows.Forms.Cursor.Position)); Invalidate();
            }
            base.OnMouseCaptureChanged(e);
        }
        protected override void OnMouseLeave(EventArgs e)
        {
            if (hoveredAdd >= 0 || hoveredRemove >= 0) { hoveredAdd = -1; hoveredRemove = -1; Invalidate(); }
            if (candidate < 0) Cursor = Cursors.Default;
            base.OnMouseLeave(e);
        }
        protected override void OnEnabledChanged(EventArgs e)
        {
            if (!Enabled) { hoveredAdd = hoveredRemove = pressedAdd = pressedRemove = -1; Cursor = Cursors.Default; }
            base.OnEnabledChanged(e);
        }
        protected override void OnGotFocus(EventArgs e) { base.OnGotFocus(e); Invalidate(); }
        protected override void OnLostFocus(EventArgs e) { base.OnLostFocus(e); Invalidate(); }
        protected override bool IsInputKey(Keys keyData)
        {
            if ((keyData & Keys.Control) != 0) return true;
            return base.IsInputKey(keyData);
        }
        protected override void OnKeyDown(KeyEventArgs e)
        {
            if (selected >= 0 && (e.KeyCode == Keys.Delete || e.KeyCode == Keys.Back) && ToolbarLayoutState.IsSpacer(selected))
            {
                if (layout.RemoveSpacer(selected)) e.Handled = true;
            }
            else if (selected >= 0 && e.Control)
            {
                int position = layout.Position(selected);
                if (e.KeyCode == Keys.Left || e.KeyCode == Keys.Right)
                {
                    int next = position + (e.KeyCode == Keys.Left ? -1 : 1);
                    if (next >= 0 && next <= 2) layout.Move(selected, next, -1, false);
                    e.Handled = true;
                }
                else if (e.KeyCode == Keys.Up || e.KeyCode == Keys.Down)
                {
                    int[] items = Array.FindAll(layout.DisplayItems(position), item => ToolbarLayoutState.IsMovableItem(item));
                    int index = Array.IndexOf(items, selected);
                    int next = index + (e.KeyCode == Keys.Up ? -1 : 1);
                    if (index >= 0 && next >= 0 && next < items.Length)
                        layout.Move(selected, position, items[next], e.KeyCode == Keys.Down);
                    e.Handled = true;
                }
            }
            base.OnKeyDown(e);
        }
    }
}
