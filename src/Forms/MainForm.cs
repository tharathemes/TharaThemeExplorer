using System;
using System.Collections.Generic;
using System.Drawing;
using System.Windows.Forms;
using Microsoft.Win32;
using TharaThemeExplorer.Core;
using TharaThemeExplorer.UI;

namespace TharaThemeExplorer
{
    public partial class Program
    {
        public partial class OptionsDialog : Form
        {
            private static readonly int[] TypeSizes = new int[] { 8, 9, 10, 11, 12 };

            private HeaderPanel header;
            private ToolbarPanel toolbar;
            private Panel footer;

            private BodyPanel pageW10;
            private BodyPanel pageW11;
            private BodyPanel pageType;
            private BodyPanel pageAdvance;
            private UnavailableTabOverlay unavailableOverlay;

            private TabStrip tabs;
            private ThumbnailSelector thumbStyle;
            private ThumbnailSelector thumbMenu;
            private ThumbnailSelector thumbStyle10;
            private ThumbnailSelector thumbMenu10;
            private bool syncingWin10Style;
            private Segmented sizeSeg;
            private ToggleSwitch w7on10;
            private Card classicCard;

            private PillButton btnOK;
            private PillButton btnApply;
            private PillButton btnCancel;
            private PillButton btnRestart;
            private PillButton btnReload;
            private PillButton btnTabMenu;
            private ContextMenuStrip tabBackupMenu;
            private DateTime tabBackupClosedAt;

            private StatusDot statusDot;
            private Label statusText;
            private StatusBadge micaBadge;
            private RegOpt micaOption;
            private RegOpt themeColorsOptionWin11, themeColorsOptionWin10;
            private Card micaCard;
            private System.Windows.Forms.Timer uiStatusTimer;
            private FontPicker fontPick;
            private Label previewLbl;
            private ToggleSwitch[] typeToggles;

            private string initFace;
            private int initPt;
            private bool[] initTypeToggles;
            private int initStyle;
            private int initMenu;
            private bool initW7on10;

            private readonly List<RegOpt> opts10 = new List<RegOpt>();
            private readonly List<RegOpt> opts11 = new List<RegOpt>();
            private readonly List<NavOpt> nav10 = new List<NavOpt>();
            private readonly List<NavOpt> nav11 = new List<NavOpt>();
            private readonly List<ChoiceOpt> ch11 = new List<ChoiceOpt>();
            private readonly ToolTip tip = new ToolTip();
            private readonly List<CustomUiItem> customItems = new List<CustomUiItem>();
            private ContextMenuStrip customIconMenu;
            private CustomUiItem customIconMenuEntry;
            private ColumnPanel customCol10;
            private ColumnPanel customCol11;
            private bool syncingCustom;
            private static readonly bool ShowWebsiteLinks = false;

            private sealed class CustomUiItem
            {
                public CustomNavigation.Item Item;
                public bool IsNew;
                public bool Deleted;
                public ToggleSwitch Box10;
                public ToggleSwitch Box11;
                public PillButton IconBtn10;
                public PillButton IconBtn11;
                public string SelectedIcon;
            }

            public OptionsDialog()
            {
                InitializeComponent();
            }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            ThemeColors.ApplyWindowTheme(Handle);
        }

        protected override void OnShown(EventArgs e)
        {
            base.OnShown(e);
            ThemeColors.ApplyWindowTheme(Handle);
        }

        protected override void WndProc(ref Message m)
        {
            base.WndProc(ref m);
            if (uiStatusTimer != null && !IsDisposed && !Disposing &&
                (m.Msg == (int)NativeMethods.WM_SETTINGCHANGE || m.Msg == (int)NativeMethods.WM_THEMECHANGED))
                RefreshSystemTheme();
        }

        protected override void OnActivated(EventArgs e)
        {
            base.OnActivated(e);
            if (uiStatusTimer != null && !IsDisposed && !Disposing) RefreshSystemTheme();
        }

        private static void RecolorControls(Control control, Color[] oldColors, Color[] newColors, Color oldBlue, Color oldAccent)
        {
            if (control.IsDisposed) return;
            Color back = ThemeColors.RemapControlColor(control.BackColor, oldColors, newColors);
            Color fore = ThemeColors.RemapControlColor(control.ForeColor, oldColors, newColors);
            if (back.ToArgb() != control.BackColor.ToArgb()) control.BackColor = back;
            if (fore.ToArgb() != control.ForeColor.ToArgb()) control.ForeColor = fore;
            StatusDot dot = control as StatusDot;
            if (dot != null && dot.DotColor.ToArgb() == oldBlue.ToArgb()) dot.DotColor = ThemeColors.CBlue;
            StatusBadge badge = control as StatusBadge;
            if (badge != null && badge.BadgeColor.ToArgb() == oldAccent.ToArgb()) badge.BadgeColor = ThemeColors.Accent;
            foreach (Control child in control.Controls) RecolorControls(child, oldColors, newColors, oldBlue, oldAccent);
            control.Invalidate();
        }

        private void RefreshSystemTheme()
        {
            Color[] oldColors = ThemeColors.ThemeControlColors();
            Color oldBlue = ThemeColors.CBlue;
            Color oldAccent = ThemeColors.Accent;
            if (!ThemeColors.RefreshIfChanged()) return;

            Color[] newColors = ThemeColors.ThemeControlColors();
            List<Form> forms = new List<Form>();
            foreach (Form form in Application.OpenForms) forms.Add(form);
            foreach (Form form in forms)
            {
                if (form.IsDisposed) continue;
                RecolorControls(form, oldColors, newColors, oldBlue, oldAccent);
                if (form.IsHandleCreated) ThemeColors.ApplyWindowTheme(form.Handle);
                form.Invalidate(true);
            }
            FluentMenus.RefreshMenuTheme(tabBackupMenu);
            FluentMenus.RefreshMenuTheme(customIconMenu);
            FluentMenus.RefreshMenuTheme(toolbarIconMenu);
            RefreshToolbarIconButtons();
            foreach (CustomUiItem item in customItems) UpdateCustomIconPreview(item);
            if (pageW10 != null) pageW10.ApplyScrollTheme();
            if (pageW11 != null) pageW11.ApplyScrollTheme();
            if (pageType != null) pageType.ApplyScrollTheme();
            if (pageAdvance != null) pageAdvance.ApplyScrollTheme();
            if (unavailableOverlay != null && unavailableOverlay.Visible)
                unavailableOverlay.CapturePage(tabs.SelectedIndex == 0 ? pageW10 : pageW11);
        }

        private void InitializeComponent()
        {
            Text = ShellHelper.MyName;
            Icon = Icon.ExtractAssociatedIcon(ShellHelper.MyExe);
            AutoScaleMode = AutoScaleMode.None;
            DoubleBuffered = true;
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            MinimizeBox = true;
            StartPosition = FormStartPosition.CenterScreen;
            Font = ThemeColors.F("Segoe UI", 9.5f);
            BackColor = ThemeColors.CBar;
            ForeColor = ThemeColors.CText;

            Screen screen = Screen.FromPoint(Cursor.Position);
            int formW = ThemeColors.S(1060);
            int headerH = ThemeColors.S(94);
            int toolbarH = ThemeColors.S(42);
            int footerH = ThemeColors.S(68);
            int formH = Math.Min(ThemeColors.S(900), screen.WorkingArea.Height - ThemeColors.S(40));
            ClientSize = new Size(formW, formH);
            FluentMenus.ConfigureToolTip(tip);

            Image logo = ThemeColors.LoadLogo();

            // 1. Header Panel
            header = new HeaderPanel
            {
                Left = 0,
                Top = 0,
                Width = formW,
                Height = headerH,
                Logo = logo
            };

            Label titleLbl = new Label
            {
                Text = ShellHelper.MyName,
                Font = ThemeColors.F("Segoe UI Semibold", 15f),
                ForeColor = ThemeColors.CText,
                BackColor = Color.Transparent,
                Left = ThemeColors.S(96),
                Top = ThemeColors.S(17),
                Height = ThemeColors.S(28),
                AutoSize = true
            };

            btnReload = new PillButton(ThemeColors.Glyph(59255), false, 26)
            {
                IconOnly = true,
                IconSize = 7.0f,
                Height = ThemeColors.S(26),
                AccessibleName = "Reset to Windows defaults"
            };
            btnReload.Left = formW - ThemeColors.S(26) - btnReload.Width;
            btnReload.Top = (headerH - btnReload.Height) / 2;
            tip.SetToolTip(btnReload, "Reset to Windows defaults (loads them into the window; press Apply to use them)");

            StatusBadge verBadge = new StatusBadge(ShellHelper.WinVersionLabel(), ThemeColors.CGreen)
            {
                Neutral = true
            };
            verBadge.Left = btnReload.Left - ThemeColors.S(12) - verBadge.Width;
            verBadge.Top = (headerH - verBadge.Height) / 2;

            Label subLbl = new Label
            {
                Text = "Customize Windows File Explorer navigation, layout, context menus and visuals",
                Font = ThemeColors.F("Segoe UI", 9f),
                ForeColor = ThemeColors.CSub,
                BackColor = Color.Transparent,
                Left = ThemeColors.S(96),
                Top = ThemeColors.S(54),
                Height = ThemeColors.S(20),
                Width = Math.Max(ThemeColors.S(200), verBadge.Left - ThemeColors.S(110))
            };

            header.Controls.Add(titleLbl);
            if (ShowWebsiteLinks)
            {
                int titleW = TextRenderer.MeasureText(titleLbl.Text, titleLbl.Font).Width;
                LinkChip linkChip = new LinkChip("tharathemes.com", "https://www.tharathemes.com/")
                {
                    Left = titleLbl.Left + titleW + ThemeColors.S(12),
                    Top = titleLbl.Top + ThemeColors.S(3)
                };
                tip.SetToolTip(linkChip, "Open https://www.tharathemes.com/");
                header.Controls.Add(linkChip);
            }
            header.Controls.Add(subLbl);
            header.Controls.Add(verBadge);
            header.Controls.Add(btnReload);
            Controls.Add(header);

            // 2. Toolbar Panel
            toolbar = new ToolbarPanel
            {
                Left = 0,
                Top = headerH,
                Width = formW,
                Height = toolbarH
            };

            int gridMarginX = (formW - ThemeColors.S(1008)) / 2;

            tabs = new TabStrip(
                new string[] { "Windows 10", "Windows 11", "Typography", "Advanced" },
                new string[] { ThemeColors.Glyph(59575), ThemeColors.Glyph(59575), ThemeColors.Glyph(59602), ThemeColors.Glyph(0xE713) }
            );
            tabs.Left = gridMarginX;
            tabs.Top = (toolbarH - tabs.Height) / 2;
            tabs.SelectedChanged += (o, e) =>
            {
                BodyPanel active = tabs.SelectedIndex == 0 ? pageW10
                    : tabs.SelectedIndex == 1 ? pageW11
                    : tabs.SelectedIndex == 2 ? pageType : pageAdvance;
                PreloadPageSurfaces(active);
                pageW10.Visible = (tabs.SelectedIndex == 0);
                pageW11.Visible = (tabs.SelectedIndex == 1);
                pageType.Visible = (tabs.SelectedIndex == 2);
                pageAdvance.Visible = (tabs.SelectedIndex == 3);
                if (pageAdvance.Visible) RelayoutAdvancePage();
                UpdateUnavailableOverlay();
            };
            toolbar.Controls.Add(tabs);

            btnTabMenu = new PillButton("\u22EE", false, 32)
            {
                TabStyle = true,
                Font = ThemeColors.F("Segoe UI Semibold", 11.5f),
                CornerRadius = 14,
                Width = ThemeColors.S(32),
                Height = ThemeColors.S(28),
                AccessibleName = "Import and export settings"
            };
            btnTabMenu.Left = formW - ThemeColors.S(26) - btnTabMenu.Width;
            btnTabMenu.Top = (toolbarH - btnTabMenu.Height) / 2;
            tip.SetToolTip(btnTabMenu, "Import or export settings");
            btnTabMenu.Click += (o, e) => ShowTabBackupMenu();
            toolbar.Controls.Add(btnTabMenu);

            Controls.Add(toolbar);

            // 3. Body Panels
            int bodyTop = headerH + toolbarH;
            int bodyH = formH - bodyTop - footerH;

            pageW10 = new BodyPanel { Left = 0, Top = bodyTop, Width = formW, Height = bodyH, AutoScroll = true };
            pageW11 = new BodyPanel { Left = 0, Top = bodyTop, Width = formW, Height = bodyH, AutoScroll = true };
            pageType = new BodyPanel { Left = 0, Top = bodyTop, Width = formW, Height = bodyH, AutoScroll = true, Visible = false };
            pageAdvance = new BodyPanel { Left = 0, Top = bodyTop, Width = formW, Height = bodyH, AutoScroll = true, Visible = false };

            Controls.Add(pageW10);
            Controls.Add(pageW11);
            Controls.Add(pageType);
            Controls.Add(pageAdvance);
            unavailableOverlay = new UnavailableTabOverlay();
            Controls.Add(unavailableOverlay);

            // 4. Footer Panel
            footer = new Panel
            {
                Left = 0,
                Top = formH - footerH,
                Width = formW,
                Height = footerH,
                BackColor = ThemeColors.CBar
            };
            footer.Paint += (o, e) =>
            {
                using (Pen pen = new Pen(ThemeColors.CBorder))
                {
                    e.Graphics.DrawLine(pen, 0, 0, footer.Width, 0);
                }
            };

            statusDot = new StatusDot
            {
                Left = gridMarginX,
                Top = (footerH - ThemeColors.S(14)) / 2,
                BackColor = ThemeColors.CBar
            };
            statusText = new Label
            {
                Text = "Ready",
                AutoEllipsis = true,
                Font = ThemeColors.F("Segoe UI Semibold", 9f),
                ForeColor = ThemeColors.CText,
                BackColor = ThemeColors.CBar,
                Left = gridMarginX + ThemeColors.S(22),
                Top = (footerH - ThemeColors.S(20)) / 2,
                Width = ThemeColors.S(440),
                Height = ThemeColors.S(22),
                TextAlign = ContentAlignment.MiddleLeft
            };
            footer.Controls.Add(statusDot);
            footer.Controls.Add(statusText);

            btnCancel = new PillButton("Cancel", false, 84) { TextOnly = true };
            btnApply = new PillButton("Apply", false, 88);
            btnOK = new PillButton("OK", true, 84);
            btnRestart = new PillButton("Restart Explorer", false, 160) { IconGlyph = ThemeColors.Glyph(59180) };

            int curBtnX = formW - gridMarginX;
            btnCancel.Left = curBtnX - btnCancel.Width;
            curBtnX = btnCancel.Left - ThemeColors.S(10);
            btnApply.Left = curBtnX - btnApply.Width;
            curBtnX = btnApply.Left - ThemeColors.S(10);
            btnOK.Left = curBtnX - btnOK.Width;
            curBtnX = btnOK.Left - ThemeColors.S(10);
            btnRestart.Left = curBtnX - btnRestart.Width;

            foreach (PillButton btn in new PillButton[] { btnRestart, btnOK, btnApply, btnCancel })
            {
                btn.Height = ThemeColors.S(38);
                btn.Top = (footerH - btn.Height) / 2;
                footer.Controls.Add(btn);
            }
            Controls.Add(footer);

            btnOK.Click += (o, e) => ApplyChanges(true);
            btnApply.Click += (o, e) => ApplyChanges(false);
            btnCancel.Click += (o, e) => Close();
            btnRestart.Click += (o, e) => RestartClicked();
            btnReload.Click += (o, e) => ResetToDefaults();

            try
            {
                foreach (CustomNavigation.Item item in CustomNavigation.Load())
                    customItems.Add(new CustomUiItem { Item = item, SelectedIcon = item.IconPath });
            }
            catch (Exception ex) { SetStatus("Could not load custom navigation items: " + ex.Message, ThemeColors.CRed); }

            try { NavigationStyle.RemoveLegacyGlass(); }
            catch (Exception ex) { SetStatus("Could not remove the previous glass setting: " + ex.Message, ThemeColors.CRed); }
            navigationInitial = NavigationStyle.Read();
            LoadNavigationSettings();
            extensionRegistered = NavigationStyle.Registered();
            extensionReady = NavigationStyle.Installed();
            navigationCheckAfter = DateTime.UtcNow.AddSeconds(7);
            BuildWin11Page();
            BuildWin10Page();
            BuildTypePage();
            BuildAdvancePage();

            if (!ShellHelper.IsWin11) pageW11.Enabled = false;
            else pageW10.Enabled = false;

            tabs.SelectedIndex = ShellHelper.IsWin11 ? 1 : 0;
            pageW10.Visible = !ShellHelper.IsWin11;
            pageW11.Visible = ShellHelper.IsWin11;
            pageType.Visible = false;
            pageAdvance.Visible = false;

            uiStatusTimer = new System.Windows.Forms.Timer { Interval = 1500 };
            uiStatusTimer.Tick += (s, e) =>
            {
                if (WindowState == FormWindowState.Minimized) return;
                RefreshSystemTheme();
                if (ShellHelper.IsWin11) UpdateMicaStatus();
                UpdateExtensionBadge();
                UpdateNavigationStatus();
            };
            uiStatusTimer.Start();
            FormClosed += (s, e) => { uiStatusTimer.Stop(); uiStatusTimer.Dispose(); };
            Shown += (s, e) => BeginInvoke((MethodInvoker)delegate
            {
                if (IsDisposed) return;
                PreloadPageSurfaces(ShellHelper.IsWin11 ? pageW11 : pageW10);
                PreloadPageSurfaces(pageAdvance);
                PreloadPageSurfaces(pageType);
            });
            UpdateDirty();
        }

        private static void PreloadPageSurfaces(Control page)
        {
            if (page == null || page.IsDisposed) return;
            foreach (Control ctrl in page.Controls)
            {
                CardPanel card = ctrl as CardPanel;
                if (card != null) card.PreloadSurface();
                ColumnsCard cols = ctrl as ColumnsCard;
                if (cols != null)
                {
                    foreach (Control sub in cols.Controls)
                    {
                        ColumnPanel col = sub as ColumnPanel;
                        if (col != null) col.PreloadSurface();
                    }
                }
            }
        }

        private void UpdateUnavailableOverlay()
        {
            if (unavailableOverlay == null || tabs == null) return;
            if (tabs.SelectedIndex == 0 && ShellHelper.IsWin11)
                unavailableOverlay.ShowFor(pageW10, "Windows 10", "Windows 11");
            else if (tabs.SelectedIndex == 1 && !ShellHelper.IsWin11)
                unavailableOverlay.ShowFor(pageW11, "Windows 11", "Windows 10");
            else unavailableOverlay.HideOverlay();
        }

        private ToggleSwitch CreateToggle(bool val)
        {
            ToggleSwitch sw = new ToggleSwitch { Checked = val };
            sw.CheckedChanged += (o, e) => UpdateDirty();
            return sw;
        }

        private static string OptionGlyph(string label)
        {
            if (string.IsNullOrEmpty(label)) return null;
            string s = label.ToLowerInvariant();
            if (s.Contains("mica")) return ThemeColors.Glyph(0xE706);
            if (s.Contains("ownership")) return ThemeColors.Glyph(0xE72E);
            if (s.Contains("status bar")) return ThemeColors.Glyph(0xE8A1);
            if (s.Contains("folder title") || s.Contains("caption text")) return ThemeColors.Glyph(0xE8D2);
            if (s.Contains("folder icon") || s.Contains("caption icon")) return ThemeColors.Glyph(0xE8B9);
            if (s.Contains("this pc") || s.Contains("folders group")) return ThemeColors.Glyph(0xE8B7);
            if (s.Contains("extended dark") || s.Contains("theme sync")) return ThemeColors.Glyph(0xE790);
            if (s.Contains("control panel colors") || s.Contains("fix control panel") || s.Contains("theme colors")) return ThemeColors.Glyph(0xE771);
            if (s.Contains("title bar")) return ThemeColors.Glyph(0xE8AB);
            if (s.Contains("tall navigation")) return ThemeColors.Glyph(0xE745);
            if (s.Contains("recycle bin")) return ThemeColors.Glyph(0xE74D);
            if (s.Contains("control panel")) return ThemeColors.Glyph(0xE713);
            if (s.Contains("user folder")) return ThemeColors.Glyph(0xE77B);
            if (s.Contains("network")) return ThemeColors.Glyph(0xE774);
            if (s.Contains("home")) return ThemeColors.Glyph(0xE80F);
            if (s.Contains("gallery")) return ThemeColors.Glyph(0xE8B9);
            if (s.Contains("onedrive")) return ThemeColors.Glyph(0xE753);
            if (s.Contains("libraries")) return ThemeColors.Glyph(0xE8F1);
            return ThemeColors.Glyph(0xE8B7);
        }

        private void OptRow(Card card, List<RegOpt> list, RegOpt opt, string desc, Control below)
        {
            OptRow(card, list, opt, desc, below, null);
        }

        private void OptRow(Card card, List<RegOpt> list, RegOpt opt, string desc, Control below, Control inlinePreview)
        {
            opt.Initial = opt.Read();
            opt.Box = CreateToggle(opt.Initial);
            list.Add(opt);
            OptionMiniPreview mini = inlinePreview as OptionMiniPreview;
            if (mini != null)
            {
                mini.Checked = opt.Box.Checked;
                opt.Box.CheckedChanged += (o, e) => mini.Checked = opt.Box.Checked;
            }
            card.Row(opt.Text, desc, opt.Box, below, OptionGlyph(opt.Text), () => opt.Box != null && opt.Box.Checked != opt.Initial, inlinePreview);
        }

        private void OptTile(ColumnPanel col, List<RegOpt> list, RegOpt opt)
        {
            opt.Initial = opt.Read();
            opt.Box = CreateToggle(opt.Initial);
            list.Add(opt);
            col.Tile(opt.Text, opt.Box, null, null, OptionGlyph(opt.Text), () => opt.Box != null && opt.Box.Checked != opt.Initial);
        }

        private void NavTile(ColumnPanel col, List<NavOpt> list, int idx)
        {
            string title = "Hide " + ShellHelper.NavItems[idx, 0];
            NavOpt opt = new NavOpt
            {
                Clsid = ShellHelper.NavItems[idx, 1],
                Initial = ShellHelper.IsNavHidden(ShellHelper.NavItems[idx, 1])
            };
            opt.Box = CreateToggle(opt.Initial);
            list.Add(opt);
            col.Tile(title, opt.Box, null, null, OptionGlyph(title), () => opt.Box != null && opt.Box.Checked != opt.Initial);
        }

        private void AddCustomHeader(ColumnPanel col)
        {
            PillButton add = new PillButton("Add item", true, 80)
            {
                Height = ThemeColors.S(26),
                KeepAccentOnHover = true,
                BackgroundInset = 2,
                Font = ThemeColors.F("Segoe UI Semibold", 8.5f),
                AccessibleName = "Add a custom file or folder"
            };
            tip.SetToolTip(add, "Add a custom file or folder");
            add.Click += (s, e) => AddCustomItem();
            col.SetHeaderButton(add);
        }

        private static bool CustomItemModified(CustomUiItem entry)
        {
            if (entry == null) return false;
            if (entry.IsNew || entry.Deleted) return true;
            if (!string.Equals(entry.SelectedIcon, entry.Item.IconPath, StringComparison.OrdinalIgnoreCase)) return true;
            ToggleSwitch box = ShellHelper.IsWin11 ? entry.Box11 : entry.Box10;
            return box != null && box.Checked != entry.Item.InitialEnabled;
        }

        private static void UpdateCustomIconPreview(CustomUiItem entry)
        {
            if (entry == null) return;
            Image thumb = FluentMenus.LoadIconThumbnail(entry.SelectedIcon);
            foreach (PillButton btn in new PillButton[] { entry.IconBtn10, entry.IconBtn11 })
            {
                if (btn == null || btn.IsDisposed) continue;
                btn.IconImage = thumb;
                btn.IconColor = thumb == null ? Color.Empty : Color.Empty;
                btn.Invalidate();
            }
        }

        private void AddCustomRow(ColumnPanel col, CustomUiItem entry, bool windows11)
        {
            bool value = entry.IsNew || entry.Item.InitialEnabled;
            ToggleSwitch toggle = CreateToggle(value);
            PillButton remove = new PillButton(ThemeColors.Glyph(0xE74D), false, 28)
            {
                Height = ThemeColors.S(28),
                IconOnly = true,
                IconSize = 9f,
                AccessibleName = "Remove " + entry.Item.Name
            };
            PillButton icon = new PillButton(ThemeColors.Glyph(entry.Item.IsFile ? 0xE8A5 : 0xE8B7), false, 28)
            {
                Height = ThemeColors.S(28), IconOnly = true, IconSize = 9f,
                IconImage = FluentMenus.LoadIconThumbnail(entry.SelectedIcon),
                AccessibleName = "Change icon for " + entry.Item.Name
            };
            if (windows11)
            {
                entry.Box11 = toggle;
                entry.IconBtn11 = icon;
            }
            else
            {
                entry.Box10 = toggle;
                entry.IconBtn10 = icon;
            }
            toggle.CheckedChanged += (s, e) =>
            {
                if (syncingCustom) return;
                syncingCustom = true;
                try
                {
                    ToggleSwitch other = windows11 ? entry.Box10 : entry.Box11;
                    if (other != null && other.Checked != toggle.Checked) other.Checked = toggle.Checked;
                }
                finally { syncingCustom = false; }
                UpdateDirty();
            };
            remove.Click += (s, e) => RemoveCustomItem(entry);
            icon.Click += (s, e) => ChooseCustomIcon(entry, icon);
            tip.SetToolTip(toggle, entry.Item.Path);
            tip.SetToolTip(remove, "Remove this entry after Apply. The original file or folder is not deleted.");
            tip.SetToolTip(icon, "Choose an icon or restore the default");
            string label = "Show " + (entry.Item.IsFile ? "file: " : "") + entry.Item.Name;
            string itemGlyph = ThemeColors.Glyph(entry.Item.IsFile ? 0xE8A5 : 0xE8B7);
            col.Tile(label, toggle, remove, icon, itemGlyph, () => CustomItemModified(entry));
        }

        private void ChooseCustomIcon(CustomUiItem entry, Control anchor)
        {
            try
            {
                customIconMenuEntry = entry;
                if (customIconMenu == null || customIconMenu.IsDisposed)
                {
                    ContextMenuStrip menu = FluentMenus.Create();
                    FluentMenus.AddItem(menu, "Choose .ico file...", 0xE8B7, delegate
                    {
                        CustomUiItem selected = customIconMenuEntry;
                        // Let the menu finish closing before opening a modal file dialog.
                        if (!IsDisposed && IsHandleCreated)
                            BeginInvoke((MethodInvoker)delegate { ChooseCustomIconFile(selected); });
                    });
                    FluentMenus.AddItem(menu, "Use default icon", 0xE777, delegate
                    {
                        CustomUiItem selected = customIconMenuEntry;
                        if (selected != null && !selected.Deleted)
                        {
                            selected.SelectedIcon = null;
                            UpdateCustomIconPreview(selected);
                            UpdateDirty();
                        }
                    });
                    customIconMenu = menu;
                    Disposed += delegate { menu.Dispose(); };
                }
                FluentMenus.RefreshMenuTheme(customIconMenu);
                customIconMenu.Show(anchor, 0, anchor.Height);
            }
            catch (Exception ex)
            {
                ShellHelper.LogErr("Opening custom item icon menu", ex);
                ShellHelper.SaveLog();
                MessageBox.Show(this, "Could not open the icon menu: " + ex.Message, ShellHelper.MyName,
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void ChooseCustomIconFile(CustomUiItem entry)
        {
            if (IsDisposed || entry == null || entry.Deleted) return;
            try
            {
                using (OpenFileDialog dialog = new OpenFileDialog { Title = "Choose an icon", CheckFileExists = true,
                    Filter = "Icon files (*.ico)|*.ico" })
                    if (dialog.ShowDialog(this) == DialogResult.OK && !entry.Deleted)
                    {
                        entry.SelectedIcon = CustomNavigation.NormalizeIconPath(dialog.FileName);
                        UpdateCustomIconPreview(entry);
                        UpdateDirty();
                    }
            }
            catch (Exception ex)
            {
                ShellHelper.LogErr("Choosing custom item icon", ex);
                ShellHelper.SaveLog();
                MessageBox.Show(this, "Could not select the icon: " + ex.Message, ShellHelper.MyName,
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void AddCustomItem()
        {
            using (CustomPathDialog dialog = new CustomPathDialog())
            {
                if (dialog.ShowDialog(this) != DialogResult.OK) return;
                CustomNavigation.Item item = dialog.SelectedItem;
                foreach (CustomUiItem existing in customItems)
                {
                    if (!existing.Deleted && string.Equals(existing.Item.Path.TrimEnd('\\', '/'), item.Path.TrimEnd('\\', '/'), StringComparison.OrdinalIgnoreCase))
                    {
                        MessageBox.Show(this, "This file or folder is already in the Add Items list.", ShellHelper.MyName,
                            MessageBoxButtons.OK, MessageBoxIcon.Information);
                        return;
                    }
                }
                CustomUiItem added = new CustomUiItem { Item = item, IsNew = true };
                customItems.Add(added);
                AddCustomRow(customCol10, added, false);
                AddCustomRow(customCol11, added, true);
                UpdateDirty();
            }
        }

        private void RemoveCustomItem(CustomUiItem entry)
        {
            if (entry.IsNew) customItems.Remove(entry);
            else entry.Deleted = true;
            if (entry.Box10 != null) { customCol10.RemoveTile(entry.Box10); entry.Box10 = null; }
            if (entry.Box11 != null) { customCol11.RemoveTile(entry.Box11); entry.Box11 = null; }
            UpdateDirty();
        }

        private bool CustomItemsChanged()
        {
            foreach (CustomUiItem entry in customItems)
            {
                if (entry.IsNew || entry.Deleted) return true;
                if (!string.Equals(entry.SelectedIcon, entry.Item.IconPath, StringComparison.OrdinalIgnoreCase)) return true;
                ToggleSwitch box = ShellHelper.IsWin11 ? entry.Box11 : entry.Box10;
                if (box != null && box.Checked != entry.Item.InitialEnabled) return true;
            }
            return false;
        }

        private void ApplyCustomItems()
        {
            List<CustomUiItem> removed = new List<CustomUiItem>();
            foreach (CustomUiItem entry in customItems)
            {
                try
                {
                    if (entry.Deleted)
                    {
                        if (!entry.IsNew) CustomNavigation.Delete(entry.Item);
                        removed.Add(entry);
                        continue;
                    }
                    ToggleSwitch box = ShellHelper.IsWin11 ? entry.Box11 : entry.Box10;
                    bool enabled = box != null && box.Checked;
                    if (entry.IsNew)
                    {
                        entry.Item.IconPath = entry.SelectedIcon;
                        CustomNavigation.Add(entry.Item, enabled);
                        entry.IsNew = false;
                        entry.Item.InitialEnabled = enabled;
                    }
                    else if (enabled != entry.Item.InitialEnabled)
                    {
                        CustomNavigation.SetEnabled(entry.Item, enabled);
                        entry.Item.InitialEnabled = enabled;
                    }
                    if (!string.Equals(entry.SelectedIcon, entry.Item.IconPath, StringComparison.OrdinalIgnoreCase))
                        CustomNavigation.SetIcon(entry.Item, entry.SelectedIcon);
                }
                catch (Exception ex) { ShellHelper.LogErr("Custom item " + entry.Item.Name, ex); }
            }
            foreach (CustomUiItem entry in removed) customItems.Remove(entry);
        }

        private void ChoiceTile(ColumnPanel col, ChoiceOpt opt, string tooltip)
        {
            opt.Initial = opt.ReadFn();
            opt.Seg = new Segmented(opt.Items, 54);
            opt.Seg.SelectedIndex = opt.Initial;
            opt.Seg.SelectedChanged += (s, e) => UpdateDirty();
            ch11.Add(opt);
            if (tooltip != null) tip.SetToolTip(opt.Seg, tooltip);
            col.Tile(opt.Text, opt.Seg);
        }

        private void PlaceRow(Panel page, ref int y, params Card[] cards)
        {
            int maxH = 0;
            foreach (Card c in cards)
            {
                if (c.Height > maxH) maxH = c.Height;
            }
            int totalCardsW = ThemeColors.S(496) * cards.Length + ThemeColors.S(16) * Math.Max(0, cards.Length - 1);
            int marginX = (page.Width - totalCardsW) / 2;
            for (int i = 0; i < cards.Length; i++)
            {
                cards[i].Height = maxH;
                cards[i].Left = marginX + i * (ThemeColors.S(496) + ThemeColors.S(16));
                cards[i].Top = y;
                page.Controls.Add(cards[i]);
            }
            y += maxH + ThemeColors.S(16);
        }

        private void PlaceWide(Panel page, ref int y, Card w)
        {
            int marginX = (page.Width - w.Width) / 2;
            w.Left = marginX;
            w.Top = y;
            page.Controls.Add(w);
            int previousHeight = w.Height;
            w.SizeChanged += (s, e) =>
            {
                int delta = w.Height - previousHeight;
                if (delta != 0)
                {
                    int previousBottom = w.Top + previousHeight;
                    foreach (Control sibling in page.Controls)
                        if (sibling != w && sibling.Top >= previousBottom) sibling.Top += delta;
                    previousHeight = w.Height;
                }
            };
            y += w.Height + ThemeColors.S(16);
        }

        private void BindResizableRow(Panel page, params Card[] cards)
        {
            int previousHeight = cards[0].Height;
            EventHandler update = (sender, e) =>
            {
                int nextHeight = 0;
                foreach (Card card in cards) nextHeight = Math.Max(nextHeight, card.ContentHeight);
                int delta = nextHeight - previousHeight;
                int previousBottom = cards[0].Top + previousHeight;
                foreach (Card card in cards) card.Height = nextHeight;
                if (delta != 0)
                {
                    foreach (Control sibling in page.Controls)
                    {
                        bool inRow = false;
                        foreach (Card card in cards) if (sibling == card) { inRow = true; break; }
                        if (!inRow && sibling.Top >= previousBottom) sibling.Top += delta;
                    }
                }
                previousHeight = nextHeight;
            };
            foreach (Card card in cards) card.ContentHeightChanged += update;
        }

        private StatusBadge MakeChip(string name, string okText, bool showWhenOk)
        {
            object val = Registry.GetValue(ShellHelper.MyKey, name, null);
            if (!(val is int)) return null;
            if ((int)val == 0)
            {
                return showWhenOk ? new StatusBadge("Status: " + okText, ThemeColors.Accent) : null;
            }
            return new StatusBadge("Status: Windows refused the change (0x" + ((int)val).ToString("X8") + ")", ThemeColors.CRed);
        }

        private void UpdateMicaStatus()
        {
            if (micaBadge == null || micaOption == null || micaOption.Box == null || micaCard == null) return;
            object result = null;
            try { result = Registry.GetValue(ShellHelper.MyKey, "MicaLastResult", null); }
            catch { }
            string text = ShellHelper.MicaErrorStatus(micaOption.Box.Checked, micaOption.Initial, ShellHelper.WinBuild, result);
            if (text != null)
            {
                micaBadge.Text = text;
                micaBadge.BadgeColor = ThemeColors.CRed;
                micaBadge.Width = TextRenderer.MeasureText(text, ThemeColors.F("Segoe UI Semibold", 8f)).Width + ThemeColors.S(32);
                micaBadge.Invalidate();
            }
            micaCard.SetOptionalStatusVisible(text != null);
        }

        private Card CreateThisPcCard(List<RegOpt> list)
        {
            Card card = new Card(ThemeColors.Glyph(59248), "This PC", "Special user directories & virtual namespaces", ThemeColors.Accent, 496);
            OptRow(card, list, ShellHelper.ThisPcOpt(), "Desktop, Documents, Downloads, Music, Pictures and Videos. Applies to all users and asks for administrator permission.", null);
            card.Free(new FolderBox(), ThemeColors.S(96));
            return card;
        }

        private void BuildWin11Page()
        {
            int curY = ThemeColors.S(16);

            // Explorer Style Card
            Card card1 = new Card(ThemeColors.Glyph(59575), "File Explorer style", "Ribbon bar and window chrome configuration", ThemeColors.Accent, 496);
            bool win10Exp, win10Ctx;
            ShellHelper.ReadStyleState(out win10Exp, out win10Ctx);
            bool ribbonOverride = win10Exp && ShellHelper.RibbonOverrideActive();
            initStyle = !ribbonOverride ? (!win10Exp ? 2 : 1) : 0;

            thumbStyle = new ThumbnailSelector();
            thumbStyle.AddItem("Windows 7", "Command bar", ThumbnailStyle.ExplorerWin7);
            thumbStyle.AddItem("Windows 10", "Ribbon", ThumbnailStyle.ExplorerWin10);
            thumbStyle.AddItem("Windows 11", "Modern bar", ThumbnailStyle.ExplorerWin11);
            thumbStyle.SelectedIndex = initStyle;
            thumbStyle.SelectedChanged += (o, e) =>
            {
                UpdateDirty();
                UpdateClassic();
            };
            card1.Section("Explorer layout", thumbStyle, ThemeColors.S(186));
            card1.Note("Windows 7 uses classic command bar; Windows 11 uses modern lightweight bar.");
            micaOption = ShellHelper.MicaOpt();
            micaBadge = new StatusBadge("Status: Last Mica operation failed", ThemeColors.CRed);
            micaCard = card1;
            OptRow(card1, opts11, micaOption, "Increases window contrast and snappiness.", null);
            card1.AddOptionalStatus(micaBadge);
            thumbStyle.DisableMica = micaOption.Box.Checked;
            micaOption.Box.CheckedChanged += (o, e) =>
            {
                thumbStyle.DisableMica = micaOption.Box.Checked;
                UpdateNavBarPreview();
                UpdateMicaStatus();
            };
            UpdateMicaStatus();
            UpdateExtensionBadge();

            // Context Menu Card
            Card card2 = new Card(ThemeColors.Glyph(59645), "Right-click menu", "Context menu style and shell extensions", ThemeColors.Accent, 496);
            initMenu = !win10Ctx ? 1 : 0;
            thumbMenu = new ThumbnailSelector();
            thumbMenu.AddItem("Windows 10", "Classic full menu", ThumbnailStyle.MenuWin10);
            thumbMenu.AddItem("Windows 11", "Modern Fluent acrylic", ThumbnailStyle.MenuWin11);
            thumbMenu.SelectedIndex = initMenu;
            thumbMenu.SelectedChanged += (o, e) => UpdateDirty();
            card2.Section("Menu style", thumbMenu, ThemeColors.S(186));
            card2.Note("Windows 10 shows full context menu instantly without delay.");
            RegOpt takeOwn11 = ShellHelper.TakeOwnershipOpt();
            OptRow(card2, opts11, takeOwn11, "Adds quick Take Ownership entry for files & folders.", null);
            thumbMenu.TakeOwnershipEnabled = takeOwn11.Box.Checked;
            takeOwn11.Box.CheckedChanged += (o, e) => thumbMenu.TakeOwnershipEnabled = takeOwn11.Box.Checked;

            PlaceRow(pageW11, ref curY, card1, card2);
            BindResizableRow(pageW11, card1, card2);

            // Navigation Pane Columns Card
            ColumnsCard navCard = new ColumnsCard(ThemeColors.Glyph(59136), "Navigation pane", "Control side tree view visibility, pinned special folders, and order", ThemeColors.Accent, 1008);
            int colW = 314;

            ColumnPanel colHide = new ColumnPanel(ThemeColors.Glyph(60698), "Hide Items", colW);
            NavTile(colHide, nav11, 0);
            NavTile(colHide, nav11, 1);
            NavTile(colHide, nav11, 2);
            NavTile(colHide, nav11, 3);

            ColumnPanel colAdd = new ColumnPanel(ThemeColors.Glyph(59152), "Add Items", colW);
            customCol11 = colAdd;
            AddCustomHeader(colAdd);
            foreach (RegOpt opt in ShellHelper.NavAddOpts()) OptTile(colAdd, opts11, opt);
            foreach (CustomUiItem item in customItems) AddCustomRow(colAdd, item, true);

            ColumnPanel colOrder = new ColumnPanel(ThemeColors.Glyph(59595), "Order", colW);
            bool showAll = ShellHelper.ReadDword(ShellHelper.ADVF, "NavPaneShowAllFolders", 0) == 1;
            string orderTip = showAll ? "No effect while \"Show all folders\" is on in Folder Options." : null;
            ChoiceTile(colOrder, ShellHelper.PosOpt("Home position", "{f874310e-b6b7-47dc-bc84-b9e6b38f5903}", 72), orderTip);
            ChoiceTile(colOrder, ShellHelper.PosOpt("Gallery position", "{e88865ea-0e1c-4e20-9aa6-edcd0212c87c}", 73), orderTip);

            navCard.AddColumn(colHide);
            navCard.AddColumn(colAdd);
            navCard.AddColumn(colOrder);
            PlaceWide(pageW11, ref curY, navCard);

            // Classic Explorer & This PC
            classicCard = new Card(ThemeColors.Glyph(59332), "Windows 7 / 10 style Explorer only", "Applies when Windows 7 or Windows 10 layout is selected", ThemeColors.Accent, 496);
            OptRow(classicCard, opts11, ShellHelper.StatusBarOpt(), "Display item count & size indicators in bottom footer.", null,
                new OptionMiniPreview(MiniPreviewKind.StatusBar, ThemeColors.S(84), ThemeColors.S(34)));
            RegOpt[] tweaks = ShellHelper.TweakOpts();
            OptRow(classicCard, opts11, tweaks[0], "Removes path/title text in header titlebar.", MakeChip("ThemeLastResult", "caption options applied", false),
                new OptionMiniPreview(MiniPreviewKind.HideTitleText, ThemeColors.S(84), ThemeColors.S(34)));
            OptRow(classicCard, opts11, tweaks[1], "Removes folder icon from the window titlebar.", null,
                new OptionMiniPreview(MiniPreviewKind.HideTitleIcon, ThemeColors.S(84), ThemeColors.S(34)));

            PlaceRow(pageW11, ref curY, classicCard, CreateThisPcCard(opts11));
            pageW11.AutoScrollMargin = new Size(0, ThemeColors.S(16));
            UpdateClassic();
        }

        private void BuildWin10Page()
        {
            int curY = ThemeColors.S(16);

            Card card1 = new Card(ThemeColors.Glyph(59575), "File Explorer style", "Ribbon bar and window chrome configuration", ThemeColors.Accent, 496);
            initW7on10 = ShellHelper.RibbonOverrideActive();
            w7on10 = CreateToggle(initW7on10);
            Disposed += delegate { if (w7on10 != null && !w7on10.IsDisposed) w7on10.Dispose(); };
            thumbStyle10 = new ThumbnailSelector();
            thumbStyle10.AddItem("Windows 7", "Command bar", ThumbnailStyle.ExplorerWin7);
            thumbStyle10.AddItem("Windows 10", "Ribbon", ThumbnailStyle.ExplorerWin10);
            thumbStyle10.SelectedIndex = initW7on10 ? 0 : 1;
            thumbStyle10.SelectedChanged += (o, e) =>
            {
                if (syncingWin10Style) return;
                syncingWin10Style = true;
                try { w7on10.Checked = (thumbStyle10.SelectedIndex == 0); }
                finally { syncingWin10Style = false; }
                UpdateDirty();
                UpdateClassic();
            };
            w7on10.CheckedChanged += (o, e) =>
            {
                if (!syncingWin10Style && thumbStyle10 != null)
                {
                    syncingWin10Style = true;
                    try { thumbStyle10.SelectedIndex = w7on10.Checked ? 0 : 1; }
                    finally { syncingWin10Style = false; }
                }
                UpdateClassic();
            };
            card1.Section("Explorer layout", thumbStyle10, ThemeColors.S(186));
            card1.Note("Windows 7 replaces the Windows 10 ribbon with the older command bar.");

            Card card2 = new Card(ThemeColors.Glyph(59645), "Right-click menu", "Context menu style and shell extensions", ThemeColors.Accent, 496);
            thumbMenu10 = new ThumbnailSelector();
            thumbMenu10.AddItem("Windows 10", "Classic full menu", ThumbnailStyle.MenuWin10);
            thumbMenu10.SelectedIndex = 0;
            card2.Section("Menu style", thumbMenu10, ThemeColors.S(186));
            card2.Note("Windows 10 displays the full classic context menu.");
            RegOpt takeOwn10 = ShellHelper.TakeOwnershipOpt();
            OptRow(card2, opts10, takeOwn10, "Adds quick Take Ownership entry for files & folders.", null);
            thumbMenu10.TakeOwnershipEnabled = takeOwn10.Box.Checked;
            takeOwn10.Box.CheckedChanged += (o, e) => thumbMenu10.TakeOwnershipEnabled = takeOwn10.Box.Checked;

            PlaceRow(pageW10, ref curY, card1, card2);
            BindResizableRow(pageW10, card1, card2);

            ColumnsCard navCard = new ColumnsCard(ThemeColors.Glyph(59136), "Navigation pane", "Control side tree view visibility and pinned special folders", ThemeColors.Accent, 1008);
            int colW = 480;
            ColumnPanel colHide = new ColumnPanel(ThemeColors.Glyph(60698), "Hide Items", colW);
            NavTile(colHide, nav10, 2);
            NavTile(colHide, nav10, 3);

            ColumnPanel colAdd = new ColumnPanel(ThemeColors.Glyph(59152), "Add Items", colW);
            customCol10 = colAdd;
            AddCustomHeader(colAdd);
            foreach (RegOpt opt in ShellHelper.NavAddOpts()) OptTile(colAdd, opts10, opt);
            foreach (CustomUiItem item in customItems) AddCustomRow(colAdd, item, false);

            navCard.AddColumn(colHide);
            navCard.AddColumn(colAdd);
            PlaceWide(pageW10, ref curY, navCard);

            Card card3 = new Card(ThemeColors.Glyph(59332), "Windows 7 / 10 style Explorer only", "Applies when Windows 7 or Windows 10 layout is selected", ThemeColors.Accent, 496);
            RegOpt[] tweaks = ShellHelper.TweakOpts();
            OptRow(card3, opts10, tweaks[0], "Removes path/title text in header titlebar.", MakeChip("ThemeLastResult", "caption options applied", false),
                new OptionMiniPreview(MiniPreviewKind.HideTitleText, ThemeColors.S(84), ThemeColors.S(34)));
            OptRow(card3, opts10, tweaks[1], "Removes folder icon from the window titlebar.", null,
                new OptionMiniPreview(MiniPreviewKind.HideTitleIcon, ThemeColors.S(84), ThemeColors.S(34)));

            PlaceRow(pageW10, ref curY, card3, CreateThisPcCard(opts10));
            pageW10.AutoScrollMargin = new Size(0, ThemeColors.S(16));
        }

        private void BuildAdvancePage()
        {
            bool win11 = ShellHelper.IsWin11;
            pageAdvance.AutoScrollMargin = new Size(0, ThemeColors.S(16));
            advanceExtensionCard = BuildExtensionCard();
            advanceControlCard = BuildControlCard(win11);
            advanceLayoutNoticeBanner = BuildLayoutNoticeBanner();
            advanceToolbarCard = BuildToolbarCard(win11);
            foreach (Control item in new Control[] { advanceExtensionCard, advanceControlCard, advanceLayoutNoticeBanner, advanceToolbarCard })
            {
                pageAdvance.Controls.Add(item);
                item.SizeChanged += (s, e) => RelayoutAdvancePage();
            }
            UpdateExtensionAvailability();
            UpdateNavBarPreview();
        }

        private int CurrentSizePt()
        {
            return TypeSizes[sizeSeg.SelectedIndex];
        }

        private static int IndexOfPt(int pt)
        {
            return Math.Max(0, Math.Min(TypeSizes.Length - 1, pt - TypeSizes[0]));
        }

        private bool TypoChanged()
        {
            if (fontPick == null || sizeSeg == null) return false;
            if (fontPick.Value != initFace || sizeSeg.SelectedIndex != IndexOfPt(initPt)) return true;
            if (initTypeToggles != null && typeToggles != null)
                for (int i = 0; i < typeToggles.Length; i++)
                    if (typeToggles[i].Checked != initTypeToggles[i]) return true;
            return false;
        }

        private void UpdatePreview()
        {
            if (previewLbl == null) return;
            try
            {
                previewLbl.Font = ThemeColors.F(fontPick.Value, CurrentSizePt());
            }
            catch
            {
                previewLbl.Font = ThemeColors.F("Segoe UI", CurrentSizePt());
            }
            previewLbl.Text = "Aa Bb Cc   The quick brown fox jumps over the lazy dog.\n0123456789   ( ) { } [ ]   @ # & %";
            previewLbl.Invalidate();
        }

        private void BuildTypePage()
        {
            int curY = ThemeColors.S(16);
            string face;
            int pt;
            TypographyHelper.GetCurrentFont(out face, out pt);
            initFace = face;
            initPt = pt;

            Card card1 = new Card(ThemeColors.Glyph(59602), "Font", "Choose any installed font and size", ThemeColors.Accent, 496);
            fontPick = new FontPicker { Value = face };
            fontPick.ValueChanged += (o, e) =>
            {
                UpdatePreview();
                UpdateDirty();
            };
            card1.Row("Font", null, fontPick, null);

            sizeSeg = new Segmented(new string[] { "8", "9", "10", "11", "12" }, 42);
            sizeSeg.SelectedIndex = IndexOfPt(pt);
            sizeSeg.SelectedChanged += (o, e) =>
            {
                UpdatePreview();
                UpdateDirty();
            };
            card1.Row("Size (pt)", null, sizeSeg, null);

            previewLbl = new Label
            {
                ForeColor = ThemeColors.CText,
                BackColor = ThemeColors.CCard,
                TextAlign = ContentAlignment.MiddleLeft
            };
            card1.Free(previewLbl, ThemeColors.S(64));

            Label hintLbl = new Label
            {
                Text = "Windows 11's newer parts (Start menu, taskbar, Settings) keep their own font. To go back, use Reset to defaults, then Apply.",
                Font = ThemeColors.F("Segoe UI", 8.25f),
                ForeColor = ThemeColors.CSub,
                BackColor = ThemeColors.CCard
            };
            card1.Free(hintLbl, ThemeColors.S(34));

            Card card2 = new Card(ThemeColors.Glyph(59249), "Use the font for", "Choose where the font is used", ThemeColors.Accent, 496);
            string[] names = new string[] { "Icons and file names", "Menus", "Message boxes", "Window titles", "Status bars" };
            string[] descs = new string[] { "File names in Explorer and labels on the desktop.", null, null, null, null };
            typeToggles = new ToggleSwitch[names.Length];

            for (int i = 0; i < names.Length; i++)
            {
                typeToggles[i] = new ToggleSwitch { Checked = true };
                typeToggles[i].CheckedChanged += (o, e) => UpdateDirty();
                card2.Row(names[i], descs[i], typeToggles[i], null);
            }
            initTypeToggles = new bool[names.Length];
            for (int i = 0; i < names.Length; i++) initTypeToggles[i] = typeToggles[i].Checked;

            PlaceRow(pageType, ref curY, card1, card2);
            UpdatePreview();
        }

        private void UpdateClassic()
        {
            if (classicCard != null && thumbStyle != null)
            {
                classicCard.Enabled = (thumbStyle.SelectedIndex != 2);
            }
            UpdateExtensionAvailability();
        }

        private List<RegOpt> ActiveOpts { get { return ShellHelper.IsWin11 ? opts11 : opts10; } }
        private List<NavOpt> ActiveNav { get { return ShellHelper.IsWin11 ? nav11 : nav10; } }

        private bool HasChanges()
        {
            if (NavigationSelection() != navigationInitial) return true;
            if (ToolbarChanged()) return true;
            if (TypoChanged()) return true;
            if (CustomItemsChanged()) return true;

            if (ShellHelper.IsWin11)
            {
                if (thumbStyle.SelectedIndex != initStyle || thumbMenu.SelectedIndex != initMenu) return true;
                foreach (ChoiceOpt c in ch11)
                {
                    if (c.Seg.SelectedIndex != c.Initial) return true;
                }
            }
            else
            {
                if (w7on10.Checked != initW7on10) return true;
            }

            foreach (RegOpt r in ActiveOpts)
            {
                if (r.Box.Checked != r.Initial) return true;
            }
            foreach (NavOpt n in ActiveNav)
            {
                if (n.Box.Checked != n.Initial) return true;
            }

            return false;
        }

        private static void InvalidateSurfaceIndicators(Control root)
        {
            if (root == null || root.IsDisposed) return;
            foreach (Control c in root.Controls)
            {
                if (c is CardPanel || c is ColumnPanel) c.Invalidate();
                if (c.HasChildren && c is ColumnsCard) InvalidateSurfaceIndicators(c);
            }
        }

        private void UpdateDirty()
        {
            if (btnApply != null)
            {
                bool dirty = HasChanges();
                btnApply.Enabled = dirty;
                btnApply.EmphasizedBorder = dirty;
                btnApply.Invalidate();
            }
            InvalidateSurfaceIndicators(pageW11);
            InvalidateSurfaceIndicators(pageW10);
            InvalidateSurfaceIndicators(pageAdvance);
            UpdateNavBarPreview();
        }

        private void SetStatus(string msg, Color color)
        {
            statusDot.DotColor = color;
            statusDot.Invalidate();
            statusText.Text = msg;
        }

        private void ResetToDefaults()
        {
            if (ShellHelper.IsWin11)
            {
                thumbStyle.SelectedIndex = 2;
                thumbMenu.SelectedIndex = 1;
                foreach (ChoiceOpt c in ch11) c.Seg.SelectedIndex = 0;
            }
            else
            {
                w7on10.Checked = false;
            }

            ResetNavigationControls();
            foreach (RegOpt r in ActiveOpts) r.Box.Checked = r.DefaultOn;
            foreach (NavOpt n in ActiveNav) n.Box.Checked = false;

            fontPick.Value = "Segoe UI";
            sizeSeg.SelectedIndex = IndexOfPt(9);
            foreach (ToggleSwitch sw in typeToggles) sw.Checked = true;

            UpdateDirty();
            if (HasChanges())
            {
                SetStatus("Windows default settings loaded. Press Apply to use them.", ThemeColors.CBlue);
            }
            else
            {
                SetStatus("Everything already matches the Windows default settings.", ThemeColors.CBlue);
            }
        }

        private void ShowTabBackupMenu()
        {
            try
            {
                if ((DateTime.UtcNow - tabBackupClosedAt).TotalMilliseconds < 250) return;
                if (tabBackupMenu == null || tabBackupMenu.IsDisposed)
                {
                    ContextMenuStrip menu = FluentMenus.Create();
                    FluentMenus.AddItem(menu, "Import settings", 0xE896, delegate { ImportSettings(); });
                    FluentMenus.AddItem(menu, "Export settings", 0xE898, delegate { ExportSettings(); });
                    menu.Closed += delegate
                    {
                        tabBackupClosedAt = DateTime.UtcNow;
                        if (btnTabMenu != null && !btnTabMenu.IsDisposed)
                        {
                            btnTabMenu.TabActive = false;
                            btnTabMenu.Invalidate();
                        }
                    };
                    tabBackupMenu = menu;
                    Disposed += delegate { menu.Dispose(); };
                }
                FluentMenus.RefreshMenuTheme(tabBackupMenu);
                btnTabMenu.TabActive = true;
                btnTabMenu.Invalidate();
                tabBackupMenu.Show(btnTabMenu, new Point(btnTabMenu.Width, btnTabMenu.Height + ThemeColors.S(4)), ToolStripDropDownDirection.BelowLeft);
            }
            catch (Exception ex)
            {
                ShellHelper.LogErr("Opening import/export menu", ex);
                ShellHelper.SaveLog();
                MessageBox.Show(this, "Could not open the import/export menu: " + ex.Message, ShellHelper.MyName,
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private SettingsBackup.Snapshot BuildSettingsSnapshot()
        {
            SettingsBackup.Snapshot snap = new SettingsBackup.Snapshot();
            snap.Platform = ShellHelper.IsWin11 ? "win11" : "win10";
            if (ShellHelper.IsWin11)
            {
                snap.Win11ExplorerStyle = thumbStyle.SelectedIndex;
                snap.Win11ContextMenu = thumbMenu.SelectedIndex;
                foreach (ChoiceOpt c in ch11)
                {
                    if (!string.IsNullOrEmpty(c.Text)) snap.Win11Choices[c.Text] = c.Seg.SelectedIndex;
                }
            }
            else
            {
                snap.Win10RibbonOnWin10 = w7on10.Checked;
            }
            foreach (RegOpt r in ActiveOpts)
            {
                snap.Options[SettingsBackup.OptionKey(r)] = r.Box.Checked;
            }
            RegOpt mergedTheme = ShellHelper.IsWin11 ? themeColorsOptionWin11 : themeColorsOptionWin10;
            if (mergedTheme != null && mergedTheme.Box != null)
            {
                snap.Options[ShellHelper.MyKey + "|ExtendedThemeSync"] = mergedTheme.Box.Checked;
            }
            foreach (NavOpt n in ActiveNav)
            {
                snap.NavHidden[n.Clsid] = n.Box.Checked;
            }
            snap.FontFace = fontPick != null ? fontPick.Value : "Segoe UI";
            snap.FontSizePt = sizeSeg != null ? CurrentSizePt() : 9;
            if (typeToggles != null && typeToggles.Length == 5)
            {
                for (int i = 0; i < 5; i++) snap.FontTargets[i] = typeToggles[i].Checked;
            }
            snap.NavigationFlags = AllNavigationFlagsForBackup();
            snap.Toolbar = ToolbarSelection();
            foreach (CustomUiItem entry in customItems)
            {
                if (entry.Deleted || entry.Item == null) continue;
                ToggleSwitch box = ShellHelper.IsWin11 ? entry.Box11 : entry.Box10;
                snap.CustomItems.Add(new SettingsBackup.CustomItemSnapshot
                {
                    Name = entry.Item.Name,
                    Path = entry.Item.Path,
                    IsFile = entry.Item.IsFile,
                    Enabled = box != null ? box.Checked : entry.Item.InitialEnabled,
                    IconPath = entry.SelectedIcon
                });
            }
            return snap;
        }

        private int ApplySettingsSnapshot(SettingsBackup.Snapshot snap)
        {
            if (snap == null) return 0;
            if (ShellHelper.IsWin11)
            {
                thumbStyle.SelectedIndex = Math.Max(0, Math.Min(2, snap.Win11ExplorerStyle));
                thumbMenu.SelectedIndex = Math.Max(0, Math.Min(1, snap.Win11ContextMenu));
                foreach (ChoiceOpt c in ch11)
                {
                    int choiceVal;
                    if (!string.IsNullOrEmpty(c.Text) && snap.Win11Choices.TryGetValue(c.Text, out choiceVal))
                    {
                        c.Seg.SelectedIndex = Math.Max(0, Math.Min(c.Items.Length - 1, choiceVal));
                    }
                }
            }
            else
            {
                w7on10.Checked = snap.Win10RibbonOnWin10;
            }

            foreach (RegOpt r in ActiveOpts)
            {
                bool val;
                if (snap.Options.TryGetValue(SettingsBackup.OptionKey(r), out val)) r.Box.Checked = val;
            }
            RegOpt mergedThemeIn = ShellHelper.IsWin11 ? themeColorsOptionWin11 : themeColorsOptionWin10;
            if (mergedThemeIn != null && mergedThemeIn.Box != null)
            {
                bool syncVal = false, extVal = false;
                bool hasSync = snap.Options.TryGetValue(ShellHelper.MyKey + "|SyncThemeColors", out syncVal);
                bool hasExt = snap.Options.TryGetValue(ShellHelper.MyKey + "|ExtendedThemeSync", out extVal);
                if (hasSync || hasExt) mergedThemeIn.Box.Checked = (hasSync && syncVal) || (hasExt && extVal);
            }
            foreach (NavOpt n in ActiveNav)
            {
                bool val;
                if (snap.NavHidden.TryGetValue(n.Clsid, out val)) n.Box.Checked = val;
            }

            if (!string.IsNullOrEmpty(snap.FontFace) && fontPick != null) fontPick.Value = snap.FontFace;
            if (sizeSeg != null) sizeSeg.SelectedIndex = IndexOfPt(snap.FontSizePt);
            if (typeToggles != null && snap.FontTargets != null)
            {
                for (int i = 0; i < typeToggles.Length && i < snap.FontTargets.Length; i++)
                    typeToggles[i].Checked = snap.FontTargets[i];
            }

            LoadNavigationSelection(snap.NavigationFlags, snap.Toolbar);

            int skippedCustom = 0;
            foreach (SettingsBackup.CustomItemSnapshot imported in snap.CustomItems)
            {
                string normPath = (imported.Path ?? string.Empty).TrimEnd('\\', '/');
                CustomUiItem match = null;
                foreach (CustomUiItem existing in customItems)
                {
                    if (!existing.Deleted && existing.Item != null &&
                        string.Equals((existing.Item.Path ?? string.Empty).TrimEnd('\\', '/'), normPath, StringComparison.OrdinalIgnoreCase))
                    {
                        match = existing;
                        break;
                    }
                }
                if (match != null)
                {
                    if (match.Box10 != null) match.Box10.Checked = imported.Enabled;
                    if (match.Box11 != null) match.Box11.Checked = imported.Enabled;
                    match.SelectedIcon = CustomNavigation.NormalizeIconPath(imported.IconPath);
                    UpdateCustomIconPreview(match);
                }
                else
                {
                    try
                    {
                        CustomNavigation.Item created = CustomNavigation.FromPath(imported.Path);
                        CustomUiItem added = new CustomUiItem
                        {
                            Item = created,
                            IsNew = true,
                            SelectedIcon = CustomNavigation.NormalizeIconPath(imported.IconPath)
                        };
                        customItems.Add(added);
                        AddCustomRow(customCol10, added, false);
                        AddCustomRow(customCol11, added, true);
                        if (added.Box10 != null) added.Box10.Checked = imported.Enabled;
                        if (added.Box11 != null) added.Box11.Checked = imported.Enabled;
                    }
                    catch
                    {
                        skippedCustom++;
                    }
                }
            }

            UpdateClassic();
            UpdateExtensionAvailability();
            UpdatePreview();
            RelayoutAdvancePage();
            UpdateDirty();
            return skippedCustom;
        }

        private void ExportSettings()
        {
            try
            {
                using (SaveFileDialog dialog = new SaveFileDialog
                {
                    Title = "Export settings",
                    Filter = "Thara Theme Explorer settings (*.json)|*.json|All files (*.*)|*.*",
                    DefaultExt = "json",
                    FileName = "thara-theme-explorer-settings.json",
                    OverwritePrompt = true
                })
                {
                    if (dialog.ShowDialog(this) != DialogResult.OK) return;
                    SettingsBackup.ExportToFile(dialog.FileName, BuildSettingsSnapshot());
                    SetStatus("Settings exported to " + System.IO.Path.GetFileName(dialog.FileName) + ".", ThemeColors.CGreen);
                }
            }
            catch (Exception ex)
            {
                ShellHelper.LogErr("Exporting settings", ex);
                ShellHelper.SaveLog();
                MessageBox.Show(this, "Could not export settings: " + ex.Message, ShellHelper.MyName,
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private static bool BackupNeedsExtension(SettingsBackup.Snapshot snap)
        {
            if (snap == null) return false;
            if (snap.NavigationFlags != 0) return true;
            ToolbarConfig tb = snap.Toolbar;
            if (tb == null) return false;
            if (tb.Enabled != 0 || tb.SpacerEnabled != 0 || tb.AltBackground || tb.IconColor != 0) return true;
            if (tb.UsesToolbarBands() || tb.TravelOrderChanged()) return true;
            if (tb.Icons != null)
            {
                for (int i = 0; i < tb.Icons.Length; i++)
                {
                    if (!string.IsNullOrEmpty(tb.Icons[i])) return true;
                }
            }
            return false;
        }

        private void ImportSettings()
        {
            try
            {
                using (OpenFileDialog dialog = new OpenFileDialog
                {
                    Title = "Import settings",
                    Filter = "Thara Theme Explorer settings (*.json)|*.json|All files (*.*)|*.*",
                    CheckFileExists = true
                })
                {
                    if (dialog.ShowDialog(this) != DialogResult.OK) return;
                    SettingsBackup.Snapshot snap = SettingsBackup.ImportFromFile(dialog.FileName);
                    bool installedExtension = false;
                    if (!extensionReady && BackupNeedsExtension(snap))
                    {
                        SetStatus("Installing File Explorer Extension for imported settings...", ThemeColors.CBlue);
                        AddNavigationExtension();
                        if (!extensionReady)
                        {
                            if (HasChanges()) UpdateDirty();
                            return;
                        }
                        installedExtension = true;
                    }
                    int skipped = ApplySettingsSnapshot(snap);
                    if (HasChanges())
                    {
                        string msg = installedExtension
                            ? "File Explorer Extension installed and settings imported. Press Apply to use them."
                            : "Settings imported. Press Apply to use them.";
                        if (skipped > 0) msg += " (" + skipped + " missing custom item path(s) skipped.)";
                        SetStatus(msg, ThemeColors.CBlue);
                    }
                    else
                    {
                        string msg = installedExtension
                            ? "File Explorer Extension installed; imported settings already match."
                            : "Imported settings already match your current configuration.";
                        SetStatus(msg, ThemeColors.CBlue);
                    }
                }
            }
            catch (Exception ex)
            {
                ShellHelper.LogErr("Importing settings", ex);
                ShellHelper.SaveLog();
                MessageBox.Show(this, "Could not import settings: " + ex.Message, ShellHelper.MyName,
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void RestartClicked()
        {
            DialogResult dr = MessageBox.Show(this,
                "Restart Windows Explorer now?\n\nThe taskbar and desktop reload for a moment. Known Explorer locations are reopened where possible; tabs may not be restored.",
                ShellHelper.MyName, MessageBoxButtons.YesNo, MessageBoxIcon.Question);
            if (dr != DialogResult.Yes) return;

            Cursor = Cursors.WaitCursor;
            try
            {
                ShellHelper.RunLog.Clear();
                ShellHelper.RefreshExplorer(true);
                ShellHelper.SaveLog();
                if (extensionRestartPending)
                {
                    extensionRestartPending = false;
                    navigationCheckAfter = DateTime.UtcNow.AddSeconds(9);
                    UpdateExtensionAvailability();
                }
                else
                {
                    UpdateExtensionBadge();
                }
                if (btnRestart != null) { btnRestart.Primary = false; btnRestart.Invalidate(); }
                SetStatus("Explorer was restarted.", Color.FromArgb(52, 199, 89));
            }
            catch (Exception ex)
            {
                SetStatus("Could not restart Explorer: " + ex.Message, ThemeColors.CRed);
            }
            Cursor = Cursors.Default;
        }

        private void ApplyChanges(bool close)
        {
            if (!HasChanges())
            {
                if (close) Close();
                return;
            }

            ShellHelper.RunLog.Clear();
            bool needRestart = false;
            bool refreshWindows = false;
            bool styleChanged = false;
            bool styleFailed = false;
            bool typographyFailed = false;
            HashSet<RegOpt> failedOptions = new HashSet<RegOpt>();
            HashSet<NavOpt> failedNav = new HashSet<NavOpt>();
            HashSet<ChoiceOpt> failedChoices = new HashSet<ChoiceOpt>();
            int styleIdx = ShellHelper.IsWin11 ? thumbStyle.SelectedIndex : -1;

            if (ShellHelper.IsWin11)
            {
                bool win10Exp, win10Ctx;
                ShellHelper.ReadStyleState(out win10Exp, out win10Ctx);
                bool ribbonOverride = win10Exp && ShellHelper.RibbonOverrideActive();
                bool wantWin10Exp = (styleIdx <= 1);
                bool wantRibbon = (styleIdx == 0);
                bool wantWin10Ctx = (thumbMenu.SelectedIndex == 0);

                if (wantWin10Exp != win10Exp || wantRibbon != ribbonOverride || wantWin10Ctx != win10Ctx)
                {
                    needRestart = styleChanged = true;
                }
            }
            else
            {
                if (w7on10.Checked != ShellHelper.RibbonOverrideActive()) needRestart = styleChanged = true;
            }

            foreach (RegOpt r in ActiveOpts)
            {
                if (r.Box.Checked != r.Initial && r.RequiresExplorerRestart)
                    needRestart = true;
                if (r.Box.Checked != r.Initial && (r.NeedsRefresh || (!r.Box.Checked && r.OffNeedsRefresh)))
                {
                    refreshWindows = true;
                }
            }
            foreach (NavOpt n in ActiveNav)
            {
                if (n.Box.Checked != n.Initial) refreshWindows = true;
            }
            if (ShellHelper.IsWin11)
            {
                foreach (ChoiceOpt c in ch11)
                {
                    if (c.Seg.SelectedIndex != c.Initial && c.NeedsRefresh) refreshWindows = true;
                }
            }
            if (TypoChanged()) refreshWindows = true;
            if (CustomItemsChanged()) refreshWindows = true;

            bool restartNow = false;
            if (needRestart)
            {
                DialogResult dr = MessageBox.Show(this,
                    "Some changes may need Windows Explorer to restart. Known locations reopen where possible; tabs may not be restored.\n\nYes: apply and restart Explorer now\nNo: apply and reopen Explorer windows only\nCancel: go back",
                    ShellHelper.MyName, MessageBoxButtons.YesNoCancel, MessageBoxIcon.Question);
                if (dr == DialogResult.Cancel) return;
                restartNow = (dr == DialogResult.Yes);
            }

            Cursor = Cursors.WaitCursor;
            ShellHelper.Log(string.Format("Apply pressed: needRestart={0}, restartNow={1}, refresh={2}, win11={3}",
                needRestart, restartNow, refreshWindows, ShellHelper.IsWin11));

            bool prevCaptionLeft = (navigationInitial & NavigationStyle.CaptionLeft) != 0;
            try { refreshWindows |= ApplyNavigationOptions(NavigationSelection()); }
            catch (Exception ex) { ShellHelper.LogErr("Navigation bar", ex); }

            if (styleChanged)
            {
                int beforeStyle = ShellHelper.RunLog.Count;
                try
                {
                    if (ShellHelper.IsWin11)
                    {
                        bool e10 = (styleIdx <= 1);
                        bool e11 = (styleIdx == 2);
                        bool c10 = (thumbMenu.SelectedIndex == 0);
                        bool c11 = (thumbMenu.SelectedIndex == 1);
                        ShellHelper.ApplyRibbonOverride(styleIdx == 0);
                        ShellHelper.SaveSettings(e10, e11, c10, c11, false, false);
                    }
                    else
                    {
                        ShellHelper.ApplyRibbonOverride(w7on10.Checked);
                        ShellHelper.SaveSettings(false, false, false, false, false, false);
                    }
                }
                catch (Exception ex) { styleFailed = true; ShellHelper.LogErr("Explorer style", ex); }
                for (int i = beforeStyle; i < ShellHelper.RunLog.Count; i++)
                    if (ShellHelper.RunLog[i].Contains("FAILED")) styleFailed = true;
            }

            foreach (RegOpt r in ActiveOpts)
            {
                if (r.Box.Checked != r.Initial)
                {
                    try
                    {
                        if (r == micaOption) ShellHelper.DeleteDword(ShellHelper.MyKey, "MicaLastResult");
                        r.Write(r.Box.Checked);
                    }
                    catch (Exception ex) { failedOptions.Add(r); ShellHelper.LogErr(r.Text, ex); }
                }
            }
            ApplyCustomItems();
            foreach (NavOpt n in ActiveNav)
            {
                if (n.Box.Checked != n.Initial)
                {
                    try { ShellHelper.SetNavHidden(n.Clsid, n.Box.Checked); }
                    catch (Exception ex) { failedNav.Add(n); ShellHelper.LogErr("Navigation pane", ex); }
                }
            }
            if (ShellHelper.IsWin11)
            {
                foreach (ChoiceOpt c in ch11)
                {
                    if (c.Seg.SelectedIndex != c.Initial)
                    {
                        try { c.WriteFn(c.Seg.SelectedIndex); }
                        catch (Exception ex) { failedChoices.Add(c); ShellHelper.LogErr(c.Text, ex); }
                    }
                }
            }

            if (TypoChanged())
            {
                bool anyChecked = false;
                foreach (ToggleSwitch sw in typeToggles)
                {
                    if (sw.Checked) anyChecked = true;
                }
                if (!anyChecked)
                {
                    typographyFailed = true;
                    ShellHelper.Log("FAILED  Typography: choose at least one place to use the font.");
                }
                else
                {
                    try
                    {
                        TypographyHelper.ApplyTypography(fontPick.Value, CurrentSizePt(),
                            typeToggles[0].Checked, typeToggles[1].Checked, typeToggles[2].Checked,
                            typeToggles[3].Checked, typeToggles[4].Checked);
                        ShellHelper.Log(string.Format("Font '{0}' {1} pt applied", fontPick.Value, CurrentSizePt()));
                    }
                    catch (Exception ex)
                    {
                        typographyFailed = true;
                        ShellHelper.LogErr("Typography", ex);
                    }
                }
            }

            bool watcherOptionChanged = false;
            bool needWatcher = false;
            foreach (RegOpt r in ActiveOpts)
            {
                if (r.Key != ShellHelper.MyKey) continue;
                if (r.Read()) needWatcher = true;
                if (r.Box.Checked != r.Initial && !failedOptions.Contains(r)) watcherOptionChanged = true;
            }
            bool curCaptionLeft = (NavigationStyle.Read() & NavigationStyle.CaptionLeft) != 0;
            if (curCaptionLeft) needWatcher = true;
            if (curCaptionLeft != prevCaptionLeft) watcherOptionChanged = true;
            RegOpt activeThemeColors = ShellHelper.IsWin11 ? themeColorsOptionWin11 : themeColorsOptionWin10;
            bool wantThemeSync = activeThemeColors != null && !failedOptions.Contains(activeThemeColors) && activeThemeColors.Box.Checked;
            bool hadThemeSync = activeThemeColors != null && activeThemeColors.Initial;
            bool themeToggled = activeThemeColors != null && activeThemeColors.Box.Checked != activeThemeColors.Initial;
            if (wantThemeSync)
            {
                if (!ThemeColorSync.SyncNow() && themeToggled)
                    ShellHelper.Log("Theme colors sync skipped: active visual style unavailable or High Contrast enabled.");
            }
            else if (hadThemeSync)
            {
                ThemeColorSync.RestoreDefaults();
            }

            if (needWatcher)
            {
                Watcher.EnsureCurrentWatcher(true);
            }
            else if (watcherOptionChanged)
            {
                Watcher.SetWatcherRun(false);
            }

            // Apply every setting before refreshing or restarting Explorer.
            if (refreshWindows || restartNow)
            {
                try { ShellHelper.RefreshExplorer(restartNow); }
                catch (Exception ex) { ShellHelper.LogErr("Refreshing Explorer", ex); }
            }

            ShellHelper.SaveLog();

            if (!typographyFailed)
            {
                initFace = fontPick.Value;
                initPt = CurrentSizePt();
                for (int i = 0; i < typeToggles.Length; i++) initTypeToggles[i] = typeToggles[i].Checked;
            }
            foreach (RegOpt r in ActiveOpts)
                if (!failedOptions.Contains(r)) r.Initial = r.Box.Checked;
            foreach (Form openForm in Application.OpenForms)
            {
                if (!openForm.IsDisposed && openForm.IsHandleCreated) ThemeColors.ApplyWindowTheme(openForm.Handle);
            }
            UpdateMicaStatus();
            UpdateExtensionBadge();
            foreach (NavOpt n in ActiveNav)
                if (!failedNav.Contains(n)) n.Initial = n.Box.Checked;
            if (ShellHelper.IsWin11)
            {
                foreach (ChoiceOpt c in ch11)
                    if (!failedChoices.Contains(c)) c.Initial = c.Seg.SelectedIndex;
                if (!styleFailed)
                {
                    initStyle = thumbStyle.SelectedIndex;
                    initMenu = thumbMenu.SelectedIndex;
                }
            }
            else
            {
                if (!styleFailed) initW7on10 = w7on10.Checked;
            }

            Cursor = Cursors.Default;
            UpdateDirty();

            string errors = string.Empty;
            foreach (string entry in ShellHelper.RunLog)
            {
                if (entry.Contains("FAILED")) errors += entry.Substring(14) + "\n";
            }

            if (errors.Length > 0)
            {
                SetStatus("Some changes could not be applied. See details.", Color.FromArgb(196, 43, 28));
                MessageBox.Show(this, "Some changes could not be applied:\n\n" + errors + "\nDetails: " + ShellHelper.LogPath(), ShellHelper.MyName);
            }
            else if (needRestart && !restartNow)
            {
                if (btnRestart != null) { btnRestart.Primary = true; btnRestart.Invalidate(); }
                SetStatus("Applied. Click Restart Explorer to finish applying changes.", Color.FromArgb(157, 93, 0));
            }
            else if (restartNow)
            {
                if (btnRestart != null) { btnRestart.Primary = false; btnRestart.Invalidate(); }
                SetStatus("Applied. Explorer was restarted.", Color.FromArgb(16, 137, 62));
            }
            else if (refreshWindows)
            {
                if (btnRestart != null) { btnRestart.Primary = false; btnRestart.Invalidate(); }
                SetStatus("Applied. Explorer windows were closed and reopened.", Color.FromArgb(16, 137, 62));
            }
            else
            {
                if (btnRestart != null) { btnRestart.Primary = false; btnRestart.Invalidate(); }
                SetStatus("Applied.", Color.FromArgb(16, 137, 62));
            }

            if (close && errors.Length == 0) Close();
        }
    }
}
}
