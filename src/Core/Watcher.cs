using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Management;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;
using Microsoft.Win32;

namespace TharaThemeExplorer.Core
{
    internal static class Watcher
    {
        private const string WatcherMutex = "Local\\TharaThemeExplorer.Watcher";
        private static bool fMica;
        private static bool fText;
        private static bool fIcon;
        private static bool fThemeColors;
        private static bool fExtendedTheme;
        private static bool fDarkDialogs;
        private static bool fCaptionLeft;
        private static bool fNavGlass;
        private static bool micaSupported;
        private static bool micaSeen;
        private static bool themeSeen;
        private static int micaResult;
        private static int themeResult;
        private static readonly Dictionary<IntPtr, string> capState = new Dictionary<IntPtr, string>();
        private static readonly HashSet<IntPtr> micaState = new HashSet<IntPtr>();
        private static readonly HashSet<IntPtr> darkState = new HashSet<IntPtr>();
        private static readonly Dictionary<IntPtr, int> extendedState = new Dictionary<IntPtr, int>();
        private static readonly HashSet<IntPtr> rtlState = new HashSet<IntPtr>();

        private static readonly NativeMethods.EnumWindowsProc watchProc = WatchEnum;
        private static readonly NativeMethods.WinEventProc watchEventProc = WatchEvent;

        public static bool WatcherRunEnabled()
        {
            try
            {
                using (RegistryKey rk = Registry.CurrentUser.OpenSubKey(ShellHelper.RUNKEY))
                {
                    return rk != null && rk.GetValue(ShellHelper.WATCHVAL) != null;
                }
            }
            catch
            {
                return false;
            }
        }

        internal static bool AnotherCopyOwnsStartup()
        {
            try
            {
                using (RegistryKey key = Registry.CurrentUser.OpenSubKey(ShellHelper.RUNKEY))
                {
                    string command = key == null ? null : key.GetValue(ShellHelper.WATCHVAL) as string;
                    return IsOtherInstalledWatcher(command, ShellHelper.MyExe);
                }
            }
            catch (System.Security.SecurityException) { return true; }
            catch (UnauthorizedAccessException) { return true; }
            catch (System.IO.IOException) { return true; }
        }

        internal static string ParseWatcherExePath(string command)
        {
            const string suffix = "\" /watch";
            if (string.IsNullOrEmpty(command) || command[0] != '"' ||
                !command.EndsWith(suffix, StringComparison.OrdinalIgnoreCase) || command.Length <= suffix.Length + 1)
                return null;
            return command.Substring(1, command.Length - suffix.Length - 1);
        }

        internal static bool IsOtherInstalledWatcher(string command, string current)
        {
            string path = ParseWatcherExePath(command);
            if (string.IsNullOrEmpty(path) || string.Equals(path, current, StringComparison.OrdinalIgnoreCase) || !File.Exists(path))
                return false;
            try
            {
                if (Path.GetFileName(path).StartsWith("TharaThemeExplorer", StringComparison.OrdinalIgnoreCase))
                {
                    Version curVer = Assembly.GetExecutingAssembly().GetName().Version;
                    FileVersionInfo info = FileVersionInfo.GetVersionInfo(path);
                    Version otherVer;
                    if (!string.IsNullOrEmpty(info.FileVersion) && Version.TryParse(info.FileVersion, out otherVer) && otherVer < curVer)
                        return false;
                }
            }
            catch { }
            return true;
        }

        public static void SetWatcherRun(bool on)
        {
            try
            {
                using (RegistryKey rk = on ? Registry.CurrentUser.CreateSubKey(ShellHelper.RUNKEY) : Registry.CurrentUser.OpenSubKey(ShellHelper.RUNKEY, true))
                {
                    if (rk != null)
                    {
                        rk.DeleteValue("TharaExplorerMica", false);
                        rk.DeleteValue("TharaExplorerWatcher", false);
                        rk.DeleteValue("TharaThemeUIWatcher", false);
                        if (on)
                        {
                            rk.SetValue(ShellHelper.WATCHVAL, "\"" + ShellHelper.MyExe + "\" /watch", RegistryValueKind.String);
                        }
                        else
                        {
                            rk.DeleteValue(ShellHelper.WATCHVAL, false);
                        }
                    }
                }
            }
            catch (Exception ex) { ShellHelper.LogErr("Updating background watcher", ex); }
        }

        private static bool WatcherRunning()
        {
            try
            {
                using (Mutex existing = Mutex.OpenExisting(WatcherMutex)) { }
                return true;
            }
            catch (WaitHandleCannotBeOpenedException) { return false; }
            catch (UnauthorizedAccessException) { return true; }
        }

        private static void StopOtherWatcherProcesses()
        {
            try
            {
                int selfPid = Process.GetCurrentProcess().Id;
                using (ManagementObjectSearcher searcher = new ManagementObjectSearcher(
                    "SELECT ProcessId, ExecutablePath, CommandLine FROM Win32_Process WHERE Name LIKE 'TharaThemeExplorer%'"))
                using (ManagementObjectCollection results = searcher.Get())
                {
                    foreach (ManagementObject obj in results)
                    {
                        try
                        {
                            int pid = Convert.ToInt32(obj["ProcessId"]);
                            if (pid == selfPid) continue;
                            string exePath = obj["ExecutablePath"] as string;
                            string cmd = obj["CommandLine"] as string ?? string.Empty;
                            if (string.Equals(exePath, ShellHelper.MyExe, StringComparison.OrdinalIgnoreCase)) continue;
                            if (cmd.IndexOf("/watch", StringComparison.OrdinalIgnoreCase) < 0 &&
                                cmd.IndexOf("/mica", StringComparison.OrdinalIgnoreCase) < 0) continue;
                            using (Process p = Process.GetProcessById(pid))
                            {
                                p.Kill();
                                p.WaitForExit(1500);
                            }
                        }
                        catch { }
                    }
                }
            }
            catch { }
        }

        public static void EnsureCurrentWatcher()
        {
            EnsureCurrentWatcher(false);
        }

        public static void EnsureCurrentWatcher(bool forceTakeover)
        {
            if (!forceTakeover && !WatcherRunEnabled()) return;
            try
            {
                string version = Assembly.GetExecutingAssembly().GetName().Version.ToString();
                string active = Registry.GetValue(ShellHelper.MyKey, "WatcherVersion", null) as string;
                string registeredPath = null;
                using (RegistryKey rk = Registry.CurrentUser.OpenSubKey(ShellHelper.RUNKEY))
                {
                    if (rk != null) registeredPath = ParseWatcherExePath(rk.GetValue(ShellHelper.WATCHVAL) as string);
                }
                bool sameExe = string.Equals(registeredPath, ShellHelper.MyExe, StringComparison.OrdinalIgnoreCase);
                if (WatcherRunning() && active == version && sameExe) return;
                if (WatcherRunning())
                {
                    using (RegistryKey key = Registry.CurrentUser.OpenSubKey(ShellHelper.RUNKEY, true))
                    {
                        if (key != null) key.DeleteValue(ShellHelper.WATCHVAL, false);
                    }
                    for (int i = 0; i < 25 && WatcherRunning(); i++) Thread.Sleep(100);
                    if (WatcherRunning())
                    {
                        StopOtherWatcherProcesses();
                        for (int i = 0; i < 10 && WatcherRunning(); i++) Thread.Sleep(100);
                    }
                    if (WatcherRunning()) return;
                }
                SetWatcherRun(true);
                StartWatcher();
            }
            catch (Exception ex) { ShellHelper.LogErr("Updating background watcher", ex); }
        }

        public static void StartWatcher()
        {
            try
            {
                // Avoid starting a second process just to discover the mutex is held.
                if (WatcherRunning()) return;
                Process.Start(new ProcessStartInfo(ShellHelper.MyExe, "/watch")
                {
                    UseShellExecute = false
                });
            }
            catch (Exception ex) { ShellHelper.LogErr("Starting background watcher", ex); }
        }

        private static void RefreshFlags()
        {
            fMica = micaSupported && ShellHelper.ReadDword(ShellHelper.MyKey, "DisableMica", 0) == 1;
            fText = ShellHelper.ReadDword(ShellHelper.MyKey, "HideCaptionText", 0) == 1;
            fIcon = ShellHelper.ReadDword(ShellHelper.MyKey, "HideCaptionIcon", 0) == 1;
            fThemeColors = ShellHelper.ReadDword(ShellHelper.MyKey, "SyncThemeColors", 0) == 1;
            fExtendedTheme = ShellHelper.ReadDword(ShellHelper.MyKey, "ExtendedThemeSync", 0) == 1;
            fDarkDialogs = (fThemeColors || fExtendedTheme) && ThemeColorSync.IsDarkThemeActive();
            fCaptionLeft = (NavigationStyle.Read() & NavigationStyle.CaptionLeft) != 0;
            fNavGlass = micaSupported && (NavigationStyle.Read() & NavigationStyle.NavGlass) != 0;
        }

        internal static bool IsCaptionLeftBounds(int windowWidth, int btnLeft, int btnRight)
        {
            return windowWidth > 0 && btnRight > btnLeft && (btnLeft + btnRight) < windowWidth;
        }

        private static bool SetNonClientRtlAttribute(IntPtr hwnd, bool rtl)
        {
            int val = rtl ? 1 : 0;
            int hr = NativeMethods.DwmSetWindowAttribute(hwnd, 6 /* DWMWA_NONCLIENT_RTL_LAYOUT */, ref val, 4);
            if (hr != 0) return false;
            if (NativeMethods.IsWindowVisible(hwnd))
            {
                NativeMethods.SetWindowPos(hwnd, IntPtr.Zero, 0, 0, 0, 0,
                    NativeMethods.SWP_NOSIZE | NativeMethods.SWP_NOMOVE | NativeMethods.SWP_NOZORDER |
                    NativeMethods.SWP_NOACTIVATE | NativeMethods.SWP_FRAMECHANGED);
            }
            return true;
        }

        private static void ApplyCaptionLeftDialog(IntPtr hwnd, bool isExplorer)
        {
            // Explorer windows are handled in-process by CaptionPlacement with Win11 tab-island checks.
            if (isExplorer) return;
            if (fCaptionLeft)
            {
                if (rtlState.Contains(hwnd)) return;
                if ((NativeMethods.GetWindowLong(hwnd, NativeMethods.GWL_EXSTYLE) & NativeMethods.WS_EX_LAYOUTRTL) != 0) return;
                NativeMethods.RECT wr, buttons;
                if (NativeMethods.IsWindowVisible(hwnd) &&
                    NativeMethods.GetWindowRect(hwnd, out wr) &&
                    NativeMethods.DwmGetWindowAttributeRect(hwnd, 5 /* DWMWA_CAPTION_BUTTON_BOUNDS */, out buttons, 16) == 0 &&
                    IsCaptionLeftBounds(wr.Right - wr.Left, buttons.Left, buttons.Right))
                {
                    return;
                }
                if (SetNonClientRtlAttribute(hwnd, true)) rtlState.Add(hwnd);
            }
            else if (rtlState.Contains(hwnd))
            {
                if (SetNonClientRtlAttribute(hwnd, false)) rtlState.Remove(hwnd);
            }
        }

        internal static bool IsThemeDialogClass(string className)
        {
            return className == "#32770" ||
                   className == "OperationStatusWindow" ||
                   className == "TaskDialog" ||
                   className == "NativeHWNDHost" ||
                   className == "RegEdit_RegEdit" ||
                   className == "MMCMainFrame" ||
                   className == "WFS_MainFrame" ||
                   className == "CabinetWClass" ||
                   className == "ExploreWClass";
        }

        private static bool SetDarkTitleBarAttribute(IntPtr hwnd, bool dark)
        {
            int val = dark ? 1 : 0;
            int attr = 20;
            int cur = -1;
            int rGet = NativeMethods.DwmGetWindowAttribute(hwnd, attr, out cur, 4);
            if (rGet != 0 && ShellHelper.WinBuild >= 17763 && ShellHelper.WinBuild < 19041)
            {
                attr = 19;
                rGet = NativeMethods.DwmGetWindowAttribute(hwnd, attr, out cur, 4);
            }
            if (rGet == 0 && cur == val) return true;
            int rSet = NativeMethods.DwmSetWindowAttribute(hwnd, attr, ref val, 4);
            if (rSet != 0 && attr == 20 && ShellHelper.WinBuild >= 17763 && ShellHelper.WinBuild < 19041)
            {
                attr = 19;
                rSet = NativeMethods.DwmSetWindowAttribute(hwnd, attr, ref val, 4);
            }
            if (rSet == 0 && NativeMethods.IsWindowVisible(hwnd))
            {
                NativeMethods.SetWindowPos(hwnd, IntPtr.Zero, 0, 0, 0, 0,
                    NativeMethods.SWP_NOSIZE | NativeMethods.SWP_NOMOVE | NativeMethods.SWP_NOZORDER |
                    NativeMethods.SWP_NOACTIVATE | NativeMethods.SWP_FRAMECHANGED);
            }
            return rSet == 0;
        }

        private static void ApplyDarkDialog(IntPtr hwnd, bool isExplorer)
        {
            if (fDarkDialogs)
            {
                if (!darkState.Contains(hwnd) && SetDarkTitleBarAttribute(hwnd, true))
                {
                    // Explorer manages its own caption theme natively; only track non-Explorer targets for revert.
                    if (!isExplorer) darkState.Add(hwnd);
                }
            }
            else if (darkState.Contains(hwnd))
            {
                if (SetDarkTitleBarAttribute(hwnd, false))
                    darkState.Remove(hwnd);
            }

            if (isExplorer || ShellHelper.WinBuild < 22000) return;

            if (fExtendedTheme)
            {
                int cap, txt, brd;
                bool dark;
                if (ThemeColorSync.QueryThemeDialogPalette(out cap, out txt, out brd, out dark))
                {
                    int sig = (cap & 0x00FFFFFF) ^ ((txt & 0x00FFFFFF) << 4);
                    int prev;
                    if (!extendedState.TryGetValue(hwnd, out prev) || prev != sig)
                    {
                        NativeMethods.DwmSetWindowAttribute(hwnd, 34 /* DWMWA_BORDER_COLOR */, ref brd, 4);
                        NativeMethods.DwmSetWindowAttribute(hwnd, 35 /* DWMWA_CAPTION_COLOR */, ref cap, 4);
                        NativeMethods.DwmSetWindowAttribute(hwnd, 36 /* DWMWA_TEXT_COLOR */, ref txt, 4);
                        extendedState[hwnd] = sig;
                    }
                }
            }
            else if (extendedState.ContainsKey(hwnd))
            {
                int def = unchecked((int)0xFFFFFFFF);
                NativeMethods.DwmSetWindowAttribute(hwnd, 34, ref def, 4);
                NativeMethods.DwmSetWindowAttribute(hwnd, 35, ref def, 4);
                NativeMethods.DwmSetWindowAttribute(hwnd, 36, ref def, 4);
                extendedState.Remove(hwnd);
            }
        }

        private static void ApplyMicaSetting(IntPtr h, bool trackTelemetry, bool isExplorer)
        {
            if (fMica)
            {
                // Explorer layouts with WinUI/Ribbon reset DWMWA_SYSTEMBACKDROP_TYPE after creation,
                // so re-apply DWMSBT_NONE on Explorer events and periodic scans just like v31.
                if (isExplorer || !micaState.Contains(h))
                {
                    int val1 = 1;
                    int r1 = NativeMethods.DwmSetWindowAttribute(h, 38, ref val1, 4);
                    if (r1 == 0) micaState.Add(h);
                    if (trackTelemetry)
                    {
                        micaSeen = true;
                        if (r1 != 0) micaResult = r1;
                    }
                }
                else if (trackTelemetry)
                {
                    micaSeen = true;
                }
            }
            else if (micaState.Contains(h))
            {
                // Restore the system-selected backdrop (or Mica when classic NavGlass is active).
                int target = (isExplorer && fNavGlass) ? 2 : 0;
                int result = NativeMethods.DwmSetWindowAttribute(h, 38, ref target, 4);
                if (trackTelemetry)
                {
                    micaSeen = true;
                    if (result != 0) micaResult = result;
                }
                if (result == 0) micaState.Remove(h);
            }
        }

        private static void ApplyToFrame(IntPtr h)
        {
            ApplyMicaSetting(h, true, true);
            string state;
            bool hasState = capState.TryGetValue(h, out state);
            if (fText || fIcon || hasState)
            {
                string targetState = (fText ? "t" : "-") + (fIcon ? "i" : "-");
                if (!hasState || state != targetState)
                {
                    NativeMethods.WTA_OPTIONS opts = new NativeMethods.WTA_OPTIONS
                    {
                        dwFlags = (fText ? 1u : 0u) | (fIcon ? 2u : 0u),
                        dwMask = 3u
                    };
                    int r = NativeMethods.SetWindowThemeAttribute(h, 1, ref opts, 8u);
                    themeSeen = true;
                    if (r != 0) themeResult = r;
                    capState[h] = targetState;
                }
            }
        }

        private static bool WatchEnum(IntPtr h, IntPtr l)
        {
            if (!NativeMethods.IsWindowVisible(h)) return true;
            string cls = ShellHelper.WindowClass(h);
            bool isExplorer = cls == "CabinetWClass" || cls == "ExploreWClass";
            if (isExplorer)
            {
                ApplyToFrame(h);
            }
            if (IsThemeDialogClass(cls) && ((NativeMethods.GetWindowLong(h, NativeMethods.GWL_STYLE) & NativeMethods.WS_CHILD) == 0))
            {
                if (!isExplorer) ApplyMicaSetting(h, false, false);
                ApplyDarkDialog(h, isExplorer);
                ApplyCaptionLeftDialog(h, isExplorer);
            }
            return true;
        }

        private static void WatchEvent(IntPtr hHook, uint ev, IntPtr hwnd, int idObject, int idChild, uint thread, uint time)
        {
            try
            {
                if (idObject != 0 || idChild != 0 || hwnd == IntPtr.Zero) return;
                string cls = ShellHelper.WindowClass(hwnd);
                bool isExplorer = cls == "CabinetWClass" || cls == "ExploreWClass";
                if (isExplorer)
                {
                    ApplyToFrame(hwnd);
                }
                if (IsThemeDialogClass(cls) && ((NativeMethods.GetWindowLong(hwnd, NativeMethods.GWL_STYLE) & NativeMethods.WS_CHILD) == 0))
                {
                    if (!isExplorer) ApplyMicaSetting(hwnd, false, false);
                    ApplyDarkDialog(hwnd, isExplorer);
                    ApplyCaptionLeftDialog(hwnd, isExplorer);
                }
            }
            catch { }
        }

        public static void RunWatcher()
        {
            bool created;
            using (new Mutex(true, WatcherMutex, out created))
            {
                if (!created) return;

                try { Registry.SetValue(ShellHelper.MyKey, "WatcherVersion", Assembly.GetExecutingAssembly().GetName().Version.ToString(), RegistryValueKind.String); }
                catch { }
                micaSupported = ShellHelper.WinBuild >= 22621;
                RefreshFlags();
                if (fThemeColors || fExtendedTheme) ThemeColorSync.SyncNow();

                IntPtr h1 = NativeMethods.SetWinEventHook(0x8000, 0x8000, IntPtr.Zero, watchEventProc, 0, 0, 0);
                IntPtr h2 = NativeMethods.SetWinEventHook(0x8002, 0x8002, IntPtr.Zero, watchEventProc, 0, 0, 0);
                IntPtr h3 = NativeMethods.SetWinEventHook(3, 3, IntPtr.Zero, watchEventProc, 0, 0, 0);

                SessionSwitchEventHandler onSessionSwitch = (s, e) =>
                {
                    if ((fThemeColors || fExtendedTheme) && (e.Reason == SessionSwitchReason.SessionUnlock ||
                        e.Reason == SessionSwitchReason.SessionLogon ||
                        e.Reason == SessionSwitchReason.ConsoleConnect ||
                        e.Reason == SessionSwitchReason.RemoteConnect))
                    {
                        ThemeColorSync.SyncNow();
                    }
                };
                PowerModeChangedEventHandler onPowerMode = (s, e) =>
                {
                    if ((fThemeColors || fExtendedTheme) && e.Mode == PowerModes.Resume)
                        ThemeColorSync.SyncNow();
                };
                UserPreferenceChangedEventHandler onPrefChanged = (s, e) =>
                {
                    if ((fThemeColors || fExtendedTheme) && (e.Category == UserPreferenceCategory.Color ||
                        e.Category == UserPreferenceCategory.VisualStyle ||
                        e.Category == UserPreferenceCategory.General))
                    {
                        ThemeColorSync.SyncNow();
                    }
                };
                SystemEvents.SessionSwitch += onSessionSwitch;
                SystemEvents.PowerModeChanged += onPowerMode;
                SystemEvents.UserPreferenceChanged += onPrefChanged;

                ApplicationContext ctx = new ApplicationContext();
                int wMica = int.MinValue;
                int wTheme = int.MinValue;

                // Event hooks handle new windows immediately; the timer is a slower
                // fallback and also notices changed settings.
                int syncTickCounter = 0;
                global::System.Windows.Forms.Timer timer = new global::System.Windows.Forms.Timer { Interval = 1200 };
                timer.Tick += (s, e) =>
                {
                    if (!WatcherRunEnabled())
                    {
                        // The UI can turn all watcher features off at once. Undo the
                        // changes in existing windows before stopping the watcher.
                        fMica = fText = fIcon = false;
                        if ((fThemeColors || fExtendedTheme) &&
                            ShellHelper.ReadDword(ShellHelper.MyKey, "SyncThemeColors", 0) == 0 &&
                            ShellHelper.ReadDword(ShellHelper.MyKey, "ExtendedThemeSync", 0) == 0)
                        {
                            fThemeColors = false;
                            fExtendedTheme = false;
                            fDarkDialogs = false;
                            ThemeColorSync.RestoreDefaults();
                            HashSet<IntPtr> restoreSet = new HashSet<IntPtr>(darkState);
                            foreach (IntPtr k in extendedState.Keys) restoreSet.Add(k);
                            foreach (IntPtr hwnd in restoreSet)
                                if (NativeMethods.IsWindow(hwnd))
                                    try { ApplyDarkDialog(hwnd, false); } catch { }
                        }
                        if (fCaptionLeft && (NavigationStyle.Read() & NavigationStyle.CaptionLeft) == 0)
                        {
                            fCaptionLeft = false;
                            foreach (IntPtr hwnd in new List<IntPtr>(rtlState))
                                if (NativeMethods.IsWindow(hwnd))
                                    try { ApplyCaptionLeftDialog(hwnd, false); } catch { }
                        }
                        HashSet<IntPtr> affected = new HashSet<IntPtr>(capState.Keys);
                        affected.UnionWith(micaState);
                        foreach (IntPtr hwnd in affected)
                            if (NativeMethods.IsWindow(hwnd))
                            {
                                string aCls = ShellHelper.WindowClass(hwnd);
                                if (aCls == "CabinetWClass" || aCls == "ExploreWClass")
                                    try { ApplyToFrame(hwnd); } catch { }
                                else
                                    try { ApplyMicaSetting(hwnd, false, false); } catch { }
                            }
                        ctx.ExitThread();
                        return;
                    }
                    bool wasAnyTheme = fThemeColors || fExtendedTheme;
                    RefreshFlags();
                    bool nowAnyTheme = fThemeColors || fExtendedTheme;
                    syncTickCounter++;
                    if (nowAnyTheme && (!wasAnyTheme || (syncTickCounter % 10) == 0)) ThemeColorSync.SyncNow();
                    else if (!nowAnyTheme && wasAnyTheme) ThemeColorSync.RestoreDefaults();
                    List<IntPtr> dead = new List<IntPtr>();
                    foreach (IntPtr hwnd in capState.Keys)
                    {
                        if (!NativeMethods.IsWindow(hwnd)) dead.Add(hwnd);
                    }
                    foreach (IntPtr hwnd in dead) capState.Remove(hwnd);
                    List<IntPtr> deadExt = new List<IntPtr>();
                    foreach (IntPtr hwnd in extendedState.Keys)
                    {
                        if (!NativeMethods.IsWindow(hwnd)) deadExt.Add(hwnd);
                    }
                    foreach (IntPtr hwnd in deadExt) extendedState.Remove(hwnd);
                    micaState.RemoveWhere(hwnd => !NativeMethods.IsWindow(hwnd));
                    darkState.RemoveWhere(hwnd => !NativeMethods.IsWindow(hwnd));
                    rtlState.RemoveWhere(hwnd => !NativeMethods.IsWindow(hwnd));

                    micaSeen = false;
                    micaResult = 0;
                    themeSeen = false;
                    themeResult = 0;

                    try
                    {
                        NativeMethods.EnumWindows(watchProc, IntPtr.Zero);
                    }
                    catch { }

                    bool micaResultMissing = false;
                    if (micaSeen && micaResult == wMica)
                    {
                        try { micaResultMissing = !(Registry.GetValue(ShellHelper.MyKey, "MicaLastResult", null) is int); }
                        catch { }
                    }
                    if (micaSeen && (micaResult != wMica || micaResultMissing))
                    {
                        ShellHelper.WriteDword(ShellHelper.MyKey, "MicaLastResult", micaResult);
                        wMica = micaResult;
                    }
                    if (themeSeen && themeResult != wTheme)
                    {
                        ShellHelper.WriteDword(ShellHelper.MyKey, "ThemeLastResult", themeResult);
                        wTheme = themeResult;
                    }
                };

                try { NativeMethods.EnumWindows(watchProc, IntPtr.Zero); } catch { }
                timer.Start();
                Application.Run(ctx);
                timer.Stop();

                SystemEvents.SessionSwitch -= onSessionSwitch;
                SystemEvents.PowerModeChanged -= onPowerMode;
                SystemEvents.UserPreferenceChanged -= onPrefChanged;
                if (h1 != IntPtr.Zero) NativeMethods.UnhookWinEvent(h1);
                if (h2 != IntPtr.Zero) NativeMethods.UnhookWinEvent(h2);
                if (h3 != IntPtr.Zero) NativeMethods.UnhookWinEvent(h3);
            }
        }
    }
}
