using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Windows.Forms;
using TharaThemeExplorer.Core;
using TharaThemeExplorer.UI;

namespace TharaThemeExplorer
{
    public partial class Program
    {
        public partial class OptionsDialog
        {
            private readonly ToggleSwitch[] upOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] searchOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] addressOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] backOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] forwardOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] historyOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] captionLeftOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] tallNavOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] detailsBottomOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] navGlassOptions = new ToggleSwitch[2];
            private readonly ToggleSwitch[] toolbarAltBackground = new ToggleSwitch[2];
            private readonly ToggleSwitch[,] toolbarEnabled = new ToggleSwitch[2, ToolbarConfig.Count];
            private readonly PillButton[,] toolbarIconButtons = new PillButton[2, ToolbarConfig.Count];
            private ToolbarConfig toolbarInitial;
            private readonly string[] toolbarIcons = new string[ToolbarConfig.Count];
            private ToolbarLayoutState toolbarLayout;
            private int toolbarIconColor = -1;
            private CommandColorBox toolbarColorBox;
            private ContextMenuStrip toolbarIconMenu;
            private ContextMenuStrip toolbarColorMenu;
            private int toolbarIconMenuIndex;
            private PillButton extensionAction;
            private StatusBadge extensionStatusBadge;
            private Panel extensionHeaderHost;
            private Card advanceExtensionCard, advanceControlCard;
            private CustomNavBarPreview customNavBarPreview;
            private bool previewRelayoutBusy;
            private LayoutNoticeBanner advanceLayoutNoticeBanner;
            private bool showAdvanceLayoutNotice;
            private ColumnsCard advanceToolbarCard;
            private readonly System.Collections.Generic.List<Control> classicCommandControls = new System.Collections.Generic.List<Control>();
            private bool extensionRegistered, extensionReady, extensionRestartPending;
            private int navigationInitial;
            private DateTime navigationCheckAfter;
            private string pendingNavigationError;
            private DateTime firstNavigationError;
            private string shownNavigationError, priorFooter;
            private Color priorFooterColor;

            private void LoadNavigationSettings()
            {
                toolbarInitial = ToolbarConfig.Read();
                Array.Copy(toolbarInitial.Icons, toolbarIcons, ToolbarConfig.Count);
                toolbarLayout = new ToolbarLayoutState(toolbarInitial);
                toolbarIconColor = toolbarInitial.IconColor;
            }

            private bool IsWin7LayoutSelected()
            {
                return ShellHelper.IsWin11 ? (thumbStyle == null || thumbStyle.SelectedIndex == 0)
                                           : (w7on10 != null && w7on10.Checked);
            }

            private bool IsClassicOrRibbonLayoutSelected()
            {
                return !ShellHelper.IsWin11 || thumbStyle == null || thumbStyle.SelectedIndex <= 1;
            }

            private static int CommandGlyphCode(int index)
            {
                switch (index)
                {
                    case 0: return 0xE8C8; // Copy
                    case 1: return 0xE77F; // Paste
                    case 2: return 0xE8C6; // Cut
                    case 3: return 0xE74D; // Delete
                    case 4: return 0xE8AC; // Rename
                    case 5: return 0xE72C; // Refresh
                    case 6: return 0xE8F4; // New folder
                    case 7: return 0xE762; // Select / Invert
                    case 8: return 0xE8A9; // View mode
                    default: return 0xE8B7;
                }
            }

            private void RefreshToolbarIconButtons()
            {
                Color tint = toolbarIconColor < 0 ? Color.Empty : ColorTranslator.FromWin32(toolbarIconColor);
                for (int tab = 0; tab < 2; tab++)
                {
                    for (int i = 0; i < ToolbarConfig.Count; i++)
                    {
                        PillButton btn = toolbarIconButtons[tab, i];
                        if (btn == null || btn.IsDisposed) continue;
                        Image thumb = FluentMenus.LoadIconThumbnail(toolbarIcons[i]);
                        btn.IconImage = thumb;
                        btn.Text = ThemeColors.Glyph(CommandGlyphCode(i));
                        btn.IconColor = thumb != null ? Color.Empty : tint;
                        btn.Invalidate();
                    }
                }
                FluentMenus.RefreshMenuTheme(toolbarColorMenu);
                UpdateNavBarPreview();
            }

            private ColumnsCard BuildToolbarCard(bool win11)
            {
                int tab = win11 ? 1 : 0;
                ColumnsCard card = new ColumnsCard(ThemeColors.Glyph(0xE8A7), "Custom Navigation bar",
                    "Drag commands, spaces, Back and Forward between Left, Middle and Right. History stays before Up.", ThemeColors.Accent, 1008);
                Panel altControl = new Panel { Width = ThemeColors.S(294), Height = ThemeColors.S(28), BackColor = ThemeColors.CCard };
                altControl.Paint += delegate(object sender, PaintEventArgs e)
                {
                    e.Graphics.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
                    Color lblC = altControl.Enabled ? ThemeColors.CText : ThemeColors.Tint(ThemeColors.CSub, 160);
                    TextRenderer.DrawText(e.Graphics, "Custom color", ThemeColors.F("Segoe UI", 9f),
                        new Rectangle(0, 0, ThemeColors.S(82), altControl.Height), lblC,
                        TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                    using (Pen pen = new Pen(ThemeColors.Dim(ThemeColors.CBorder, altControl.Enabled)))
                        e.Graphics.DrawLine(pen, ThemeColors.S(118), ThemeColors.S(3), ThemeColors.S(118), ThemeColors.S(25));
                    TextRenderer.DrawText(e.Graphics, "Hover highlight", ThemeColors.F("Segoe UI", 9f),
                        new Rectangle(ThemeColors.S(128), 0, ThemeColors.S(102), altControl.Height), lblC,
                        TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                };
                toolbarColorBox = new CommandColorBox { Left = ThemeColors.S(84), Top = ThemeColors.S(2), ColorValue = toolbarIconColor };
                toolbarColorBox.ColorPickRequested += (s, e) => ChooseToolbarColor();
                ContextMenuStrip colorMenu = FluentMenus.Create();
                FluentMenus.AddItem(colorMenu, "Use theme color", 0xE777, delegate { SetToolbarColor(-1); });
                toolbarColorMenu = colorMenu;
                toolbarColorBox.ContextMenuStrip = colorMenu;
                Disposed += delegate { colorMenu.Dispose(); };
                tip.SetToolTip(toolbarColorBox, "Change built-in icon color. Right-click to restore the theme color; custom .ico files keep their colors.");
                toolbarAltBackground[tab] = CreateToggle(toolbarInitial.AltBackground);
                toolbarAltBackground[tab].AccessibleName = "Hover highlight: use the folder hover highlight";
                toolbarAltBackground[tab].Left = ThemeColors.S(236);
                toolbarAltBackground[tab].Top = ThemeColors.S(3);
                altControl.Controls.Add(toolbarColorBox);
                altControl.Controls.Add(toolbarAltBackground[tab]);
                altControl.EnabledChanged += delegate { altControl.Invalidate(); };
                card.SetHeaderControl(altControl);
                classicCommandControls.Add(altControl);
                tip.SetToolTip(toolbarAltBackground[tab], "Use the folder hover highlight behind command icons.");
                toolbarAltBackground[tab].CheckedChanged += (s, e) => UpdateNavBarPreview();
                CustomNavBarPreview barPreview = new CustomNavBarPreview(toolbarLayout);
                customNavBarPreview = barPreview;
                ToolbarLayoutBox layoutBox = new ToolbarLayoutBox(toolbarLayout);
                int innerW = ThemeColors.S(976);
                Panel topHost = new Panel { Width = innerW, BackColor = ThemeColors.CCard };
                barPreview.Left = 0;
                barPreview.Top = 0;
                barPreview.Width = innerW;
                layoutBox.Left = 0;
                layoutBox.Top = barPreview.Bottom + ThemeColors.S(10);
                layoutBox.Width = innerW;
                topHost.Height = layoutBox.Bottom;
                topHost.Controls.Add(barPreview);
                topHost.Controls.Add(layoutBox);
                layoutBox.SizeChanged += (s, e) => topHost.Height = layoutBox.Bottom;
                card.SetTopControl(topHost, topHost.Height);
                Control customHeading = card.SetColumnsHeading("Custom commands");
                classicCommandControls.Add(topHost);
                classicCommandControls.Add(customHeading);
                tip.SetToolTip(layoutBox, "Drag items between sections. Click + to add a space, × to remove it.");
                toolbarLayout.Changed += (s, e) =>
                {
                    UpdateNavBarPreview();
                    UpdateDirty();
                };
                for (int column = 0; column < 3; ++column)
                {
                    ColumnPanel panel = new ColumnPanel("", "", 314);
                    for (int slot = 0; slot < 3; ++slot)
                    {
                        int index = column * 3 + slot;
                        int capturedIndex = index;
                        string name = ToolbarConfig.Labels[index];
                        ToggleSwitch enabled = CreateToggle((toolbarInitial.Enabled & (1 << index)) != 0);
                        enabled.AccessibleName = "Show " + name + " on navigation bar";
                        enabled.CheckedChanged += (s, e) => toolbarLayout.SetEnabled(capturedIndex, enabled.Checked);
                        PillButton icon = new PillButton(ThemeColors.Glyph(CommandGlyphCode(index)), false, 28)
                        {
                            Height = ThemeColors.S(28), IconOnly = true, IconSize = 9.5f,
                            AccessibleName = "Change icon for " + name
                        };
                        icon.Click += (s, e) => ChooseToolbarIcon(capturedIndex, icon);
                        tip.SetToolTip(icon, "Choose a custom .ico file or restore the default icon");
                        toolbarEnabled[tab, index] = enabled;
                        toolbarIconButtons[tab, index] = icon;
                        panel.Tile(name, enabled, icon, null, ThemeColors.Glyph(CommandGlyphCode(index)),
                            () => toolbarInitial != null && (((toolbarInitial.Enabled & (1 << capturedIndex)) != 0) != enabled.Checked ||
                                !string.Equals(toolbarInitial.Icons[capturedIndex], toolbarIcons[capturedIndex], StringComparison.OrdinalIgnoreCase)));
                    }
                    card.AddColumn(panel);
                    classicCommandControls.Add(panel);
                }
                RefreshToolbarIconButtons();
                upOptions[tab] = CreateToggle((navigationInitial & NavigationStyle.HideUp) != 0);
                upOptions[tab].AccessibleName = "Hide Up button";
                searchOptions[tab] = CreateToggle((navigationInitial & NavigationStyle.HideSearch) != 0);
                searchOptions[tab].AccessibleName = "Hide Search box";
                addressOptions[tab] = CreateToggle((navigationInitial & NavigationStyle.HideAddress) != 0);
                addressOptions[tab].AccessibleName = "Hide Address Bar";
                backOptions[tab] = CreateToggle((navigationInitial & NavigationStyle.HideBack) != 0);
                forwardOptions[tab] = CreateToggle((navigationInitial & NavigationStyle.HideForward) != 0);
                historyOptions[tab] = CreateToggle((navigationInitial & NavigationStyle.HideHistory) != 0);
                backOptions[tab].AccessibleName = "Hide Back";
                forwardOptions[tab].AccessibleName = "Hide Forward";
                historyOptions[tab].AccessibleName = "Hide history arrow";
                Panel bottom = new Panel { Width = ThemeColors.S(976), BackColor = ThemeColors.CCard };
                Label nativeHeading = new Label
                {
                    Text = "Native commands",
                    Font = ThemeColors.F("Segoe UI Semibold", 9.25f),
                    ForeColor = ThemeColors.CText,
                    BackColor = ThemeColors.CCard,
                    Left = 0,
                    Top = 0,
                    Width = ThemeColors.S(320),
                    Height = ThemeColors.S(22),
                    TextAlign = ContentAlignment.MiddleLeft
                };
                ColumnPanel up = new ColumnPanel("", "", 314) { Left = 0, Top = ThemeColors.S(28) };
                ColumnPanel address = new ColumnPanel("", "", 314) { Left = ThemeColors.S(330), Top = ThemeColors.S(28) };
                ColumnPanel search = new ColumnPanel("", "", 314) { Left = ThemeColors.S(660), Top = ThemeColors.S(28) };
                up.Tile("Hide Up (parent folder) button", upOptions[tab], null, null, ThemeColors.Glyph(0xE74A),
                    () => ((navigationInitial & NavigationStyle.HideUp) != 0) != upOptions[tab].Checked);
                up.Tile("Hide Back", backOptions[tab], null, null, ThemeColors.Glyph(0xE72B),
                    () => ((navigationInitial & NavigationStyle.HideBack) != 0) != backOptions[tab].Checked);
                address.Tile("Hide Address Bar", addressOptions[tab], null, null, ThemeColors.Glyph(0xE8B7),
                    () => ((navigationInitial & NavigationStyle.HideAddress) != 0) != addressOptions[tab].Checked);
                address.Tile("Hide Forward", forwardOptions[tab], null, null, ThemeColors.Glyph(0xE72A),
                    () => ((navigationInitial & NavigationStyle.HideForward) != 0) != forwardOptions[tab].Checked);
                search.Tile("Hide Search box", searchOptions[tab], null, null, ThemeColors.Glyph(0xE721),
                    () => ((navigationInitial & NavigationStyle.HideSearch) != 0) != searchOptions[tab].Checked);
                search.Tile("Hide history arrow", historyOptions[tab], null, null, ThemeColors.Glyph(0xE81C),
                    () => ((navigationInitial & NavigationStyle.HideHistory) != 0) != historyOptions[tab].Checked);
                bottom.Height = Math.Max(ThemeColors.S(136), ThemeColors.S(28) + up.Height);
                bottom.Controls.Add(nativeHeading); bottom.Controls.Add(up); bottom.Controls.Add(address); bottom.Controls.Add(search);
                tip.SetToolTip(upOptions[tab], "Hide the Up arrow. Alt+Up still opens the parent folder.");
                tip.SetToolTip(addressOptions[tab], "Hide the address field in File Explorer.");
                tip.SetToolTip(backOptions[tab], "Hide Explorer's original Back button in supported classic layouts.");
                tip.SetToolTip(forwardOptions[tab], "Hide Explorer's original Forward button in supported classic layouts.");
                tip.SetToolTip(historyOptions[tab], "Hide Explorer's original history arrow in supported classic layouts.");
                toolbarLayout.SetNativeHidden(ToolbarLayoutState.Back, backOptions[tab].Checked);
                toolbarLayout.SetNativeHidden(ToolbarLayoutState.Forward, forwardOptions[tab].Checked);
                toolbarLayout.SetNativeHidden(ToolbarLayoutState.History, historyOptions[tab].Checked);
                toolbarLayout.SetNativeHidden(ToolbarLayoutState.Up, upOptions[tab].Checked);
                toolbarLayout.SetNativeHidden(ToolbarLayoutState.Address, addressOptions[tab].Checked);
                toolbarLayout.SetNativeHidden(ToolbarLayoutState.Search, searchOptions[tab].Checked);
                backOptions[tab].CheckedChanged += (s, e) => toolbarLayout.SetNativeHidden(ToolbarLayoutState.Back, backOptions[tab].Checked);
                forwardOptions[tab].CheckedChanged += (s, e) => toolbarLayout.SetNativeHidden(ToolbarLayoutState.Forward, forwardOptions[tab].Checked);
                historyOptions[tab].CheckedChanged += (s, e) => toolbarLayout.SetNativeHidden(ToolbarLayoutState.History, historyOptions[tab].Checked);
                upOptions[tab].CheckedChanged += (s, e) => toolbarLayout.SetNativeHidden(ToolbarLayoutState.Up, upOptions[tab].Checked);
                addressOptions[tab].CheckedChanged += (s, e) => toolbarLayout.SetNativeHidden(ToolbarLayoutState.Address, addressOptions[tab].Checked);
                searchOptions[tab].CheckedChanged += (s, e) => toolbarLayout.SetNativeHidden(ToolbarLayoutState.Search, searchOptions[tab].Checked);
                card.SetBottomControl(bottom);
                return card;
            }

            private void SetToolbarColor(int value)
            {
                toolbarIconColor = value;
                if (toolbarColorBox != null) toolbarColorBox.ColorValue = value;
                RefreshToolbarIconButtons();
                UpdateDirty();
            }

            private void ChooseToolbarColor()
            {
                try
                {
                    using (ColorDialog dialog = new ColorDialog { FullOpen = true,
                        Color = toolbarIconColor < 0 ? ThemeColors.CSub : ColorTranslator.FromWin32(toolbarIconColor) })
                        if (dialog.ShowDialog(this) == DialogResult.OK) SetToolbarColor(ColorTranslator.ToWin32(dialog.Color));
                }
                catch (Exception ex)
                {
                    ShellHelper.LogErr("Choosing toolbar icon color", ex);
                    ShellHelper.SaveLog();
                    MessageBox.Show(this, "Could not choose a color: " + ex.Message, ShellHelper.MyName,
                        MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
            }

            private void ChooseToolbarIcon(int index, Control anchor)
            {
                try
                {
                    toolbarIconMenuIndex = index;
                    ContextMenuStrip menu = ToolbarIconMenu();
                    FluentMenus.RefreshMenuTheme(menu);
                    menu.Show(anchor, 0, anchor.Height);
                }
                catch (Exception ex)
                {
                    ShellHelper.LogErr("Opening toolbar icon menu", ex);
                    ShellHelper.SaveLog();
                    DialogResult choice = MessageBox.Show(this,
                        "Choose a custom .ico file?\n\nYes: choose a custom icon\nNo: use the default icon\nCancel: leave it unchanged",
                        ShellHelper.MyName, MessageBoxButtons.YesNoCancel, MessageBoxIcon.Question);
                    if (choice == DialogResult.Yes) ChooseToolbarIconFile(index);
                    else if (choice == DialogResult.No) SetToolbarIcon(index, null);
                }
            }

            private ContextMenuStrip ToolbarIconMenu()
            {
                if (toolbarIconMenu != null && !toolbarIconMenu.IsDisposed) return toolbarIconMenu;
                ContextMenuStrip menu = FluentMenus.Create();
                FluentMenus.AddItem(menu, "Choose .ico file...", 0xE8B7, delegate { ChooseToolbarIconFile(toolbarIconMenuIndex); });
                FluentMenus.AddItem(menu, "Use default icon", 0xE777, delegate { SetToolbarIcon(toolbarIconMenuIndex, null); });
                toolbarIconMenu = menu;
                Disposed += delegate { menu.Dispose(); };
                return menu;
            }

            private void SetToolbarIcon(int index, string path)
            {
                toolbarIcons[index] = CustomNavigation.NormalizeIconPath(path);
                RefreshToolbarIconButtons();
                UpdateDirty();
            }

            private void ChooseToolbarIconFile(int index)
            {
                try
                {
                    using (OpenFileDialog dialog = new OpenFileDialog { Title = "Choose an icon", CheckFileExists = true,
                        Filter = "Icon files (*.ico)|*.ico" })
                    {
                        if (dialog.ShowDialog(this) == DialogResult.OK) SetToolbarIcon(index, dialog.FileName);
                    }
                }
                catch (Exception ex)
                {
                    ShellHelper.LogErr("Choosing toolbar icon", ex);
                    ShellHelper.SaveLog();
                    MessageBox.Show(this, "Could not select the icon: " + ex.Message + "\n\nDetails: " + ShellHelper.LogPath(),
                        ShellHelper.MyName, MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
            }

            private ToolbarConfig ToolbarSelection()
            {
                ToolbarConfig result = new ToolbarConfig();
                int tab = ShellHelper.IsWin11 ? 1 : 0;
                if (toolbarAltBackground[tab] == null) return toolbarInitial == null ? result : toolbarInitial.Clone();
                result.AltBackground = toolbarAltBackground[tab].Checked;
                result.IconColor = toolbarIconColor;
                toolbarLayout.CopyTo(result);
                for (int i = 0; i < ToolbarConfig.Count; ++i)
                {
                    if (toolbarEnabled[tab, i] == null)
                        return toolbarInitial == null ? result : toolbarInitial.Clone();
                    result.Icons[i] = toolbarIcons[i];
                }
                return result;
            }

            private bool ToolbarChanged()
            {
                return toolbarInitial != null && !toolbarInitial.Same(ToolbarSelection());
            }

            private Card BuildExtensionCard()
            {
                Card card = new Card(ThemeColors.Glyph(0xE713), "File Explorer Extension",
                    "This extension is required to add features to Explorer - Click Add to install the extension.", ThemeColors.Accent, 1008);
                card.HideHeaderDivider = true;
                card.Height = ThemeColors.S(68);

                extensionHeaderHost = new Panel { Height = ThemeColors.S(30), BackColor = ThemeColors.CCard };
                extensionStatusBadge = new StatusBadge("Not installed", ThemeColors.CSub) { Neutral = true };
                extensionAction = new PillButton("Add", true, 90) { Height = ThemeColors.S(30) };
                extensionAction.Click += (s, e) =>
                {
                    if (extensionReady && !extensionRestartPending) RemoveNavigationExtension();
                    else AddNavigationExtension();
                };
                extensionHeaderHost.Controls.Add(extensionStatusBadge);
                extensionHeaderHost.Controls.Add(extensionAction);
                UpdateExtensionBadge();
                card.SetHeaderControl(extensionHeaderHost);
                return card;
            }

            private void UpdateExtensionBadge()
            {
                if (extensionStatusBadge == null || extensionAction == null || extensionHeaderHost == null) return;
                NavigationStyle.ExtensionRuntimeInfo info = NavigationStyle.InspectExtensionRuntime(extensionRestartPending);
                Color badgeColor = ThemeColors.CSub;
                bool neutral = false;
                if (info.State == NavigationStyle.ExtensionLoadState.LoadedActive)
                    badgeColor = Color.FromArgb(16, 137, 62);
                else if (info.State == NavigationStyle.ExtensionLoadState.RestartNeeded)
                    badgeColor = Color.FromArgb(202, 80, 16);
                else if (info.State == NavigationStyle.ExtensionLoadState.UpdateNeeded)
                    badgeColor = ThemeColors.Accent;
                else if (info.State == NavigationStyle.ExtensionLoadState.ReadyIdle)
                    badgeColor = ThemeColors.CBlue;
                else
                    neutral = true;

                bool changed = extensionStatusBadge.Text != info.BadgeText ||
                               extensionStatusBadge.Neutral != neutral ||
                               extensionStatusBadge.BadgeColor != badgeColor;
                if (changed)
                {
                    extensionStatusBadge.Text = info.BadgeText;
                    extensionStatusBadge.Neutral = neutral;
                    extensionStatusBadge.BadgeColor = badgeColor;
                    using (Font f = ThemeColors.F("Segoe UI Semibold", 8f))
                        extensionStatusBadge.Width = TextRenderer.MeasureText(info.BadgeText, f).Width + ThemeColors.S(32);
                    extensionStatusBadge.Invalidate();
                }
                tip.SetToolTip(extensionStatusBadge, info.Tooltip);

                int gap = ThemeColors.S(10);
                int totalW = extensionStatusBadge.Width + gap + extensionAction.Width;
                if (extensionHeaderHost.Width != totalW)
                    extensionHeaderHost.Width = totalW;
                Control hostParent = extensionHeaderHost.Parent;
                if (hostParent != null)
                    extensionHeaderHost.Left = hostParent.Width - ThemeColors.S(16) - totalW;
                extensionStatusBadge.Left = 0;
                extensionStatusBadge.Top = (extensionHeaderHost.Height - extensionStatusBadge.Height) / 2;
                extensionAction.Left = extensionStatusBadge.Right + gap;
                extensionAction.Top = 0;
            }

            private sealed class LayoutNoticeBanner : Panel
            {
                private const string Heading = "Windows 7 Command bar required";
                private const string Subheading = "Select the \"Windows 7\" Command bar layout to unlock title bar buttons, tall bar, glass, and custom commands.";
                private static readonly Font headingFont = ThemeColors.F("Segoe UI Semibold", 10.5f);
                private static readonly Font subFont = ThemeColors.F("Segoe UI", 8.5f);

                public LayoutNoticeBanner(int widthPx, EventHandler switchClick)
                {
                    SetStyle(ControlStyles.UserPaint |
                             ControlStyles.ResizeRedraw |
                             ControlStyles.SupportsTransparentBackColor |
                             ControlStyles.AllPaintingInWmPaint |
                             ControlStyles.OptimizedDoubleBuffer, true);
                    Width = ThemeColors.S(widthPx);
                    int headH = TextRenderer.MeasureText(Heading, headingFont, new Size(Width, 200),
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.NoPadding).Height;
                    int subH = TextRenderer.MeasureText(Subheading, subFont, new Size(Width - ThemeColors.S(48), 200),
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.WordBreak | TextFormatFlags.NoPadding).Height;
                    PillButton switchBtn = new PillButton("Switch to Windows 7 layout", true, 210)
                    {
                        Height = ThemeColors.S(30),
                        IconGlyph = ThemeColors.Glyph(59575),
                        IconSize = 9.5f
                    };
                    if (switchClick != null) switchBtn.Click += switchClick;
                    int topPad = ThemeColors.S(12);
                    int subTop = topPad + headH + ThemeColors.S(4);
                    switchBtn.Left = (Width - switchBtn.Width) / 2;
                    switchBtn.Top = subTop + subH + ThemeColors.S(10);
                    Controls.Add(switchBtn);
                    Height = switchBtn.Bottom + ThemeColors.S(14);
                }

                protected override void OnPaint(PaintEventArgs e)
                {
                    Graphics g = e.Graphics;
                    g.SmoothingMode = SmoothingMode.AntiAlias;
                    g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;
                    int radius = ThemeColors.S(12);
                    int hostWidth = Parent != null ? Parent.ClientSize.Width : Width;
                    ThemeColors.FillBodyBackground(g, hostWidth, Left, ClientRectangle);

                    Rectangle cardRect = new Rectangle(0, 0, Width - 1, Height - 1);
                    using (System.Drawing.Drawing2D.GraphicsPath path = ThemeColors.RoundRect(cardRect, radius))
                    {
                        using (SolidBrush bg = new SolidBrush(ThemeColors.Tint(ThemeColors.Accent, ThemeColors.Dark ? 20 : 12)))
                            g.FillPath(bg, path);
                        using (Pen border = new Pen(ThemeColors.Tint(ThemeColors.Accent, 95)))
                            g.DrawPath(border, path);
                    }

                    int headH = TextRenderer.MeasureText(Heading, headingFont, new Size(Width, 200),
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.NoPadding).Height;
                    Rectangle headRect = new Rectangle(0, ThemeColors.S(12), Width, headH);
                    TextRenderer.DrawText(g, Heading, headingFont, headRect, ThemeColors.CText,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);

                    Rectangle subRect = new Rectangle(ThemeColors.S(24), headRect.Bottom + ThemeColors.S(4),
                        Width - ThemeColors.S(48), Math.Max(1, Height - headRect.Bottom - ThemeColors.S(40)));
                    TextRenderer.DrawText(g, Subheading, subFont, subRect, ThemeColors.CSub,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.WordBreak | TextFormatFlags.NoPadding | TextFormatFlags.NoPrefix);
                }
            }

            private void SwitchToWin7Layout()
            {
                if (ShellHelper.IsWin11)
                {
                    if (thumbStyle != null && thumbStyle.SelectedIndex != 0) thumbStyle.SelectedIndex = 0;
                }
                else
                {
                    if (w7on10 != null && !w7on10.Checked) w7on10.Checked = true;
                }
                UpdateDirty();
                SetStatus("Windows 7 Command bar layout selected. Click Apply to save changes.", ThemeColors.CBlue);
            }

            private LayoutNoticeBanner BuildLayoutNoticeBanner()
            {
                return new LayoutNoticeBanner(1008, delegate { SwitchToWin7Layout(); });
            }

            private void UpdateNavBarPreview()
            {
                if (customNavBarPreview == null) return;
                int tab = ShellHelper.IsWin11 ? 1 : 0;
                bool left = captionLeftOptions[tab] != null && captionLeftOptions[tab].Checked;
                bool tall = tallNavOptions[tab] != null && tallNavOptions[tab].Checked;
                bool glass = navGlassOptions[tab] != null && navGlassOptions[tab].Checked;
                bool mica = !ShellHelper.IsWin11 || micaOption == null || micaOption.Box == null || !micaOption.Box.Checked;
                bool hover = toolbarAltBackground[tab] != null && toolbarAltBackground[tab].Checked;
                string layoutLabel = ShellHelper.IsWin11
                    ? (thumbStyle == null || thumbStyle.SelectedIndex == 0 ? "Windows 7 Command bar"
                        : thumbStyle.SelectedIndex == 1 ? "Windows 10 Ribbon" : "Windows 11 Modern bar")
                    : ((w7on10 != null && w7on10.Checked) ? "Windows 7 Command bar" : "Windows 10 Ribbon");
                customNavBarPreview.UpdateOptions(left, tall, glass, mica, hover, toolbarIconColor, toolbarIcons, layoutLabel);
            }

            private void RelayoutAdvancePage()
            {
                if (pageAdvance == null || previewRelayoutBusy) return;
                previewRelayoutBusy = true;
                int gap = ThemeColors.S(16);
                int curY = ThemeColors.S(16) + pageAdvance.AutoScrollPosition.Y;
                int pageW = ThemeColors.S(1008);
                int leftEdge = (pageAdvance.Width - pageW) / 2;
                pageAdvance.SuspendLayout();
                try
                {
                    if (advanceExtensionCard != null)
                    {
                        advanceExtensionCard.Left = leftEdge;
                        advanceExtensionCard.Top = curY;
                        advanceExtensionCard.Invalidate();
                        curY += advanceExtensionCard.Height + gap;
                    }
                    if (advanceControlCard != null)
                    {
                        advanceControlCard.Left = leftEdge;
                        advanceControlCard.Top = curY;
                        advanceControlCard.Invalidate();
                        curY += advanceControlCard.Height + gap;
                    }
                    if (advanceLayoutNoticeBanner != null && showAdvanceLayoutNotice)
                    {
                        advanceLayoutNoticeBanner.Left = leftEdge;
                        advanceLayoutNoticeBanner.Top = curY;
                        advanceLayoutNoticeBanner.Invalidate();
                        curY += advanceLayoutNoticeBanner.Height + gap;
                    }
                    if (advanceToolbarCard != null)
                    {
                        advanceToolbarCard.Left = leftEdge;
                        advanceToolbarCard.Top = curY;
                        advanceToolbarCard.Invalidate();
                    }
                }
                finally
                {
                    pageAdvance.ResumeLayout(true);
                    previewRelayoutBusy = false;
                }
            }

            private Card BuildControlCard(bool win11)
            {
                int tab = win11 ? 1 : 0;
                Card card = new Card(ThemeColors.Glyph(0xE8AB), "File Explorer Control",
                    "Theme sync, title bar buttons, navigation bar, and pane placement", ThemeColors.Accent, 1008);

                RegOpt themeSync = ShellHelper.MergedThemeSyncOpt();
                if (win11) themeColorsOptionWin11 = themeSync;
                else themeColorsOptionWin10 = themeSync;
                OptionMiniPreview syncPreview = new OptionMiniPreview(MiniPreviewKind.ThemeSync, ThemeColors.S(120), ThemeColors.S(38));
                OptRow(card, win11 ? opts11 : opts10, themeSync,
                    "Sync Control Panel, Run dialog, copy/properties/MMC title bars and bitmaps with your theme", null, syncPreview);

                bool leftOn = (navigationInitial & NavigationStyle.CaptionLeft) != 0;
                captionLeftOptions[tab] = CreateToggle(leftOn);
                captionLeftOptions[tab].AccessibleName = "Move Title Bar Buttons";
                tip.SetToolTip(captionLeftOptions[tab], "Change window control buttons from the left side to the right side");
                OptionMiniPreview captionPreview = new OptionMiniPreview(MiniPreviewKind.CaptionButtons, ThemeColors.S(120), ThemeColors.S(38)) { Checked = leftOn };
                captionLeftOptions[tab].CheckedChanged += delegate
                {
                    captionPreview.Checked = captionLeftOptions[tab].Checked;
                    UpdateNavBarPreview();
                };
                card.Row("Move Title Bar Buttons", "Change window control buttons from the left side to the right side",
                    captionLeftOptions[tab], null, ThemeColors.Glyph(0xE8AB),
                    () => ((navigationInitial & NavigationStyle.CaptionLeft) != 0) != captionLeftOptions[tab].Checked, captionPreview);

                bool tallOn = (navigationInitial & NavigationStyle.TallNavBar) != 0;
                tallNavOptions[tab] = CreateToggle(tallOn);
                tallNavOptions[tab].AccessibleName = "Tall navigation bar";
                tip.SetToolTip(tallNavOptions[tab], "Make the navigation bar taller on the Windows 7 Command bar layout and center its buttons and boxes.");
                OptionMiniPreview tallPreview = new OptionMiniPreview(MiniPreviewKind.TallNavBar, ThemeColors.S(120), ThemeColors.S(38)) { Checked = tallOn };
                tallNavOptions[tab].CheckedChanged += delegate
                {
                    tallPreview.Checked = tallNavOptions[tab].Checked;
                    UpdateNavBarPreview();
                };
                card.Row("Tall navigation bar", "Make the navigation bar taller on the Windows 7 Command bar layout and center its buttons and boxes",
                    tallNavOptions[tab], null, ThemeColors.Glyph(0xE745),
                    () => ((navigationInitial & NavigationStyle.TallNavBar) != 0) != tallNavOptions[tab].Checked, tallPreview);

                bool detailsOn = (navigationInitial & NavigationStyle.DetailsBottom) != 0;
                detailsBottomOptions[tab] = CreateToggle(detailsOn);
                detailsBottomOptions[tab].AccessibleName = "Show details pane on the bottom";
                tip.SetToolTip(detailsBottomOptions[tab], "Move the File Explorer Details pane from the right side back to the bottom on classic layouts.");
                OptionMiniPreview detailsPreview = new OptionMiniPreview(MiniPreviewKind.DetailsBottom, ThemeColors.S(120), ThemeColors.S(38)) { Checked = detailsOn };
                detailsBottomOptions[tab].CheckedChanged += delegate { detailsPreview.Checked = detailsBottomOptions[tab].Checked; };
                card.Row("Show details pane on the bottom", "Move the File Explorer Details pane from the right side back to the bottom (classic layouts)",
                    detailsBottomOptions[tab], null, ThemeColors.Glyph(0xE8A1),
                    () => ((navigationInitial & NavigationStyle.DetailsBottom) != 0) != detailsBottomOptions[tab].Checked, detailsPreview);

                bool glassOn = (navigationInitial & NavigationStyle.NavGlass) != 0;
                navGlassOptions[tab] = CreateToggle(glassOn);
                navGlassOptions[tab].AccessibleName = "Glass on navigation bar";
                tip.SetToolTip(navGlassOptions[tab], "Extend translucent window glass / Mica behind the top navigation bar on the Windows 7 Command bar layout.");
                OptionMiniPreview glassPreview = new OptionMiniPreview(MiniPreviewKind.NavGlass, ThemeColors.S(120), ThemeColors.S(38)) { Checked = glassOn };
                navGlassOptions[tab].CheckedChanged += delegate
                {
                    glassPreview.Checked = navGlassOptions[tab].Checked;
                    UpdateNavBarPreview();
                };
                card.Row("Glass on navigation bar", "Extend translucent window glass / Mica behind the top navigation bar (Windows 7 layout)",
                    navGlassOptions[tab], null, ThemeColors.Glyph(0xE706),
                    () => ((navigationInitial & NavigationStyle.NavGlass) != 0) != navGlassOptions[tab].Checked, glassPreview);

                return card;
            }

            private void UpdateExtensionAvailability()
            {
                bool ready = extensionReady && !extensionRestartPending;
                bool win7 = IsWin7LayoutSelected();
                bool classicOrRibbon = IsClassicOrRibbonLayoutSelected();
                if (extensionAction != null)
                {
                    extensionAction.Text = extensionRestartPending ? "Restart" : extensionReady ? "Remove" : extensionRegistered ? "Update" : "Add";
                    extensionAction.AccessibleName = extensionAction.Text + " File Explorer Extension";
                    extensionAction.Primary = !extensionReady || extensionRestartPending;
                    extensionAction.Invalidate();
                    tip.SetToolTip(extensionAction, "Manage the File Explorer extension. Windows may ask for administrator approval.");
                }
                UpdateExtensionBadge();
                int tab = ShellHelper.IsWin11 ? 1 : 0;
                if (advanceLayoutNoticeBanner != null)
                {
                    showAdvanceLayoutNotice = !win7;
                    advanceLayoutNoticeBanner.Visible = showAdvanceLayoutNotice;
                    RelayoutAdvancePage();
                }
                if (captionLeftOptions[tab] != null) captionLeftOptions[tab].Enabled = ready && win7;
                if (tallNavOptions[tab] != null) tallNavOptions[tab].Enabled = ready && win7;
                if (detailsBottomOptions[tab] != null) detailsBottomOptions[tab].Enabled = ready && classicOrRibbon;
                if (navGlassOptions[tab] != null) navGlassOptions[tab].Enabled = ready && win7;
                if (advanceControlCard != null) advanceControlCard.Invalidate();
                if (advanceToolbarCard != null) advanceToolbarCard.Enabled = ready && win7;
                foreach (Control control in classicCommandControls) control.Enabled = ready && win7;
                if (upOptions[tab] != null) upOptions[tab].Enabled = ready && win7;
                if (backOptions[tab] != null) backOptions[tab].Enabled = ready && win7;
                if (forwardOptions[tab] != null) forwardOptions[tab].Enabled = ready && win7;
                if (historyOptions[tab] != null) historyOptions[tab].Enabled = ready && win7;
                if (addressOptions[tab] != null) addressOptions[tab].Enabled = ready && win7;
                if (searchOptions[tab] != null) searchOptions[tab].Enabled = ready && win7;
                UpdateNavBarPreview();
            }

            private int AllNavigationFlagsForBackup()
            {
                int index = ShellHelper.IsWin11 ? 1 : 0;
                if (upOptions[index] == null || searchOptions[index] == null || addressOptions[index] == null || backOptions[index] == null ||
                    forwardOptions[index] == null || historyOptions[index] == null || captionLeftOptions[index] == null ||
                    tallNavOptions[index] == null || detailsBottomOptions[index] == null || navGlassOptions[index] == null)
                    return NavigationSelection();
                ToolbarConfig toolbar = ToolbarSelection();
                return (searchOptions[index].Checked ? NavigationStyle.HideSearch : 0) |
                    (addressOptions[index].Checked ? NavigationStyle.HideAddress : 0) |
                    (captionLeftOptions[index].Checked ? NavigationStyle.CaptionLeft : 0) |
                    (upOptions[index].Checked ? NavigationStyle.HideUp : 0) |
                    (backOptions[index].Checked ? NavigationStyle.HideBack : 0) |
                    (forwardOptions[index].Checked ? NavigationStyle.HideForward : 0) |
                    (historyOptions[index].Checked ? NavigationStyle.HideHistory : 0) |
                    (tallNavOptions[index].Checked ? NavigationStyle.TallNavBar : 0) |
                    (detailsBottomOptions[index].Checked ? NavigationStyle.DetailsBottom : 0) |
                    (navGlassOptions[index].Checked ? NavigationStyle.NavGlass : 0) |
                    (toolbar.UsesToolbarBands() ? NavigationStyle.FileToolbar : 0) |
                    (toolbar.TravelOrderChanged() ? NavigationStyle.TravelReorder : 0);
            }

            private int NavigationSelection()
            {
                int index = ShellHelper.IsWin11 ? 1 : 0;
                if (upOptions[index] == null || searchOptions[index] == null || addressOptions[index] == null || backOptions[index] == null ||
                    forwardOptions[index] == null || historyOptions[index] == null || captionLeftOptions[index] == null ||
                    tallNavOptions[index] == null || detailsBottomOptions[index] == null || navGlassOptions[index] == null) return navigationInitial;
                if (!IsWin7LayoutSelected())
                    return IsClassicOrRibbonLayoutSelected() && detailsBottomOptions[index].Checked ? NavigationStyle.DetailsBottom : 0;
                ToolbarConfig toolbar = ToolbarSelection();
                return (searchOptions[index].Checked ? NavigationStyle.HideSearch : 0) |
                    (addressOptions[index].Checked ? NavigationStyle.HideAddress : 0) |
                    (captionLeftOptions[index].Checked ? NavigationStyle.CaptionLeft : 0) |
                    (upOptions[index].Checked ? NavigationStyle.HideUp : 0) |
                    (backOptions[index].Checked ? NavigationStyle.HideBack : 0) |
                    (forwardOptions[index].Checked ? NavigationStyle.HideForward : 0) |
                    (historyOptions[index].Checked ? NavigationStyle.HideHistory : 0) |
                    (tallNavOptions[index].Checked ? NavigationStyle.TallNavBar : 0) |
                    (detailsBottomOptions[index].Checked ? NavigationStyle.DetailsBottom : 0) |
                    (navGlassOptions[index].Checked ? NavigationStyle.NavGlass : 0) |
                    (toolbar.UsesToolbarBands() ? NavigationStyle.FileToolbar : 0) |
                    (toolbar.TravelOrderChanged() ? NavigationStyle.TravelReorder : 0);
            }

            private void LoadNavigationSelection(int flags, ToolbarConfig cfg)
            {
                ToolbarConfig source = cfg ?? new ToolbarConfig();
                for (int i = 0; i < 2; ++i)
                {
                    if (upOptions[i] != null) upOptions[i].Checked = (flags & NavigationStyle.HideUp) != 0;
                    if (searchOptions[i] != null) searchOptions[i].Checked = (flags & NavigationStyle.HideSearch) != 0;
                    if (addressOptions[i] != null) addressOptions[i].Checked = (flags & NavigationStyle.HideAddress) != 0;
                    if (backOptions[i] != null) backOptions[i].Checked = (flags & NavigationStyle.HideBack) != 0;
                    if (forwardOptions[i] != null) forwardOptions[i].Checked = (flags & NavigationStyle.HideForward) != 0;
                    if (historyOptions[i] != null) historyOptions[i].Checked = (flags & NavigationStyle.HideHistory) != 0;
                    if (captionLeftOptions[i] != null) captionLeftOptions[i].Checked = (flags & NavigationStyle.CaptionLeft) != 0;
                    if (tallNavOptions[i] != null) tallNavOptions[i].Checked = (flags & NavigationStyle.TallNavBar) != 0;
                    if (detailsBottomOptions[i] != null) detailsBottomOptions[i].Checked = (flags & NavigationStyle.DetailsBottom) != 0;
                    if (navGlassOptions[i] != null) navGlassOptions[i].Checked = (flags & NavigationStyle.NavGlass) != 0;
                    if (toolbarAltBackground[i] != null) toolbarAltBackground[i].Checked = source.AltBackground;
                    for (int j = 0; j < ToolbarConfig.Count; ++j)
                    {
                        if (toolbarEnabled[i, j] != null) toolbarEnabled[i, j].Checked = (source.Enabled & (1 << j)) != 0;
                    }
                }
                for (int j = 0; j < ToolbarConfig.Count; ++j)
                    toolbarIcons[j] = source.Icons != null && j < source.Icons.Length ? CustomNavigation.NormalizeIconPath(source.Icons[j]) : null;
                if (toolbarLayout != null) toolbarLayout.LoadFrom(source);
                SetToolbarColor(source.IconColor);
            }

            private void ResetNavigationControls()
            {
                LoadNavigationSelection(0, new ToolbarConfig());
            }

            private bool ApplyNavigationOptions(int selection)
            {
                int previous = NavigationStyle.Read();
                bool toolbarChanged = ToolbarChanged();
                ToolbarConfig toolbar = ToolbarSelection();
                if (selection == navigationInitial && !toolbarChanged) return false;
                if (toolbarChanged)
                {
                    toolbar.Save();
                    toolbarInitial = toolbar.Clone();
                }
                NavigationStyle.Save(selection);
                navigationInitial = selection;
                navigationCheckAfter = DateTime.UtcNow.AddSeconds(9);
                pendingNavigationError = null;
                return extensionRegistered && (selection != previous ||
                    (toolbarChanged && ((selection | previous) & (NavigationStyle.FileToolbar | NavigationStyle.TravelReorder)) != 0));
            }

            private void AddNavigationExtension()
            {
                Cursor = Cursors.WaitCursor;
                try
                {
                    NavigationStyle.Configure(true);
                    extensionRegistered = NavigationStyle.Registered();
                    extensionReady = NavigationStyle.Installed();
                    if (!extensionReady) throw new InvalidOperationException("The extension could not be verified after setup.");
                    extensionRestartPending = true;
                    // Remove the retired pane-color bit while retaining every supported setting.
                    NavigationStyle.Save(NavigationStyle.Read());
                    ShellHelper.RunLog.Clear();
                    ShellHelper.RefreshExplorer(true);
                    ShellHelper.SaveLog();
                    extensionRestartPending = false;
                    navigationCheckAfter = DateTime.UtcNow.AddSeconds(9);
                    pendingNavigationError = null;
                    SetStatus("Ready", ThemeColors.CBlue);
                }
                catch (OperationCanceledException) { }
                catch (Exception ex)
                {
                    ShellHelper.LogErr("Adding File Explorer Extension", ex);
                    ShellHelper.SaveLog();
                    SetStatus("Could not finish adding the File Explorer extension.", ThemeColors.CRed);
                    MessageBox.Show(this, ex.Message + "\n\nDetails: " + ShellHelper.LogPath(), ShellHelper.MyName,
                        MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
                finally
                {
                    extensionRegistered = NavigationStyle.Registered();
                    extensionReady = NavigationStyle.Installed();
                    UpdateExtensionAvailability();
                    UpdateDirty();
                    Cursor = Cursors.Default;
                }
            }

            private void RemoveNavigationExtension()
            {
                if (MessageBox.Show(this, "Remove the File Explorer extension from this PC for all users? Your extension settings will be kept for later. Windows may ask for administrator approval, and Explorer will restart.",
                    ShellHelper.MyName, MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
                try
                {
                    NavigationStyle.Configure(false);
                    extensionRegistered = false;
                    extensionReady = false;
                    extensionRestartPending = false;
                    ShellHelper.RefreshExplorer(true);
                    SetStatus("Ready", ThemeColors.CBlue);
                }
                catch (OperationCanceledException) { }
                catch (Exception ex)
                {
                    ShellHelper.LogErr("Removing File Explorer Extension", ex);
                    ShellHelper.SaveLog();
                    SetStatus("Could not finish removing the File Explorer extension.", ThemeColors.CRed);
                    MessageBox.Show(this, ex.Message + "\n\nDetails: " + ShellHelper.LogPath(), ShellHelper.MyName,
                        MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
                extensionRegistered = NavigationStyle.Registered();
                extensionReady = NavigationStyle.Installed();
                UpdateExtensionAvailability();
                UpdateDirty();
            }

            private void UpdateNavigationStatus()
            {
                if (DateTime.UtcNow < navigationCheckAfter) return;
                string issue = null;
                if (extensionReady && !extensionRestartPending && navigationInitial != 0 && NavigationSelection() == navigationInitial)
                {
                    try { issue = NavigationStyle.FindWindowError(navigationInitial); }
                    catch (Exception) { issue = "Could not read Explorer's navigation status."; }
                }
                if (issue != pendingNavigationError)
                {
                    pendingNavigationError = issue;
                    firstNavigationError = DateTime.UtcNow;
                }
                if (issue != null && DateTime.UtcNow.Subtract(firstNavigationError).TotalSeconds < 6) return;
                if (shownNavigationError != null && statusText.Text == shownNavigationError)
                {
                    if (issue == shownNavigationError) return;
                    SetStatus(priorFooter, priorFooterColor);
                }
                shownNavigationError = null;
                if (issue != null)
                {
                    priorFooter = statusText.Text; priorFooterColor = statusDot.DotColor;
                    shownNavigationError = issue; SetStatus(issue, ThemeColors.CRed);
                }
                tip.SetToolTip(statusText, shownNavigationError);
            }
        }
    }
}
