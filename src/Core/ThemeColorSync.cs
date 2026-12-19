using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using Microsoft.Win32;

namespace TharaThemeExplorer.Core
{
    internal static class ThemeColorSync
    {
        internal const string BackupKeyPath = ShellHelper.MyKey + @"\OriginalSysColors";
        private const string BackupSubKey = @"Software\TharaThemeExplorer\OriginalSysColors";
        private const string StandardDefaultsKey = @"SOFTWARE\Microsoft\Windows\CurrentVersion\Themes\DefaultColors\Standard";

        // Sync classic UI/dialog/Control Panel SysColors (skipping index 1 COLOR_BACKGROUND desktop fill
        // and unassigned index 25).
        internal static readonly int[] SyncIndices = new int[]
        {
            0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
            16, 17, 18, 19, 20, 21, 22, 23, 24, 26, 27, 28, 29, 30
        };

        private static readonly KeyValuePair<string, int>[] StandardColorMap = new KeyValuePair<string, int>[]
        {
            new KeyValuePair<string, int>("ActiveTitle", 2),
            new KeyValuePair<string, int>("InactiveTitle", 3),
            new KeyValuePair<string, int>("Window", 5),
            new KeyValuePair<string, int>("WindowText", 8),
            new KeyValuePair<string, int>("TitleText", 9),
            new KeyValuePair<string, int>("Hilight", 13),
            new KeyValuePair<string, int>("HilightText", 14),
            new KeyValuePair<string, int>("ButtonFace", 15),
            new KeyValuePair<string, int>("GrayText", 17),
            new KeyValuePair<string, int>("ButtonText", 18),
            new KeyValuePair<string, int>("InactiveTitleText", 19),
            new KeyValuePair<string, int>("HotTrackingColor", 26),
            new KeyValuePair<string, int>("MenuHilight", 29)
        };

        [DllImport("uxtheme.dll", CharSet = CharSet.Unicode)]
        private static extern IntPtr OpenThemeData(IntPtr hwnd, string pszClassList);

        [DllImport("uxtheme.dll")]
        private static extern int CloseThemeData(IntPtr hTheme);

        [DllImport("uxtheme.dll")]
        private static extern int GetThemeSysColor(IntPtr hTheme, int iColorId);

        [DllImport("uxtheme.dll")]
        [return: MarshalAs(UnmanagedType.Bool)]
        private static extern bool IsThemeActive();

        [DllImport("user32.dll")]
        private static extern int GetSysColor(int nIndex);

        [DllImport("user32.dll", SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        private static extern bool SetSysColors(int cElements, int[] lpaElements, int[] lpaRgbValues);

        internal static bool IsDarkColor(int colorRef)
        {
            int r = colorRef & 0xFF;
            int g = (colorRef >> 8) & 0xFF;
            int b = (colorRef >> 16) & 0xFF;
            return (299 * r + 587 * g + 114 * b) < 128000;
        }

        public static bool IsDarkThemeActive()
        {
            if (SystemInformation.HighContrast || !IsThemeActive()) return false;
            IntPtr theme = OpenThemeData(IntPtr.Zero, "Globals");
            if (theme == IntPtr.Zero) return false;
            try
            {
                return IsDarkColor(GetThemeSysColor(theme, 5)) || IsDarkColor(GetThemeSysColor(theme, 15));
            }
            catch { return false; }
            finally { CloseThemeData(theme); }
        }

        internal static void ComputeColorDiff(int[] indices, Func<int, int> readCurrent, Func<int, int> readTarget,
            out int[] outElements, out int[] outColors)
        {
            List<int> elements = new List<int>();
            List<int> colors = new List<int>();
            for (int i = 0; i < indices.Length; ++i)
            {
                int id = indices[i];
                if (id == 1) continue;
                int current = readCurrent(id) & 0x00FFFFFF;
                int target = readTarget(id) & 0x00FFFFFF;
                if (current != target)
                {
                    elements.Add(id);
                    colors.Add(target);
                }
            }
            outElements = elements.ToArray();
            outColors = colors.ToArray();
        }

        private static void EnsureBackupSaved()
        {
            try
            {
                using (RegistryKey existing = Registry.CurrentUser.OpenSubKey(BackupSubKey))
                {
                    if (existing != null) return;
                }
                using (RegistryKey created = Registry.CurrentUser.CreateSubKey(BackupSubKey))
                {
                    if (created == null) return;
                    for (int i = 0; i < SyncIndices.Length; ++i)
                    {
                        int id = SyncIndices[i];
                        created.SetValue(id.ToString(), GetSysColor(id) & 0x00FFFFFF, RegistryValueKind.DWord);
                    }
                }
            }
            catch (Exception ex)
            {
                ShellHelper.LogErr("Saving original system colors", ex);
            }
        }

        public static bool SyncNow()
        {
            if (SystemInformation.HighContrast || !IsThemeActive()) return false;
            IntPtr theme = OpenThemeData(IntPtr.Zero, "Globals");
            if (theme == IntPtr.Zero) return false;
            try
            {
                int[] elements;
                int[] colors;
                ComputeColorDiff(SyncIndices, id => GetSysColor(id), id => GetThemeSysColor(theme, id),
                    out elements, out colors);
                if (elements.Length == 0) return true;
                EnsureBackupSaved();
                return SetSysColors(elements.Length, elements, colors);
            }
            catch (Exception ex)
            {
                ShellHelper.LogErr("Syncing theme system colors", ex);
                return false;
            }
            finally
            {
                CloseThemeData(theme);
            }
        }

        public static void RestoreDefaults()
        {
            try
            {
                List<int> elements = new List<int>();
                List<int> colors = new List<int>();

                using (RegistryKey backup = Registry.CurrentUser.OpenSubKey(BackupSubKey))
                {
                    if (backup != null)
                    {
                        for (int i = 0; i < SyncIndices.Length; ++i)
                        {
                            int id = SyncIndices[i];
                            object raw = backup.GetValue(id.ToString(), null);
                            if (raw is int)
                            {
                                int target = (int)raw & 0x00FFFFFF;
                                if ((GetSysColor(id) & 0x00FFFFFF) != target)
                                {
                                    elements.Add(id);
                                    colors.Add(target);
                                }
                            }
                        }
                    }
                }

                if (elements.Count == 0)
                {
                    using (RegistryKey std = Registry.LocalMachine.OpenSubKey(StandardDefaultsKey))
                    {
                        if (std != null)
                        {
                            for (int i = 0; i < StandardColorMap.Length; ++i)
                            {
                                object raw = std.GetValue(StandardColorMap[i].Key, null);
                                if (raw is int)
                                {
                                    int id = StandardColorMap[i].Value;
                                    int target = (int)raw & 0x00FFFFFF;
                                    if ((GetSysColor(id) & 0x00FFFFFF) != target)
                                    {
                                        elements.Add(id);
                                        colors.Add(target);
                                    }
                                }
                            }
                        }
                    }
                }

                if (elements.Count > 0)
                {
                    SetSysColors(elements.Count, elements.ToArray(), colors.ToArray());
                }

                try { Registry.CurrentUser.DeleteSubKeyTree(BackupSubKey, false); }
                catch { }
            }
            catch (Exception ex)
            {
                ShellHelper.LogErr("Restoring default system colors", ex);
            }
        }

        internal static void BuildDialogPalette(int windowColor, int btnFaceColor, int textColor, int borderColor,
            out int outCaption, out int outText, out int outBorder, out bool isDark)
        {
            int cap = (btnFaceColor & 0x00FFFFFF);
            if (cap == 0) cap = (windowColor & 0x00FFFFFF);
            int txt = textColor & 0x00FFFFFF;
            int brd = borderColor & 0x00FFFFFF;
            if (brd == cap || brd == 0)
            {
                // Keep subtle border separation when the theme uses matching border & face tones.
                int r = cap & 0xFF, g = (cap >> 8) & 0xFF, b = (cap >> 16) & 0xFF;
                int delta = IsDarkColor(cap) ? 24 : -24;
                r = Math.Max(0, Math.Min(255, r + delta));
                g = Math.Max(0, Math.Min(255, g + delta));
                b = Math.Max(0, Math.Min(255, b + delta));
                brd = r | (g << 8) | (b << 16);
            }
            outCaption = cap;
            outText = txt;
            outBorder = brd;
            isDark = IsDarkColor(windowColor & 0x00FFFFFF) || IsDarkColor(cap);
        }

        public static bool QueryThemeDialogPalette(out int captionColor, out int textColor, out int borderColor, out bool isDark)
        {
            captionColor = 0; textColor = 0; borderColor = 0; isDark = false;
            if (SystemInformation.HighContrast || !IsThemeActive()) return false;
            IntPtr theme = OpenThemeData(IntPtr.Zero, "Globals");
            if (theme == IntPtr.Zero) return false;
            try
            {
                int win = GetThemeSysColor(theme, 5);
                int btn = GetThemeSysColor(theme, 15);
                int txt = GetThemeSysColor(theme, 8);
                int brd = GetThemeSysColor(theme, 10);
                BuildDialogPalette(win, btn, txt, brd, out captionColor, out textColor, out borderColor, out isDark);
                return true;
            }
            catch { return false; }
            finally { CloseThemeData(theme); }
        }
    }
}
