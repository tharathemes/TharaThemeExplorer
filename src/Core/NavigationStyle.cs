using System;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Security.Principal;
using Microsoft.Win32;

namespace TharaThemeExplorer.Core
{
    internal static class NavigationStyle
    {
        internal const int HideUp = 1, HideSearch = 16, FileToolbar = 64, CaptionLeft = 128, HideAddress = 256,
            HideBack = 512, HideForward = 1024, HideHistory = 2048, TravelReorder = 4096, TallNavBar = 8192,
            DetailsBottom = 16384, NavGlass = 32768;
        private const int Supported = HideUp | HideSearch | FileToolbar | CaptionLeft | HideAddress | HideBack | HideForward | HideHistory | TravelReorder | TallNavBar | DetailsBottom | NavGlass;
        private const int LegacyGlass = 2 | 4 | 8;
        internal const string Key = ShellHelper.MyKey + @"\NavigationStyle";
        internal const string Id = "{9E2F7198-4575-4569-B4C6-A56905EEAF86}";
        internal const string ClassKey = @"SOFTWARE\Classes\CLSID\" + Id;
        internal const string BrowserKey = @"SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Browser Helper Objects\" + Id;
        private const string Label = "Thara Theme Explorer File Explorer Extension";
        private const string Owner = "Thara.NavigationStyle.1";
        private const string OwnerName = "TharaNavigationOwner";
        private const string WindowStatus = "TharaThemeExplorer.Navigation.1";
        private const string WindowVersionProp = "TharaThemeExplorer.Navigation.Ver";
        internal const int ExpectedExtensionBuild = 62;

        internal enum ExtensionLoadState
        {
            NotInstalled,
            UpdateNeeded,
            RestartNeeded,
            LoadedActive,
            ReadyIdle
        }

        internal sealed class ExtensionRuntimeInfo
        {
            public ExtensionLoadState State;
            public string BadgeText;
            public string Tooltip;
        }

        [StructLayout(LayoutKind.Sequential)]
        private struct SystemInfo
        {
            public ushort Architecture, Reserved;
            public uint PageSize;
            public IntPtr MinimumAddress, MaximumAddress;
            public UIntPtr ProcessorMask;
            public uint Processors, ProcessorType, Granularity;
            public ushort Level, Revision;
        }

        [DllImport("kernel32.dll")]
        private static extern void GetNativeSystemInfo(out SystemInfo info);
        [DllImport("kernel32.dll", SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        private static extern bool IsWow64Process2(IntPtr process, out ushort processMachine, out ushort nativeMachine);
        [DllImport("user32.dll", CharSet = CharSet.Unicode)]
        private static extern IntPtr GetProp(IntPtr window, string name);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern bool MoveFileEx(string existing, string destination, int flags);

        internal static string ArchitectureName(int value)
        {
            switch (value)
            {
                case 0: return "x86";
                case 9: return "x64";
                case 12: return "arm64";
                default: throw new PlatformNotSupportedException("Explorer uses an unsupported processor architecture.");
            }
        }
        private static string Architecture()
        {
            try
            {
                ushort guest, native;
                if (IsWow64Process2(new IntPtr(-1), out guest, out native))
                {
                    switch (native)
                    {
                        case 0x014c: return "x86";
                        case 0x8664: return "x64";
                        case 0xaa64: return "arm64";
                    }
                }
            }
            catch (EntryPointNotFoundException) { /* Early Windows 10 builds use SYSTEM_INFO. */ }
            SystemInfo si;
            GetNativeSystemInfo(out si);
            return ArchitectureName(si.Architecture);
        }
        private static RegistryKey Machine()
        {
            return RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,
                Architecture() == "x86" ? RegistryView.Registry32 : RegistryView.Registry64);
        }
        private static string InstallDirectory(RegistryKey machine)
        {
            using (RegistryKey windows = machine.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion"))
            {
                string dir = windows == null ? null : windows.GetValue("ProgramFilesDir") as string;
                if (string.IsNullOrEmpty(dir) || !Path.IsPathRooted(dir))
                    throw new IOException("Windows did not supply its native Program Files directory.");
                return Path.Combine(dir, "Thara Theme Explorer");
            }
        }
        private static string LegacyInstallDirectory(RegistryKey machine)
        {
            using (RegistryKey windows = machine.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion"))
            {
                string dir = windows == null ? null : windows.GetValue("ProgramFilesDir") as string;
                if (string.IsNullOrEmpty(dir) || !Path.IsPathRooted(dir)) return null;
                return Path.Combine(dir, "TharaThemeExplorer.Navigation");
            }
        }
        internal static int Read()
        {
            object value = Registry.GetValue(Key, "Options", 0);
            return value is int ? (int)value & Supported : 0;
        }
        internal static bool RemoveLegacyGlass()
        {
            object value = Registry.GetValue(Key, "Options", null);
            if (!(value is int) || ((int)value & LegacyGlass) == 0) return false;
            Registry.SetValue(Key, "Options", (int)value & ~LegacyGlass, RegistryValueKind.DWord);
            return true;
        }
        internal static void Save(int flags)
        {
            if ((flags & ~Supported) != 0) throw new ArgumentOutOfRangeException("flags");
            Registry.SetValue(Key, "Options", flags, RegistryValueKind.DWord);
        }
        private static string Digest(Stream data)
        {
            using (SHA256 sha = SHA256.Create())
                return BitConverter.ToString(sha.ComputeHash(data)).Replace("-", "").ToLowerInvariant();
        }
        private static Stream Payload(string architecture)
        {
            Stream s = Assembly.GetExecutingAssembly().GetManifestResourceStream("Thara.Navigation." + architecture + ".dll");
            if (s == null) throw new InvalidDataException("The File Explorer extension for " + architecture + " is missing.");
            return s;
        }
        private static string PayloadPrefix(RegistryKey machine, string architecture)
        {
            using (Stream data = Payload(architecture))
                return Path.Combine(InstallDirectory(machine), "Explorer Extraction-" + architecture + "-" + Digest(data) + "-");
        }
        internal static bool IsDeployment(string path, string prefix)
        {
            Guid tag;
            return path != null && path.StartsWith(prefix, StringComparison.OrdinalIgnoreCase) &&
                path.EndsWith(".dll", StringComparison.OrdinalIgnoreCase) && path.Length == prefix.Length + 36 &&
                Guid.TryParseExact(path.Substring(prefix.Length, 32), "N", out tag);
        }
        private static bool Owned(RegistryKey key)
        {
            return key != null && string.Equals(key.GetValue(OwnerName) as string, Owner, StringComparison.Ordinal);
        }
        internal static bool Installed()
        {
            try { using (RegistryKey machine = Machine()) return IsInstalledIn(machine, Architecture()); }
            catch { return false; }
        }
        internal static bool IsInstalledIn(RegistryKey machine, string architecture)
        {
            using (RegistryKey cls = machine.OpenSubKey(ClassKey))
            using (RegistryKey bho = machine.OpenSubKey(BrowserKey))
            using (RegistryKey dll = machine.OpenSubKey(ClassKey + @"\InprocServer32"))
            {
                if (!Owned(cls) || !Owned(bho) || dll == null) return false;
                string path = dll.GetValue(null) as string;
                string prefix = PayloadPrefix(machine, architecture);
                return IsDeployment(path, prefix) && MatchesPayload(path, architecture) &&
                    string.Equals(dll.GetValue("ThreadingModel") as string, "Apartment", StringComparison.Ordinal);
            }
        }
        internal static bool Registered()
        {
            try { using (RegistryKey machine = Machine()) using (RegistryKey cls = machine.OpenSubKey(ClassKey)) return Owned(cls); }
            catch { return false; }
        }
        private static void CheckOwnership(RegistryKey machine, string name)
        {
            using (RegistryKey key = machine.OpenSubKey(name))
                if (key != null && !Owned(key)) throw new IOException("Another component owns this registration.");
        }
        private static bool IsAdmin()
        {
            using (WindowsIdentity user = WindowsIdentity.GetCurrent())
                return new WindowsPrincipal(user).IsInRole(WindowsBuiltInRole.Administrator);
        }
        internal static void Configure(bool install)
        {
            if (install && Installed()) return;
            if (IsAdmin()) { ModifyMachine(install); return; }
            ProcessStartInfo psi = new ProcessStartInfo(ShellHelper.MyExe,
                install ? "/install-navigation" : "/remove-navigation") { UseShellExecute = true, Verb = "runas" };
            try
            {
                using (Process process = Process.Start(psi))
                {
                    if (process == null) throw new IOException("Windows could not start File Explorer extension setup.");
                    process.WaitForExit();
                    if (process.ExitCode != 0) throw new IOException("File Explorer extension setup failed (" + process.ExitCode + ").");
                }
            }
            catch (Win32Exception ex)
            {
                if (ex.NativeErrorCode == 1223) throw new OperationCanceledException("File Explorer extension setup was canceled.");
                throw;
            }
        }
        internal static int RunSetup(bool install)
        {
            try
            {
                if (!IsAdmin()) return 5;
                ModifyMachine(install);
                return 0;
            }
            catch (Exception ex)
            {
                System.Windows.Forms.MessageBox.Show(ex.Message, "File Explorer Extension",
                    System.Windows.Forms.MessageBoxButtons.OK, System.Windows.Forms.MessageBoxIcon.Error);
                return 1;
            }
        }
        private static void CheckDirectory(string dir)
        {
            if (Directory.Exists(dir) && (File.GetAttributes(dir) & FileAttributes.ReparsePoint) != 0)
                throw new IOException("The navigation extension directory is a link. Setup stopped.");
        }
        private static void CheckFile(string path)
        {
            if ((File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0)
                throw new IOException("The navigation extension file is a link. Setup stopped.");
        }
        private static void RemoveOwned(RegistryKey machine, string name)
        {
            CheckOwnership(machine, name);
            machine.DeleteSubKeyTree(name, false);
        }
        private static bool MatchesPayload(string path, string architecture)
        {
            if (!File.Exists(path)) return false;
            CheckFile(path);
            using (Stream file = File.OpenRead(path))
            using (Stream original = Payload(architecture))
                return string.Equals(Digest(file), Digest(original), StringComparison.Ordinal);
        }
        private static void InstallFile(string path, string architecture)
        {
            if (File.Exists(path))
            {
                if (!MatchesPayload(path, architecture))
                    throw new InvalidDataException("The installed navigation extension file could not be verified.");
                return;
            }
            string temp = Path.Combine(Path.GetDirectoryName(path), Guid.NewGuid().ToString("N") + ".tmp");
            try
            {
                using (Stream source = Payload(architecture))
                using (FileStream file = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                    source.CopyTo(file);
                File.Move(temp, path);
            }
            finally { if (File.Exists(temp)) File.Delete(temp); }
        }
        private static void CleanupMatching(string dir, string pattern, string regex, string retained)
        {
            if (!Directory.Exists(dir)) return;
            foreach (string f in Directory.GetFiles(dir, pattern))
            {
                string name = Path.GetFileName(f);
                if (!System.Text.RegularExpressions.Regex.IsMatch(name, regex) ||
                    string.Equals(f, retained, StringComparison.OrdinalIgnoreCase)) continue;
                CheckFile(f);
                try { File.Delete(f); }
                catch (IOException) { if (!MoveFileEx(f, null, 4)) throw; }
                catch (UnauthorizedAccessException) { if (!MoveFileEx(f, null, 4)) throw; }
            }
        }
        private static void CleanupFiles(string dir, string retained)
        {
            CleanupMatching(dir, "Explorer Extraction-*.dll",
                @"\AExplorer Extraction-(x86|x64|arm64)-[a-f0-9]{64}-[a-f0-9]{32}\.dll\z", retained);
            CleanupMatching(dir, "Navigation-*.dll",
                @"\ANavigation-(x86|x64|arm64)-[a-f0-9]{64}-[a-f0-9]{32}\.dll\z", retained);
        }
        private static void CleanupLegacyInstall(RegistryKey machine, string retained)
        {
            string legacyDir = LegacyInstallDirectory(machine);
            if (string.IsNullOrEmpty(legacyDir) || !Directory.Exists(legacyDir)) return;
            CheckDirectory(legacyDir);
            CleanupFiles(legacyDir, retained);
            if (Directory.GetFileSystemEntries(legacyDir).Length == 0)
                Directory.Delete(legacyDir);
        }
        private static void ModifyMachine(bool install)
        {
            using (RegistryKey machine = Machine()) ConfigureRegistration(machine, install, Architecture());
        }
        internal static void ConfigureRegistration(RegistryKey machine, bool install, string arch)
        {
            // An exclusively opened file in Program Files serializes setup across user sessions.
            string dir = InstallDirectory(machine);
            CheckDirectory(dir);
            if (install) Directory.CreateDirectory(dir);
            if (!Directory.Exists(dir))
            {
                if (!install)
                {
                    CheckOwnership(machine, BrowserKey); CheckOwnership(machine, ClassKey);
                    RemoveOwned(machine, BrowserKey); RemoveOwned(machine, ClassKey);
                }
                return;
            }
            CheckDirectory(dir);
            string lockPath = Path.Combine(dir, "setup.lock");
            if (File.Exists(lockPath)) CheckFile(lockPath);
            using (FileStream guard = new FileStream(lockPath, FileMode.OpenOrCreate, FileAccess.ReadWrite, FileShare.None,
                512, FileOptions.DeleteOnClose))
            {
                CheckOwnership(machine, ClassKey); CheckOwnership(machine, BrowserKey);
                if (!install)
                {
                    RemoveOwned(machine, BrowserKey); RemoveOwned(machine, ClassKey); CleanupFiles(dir, null); CleanupLegacyInstall(machine, null);
                }
                else
                {
                    bool priorClass, priorBho;
                    string oldFile = null;
                    using (RegistryKey c = machine.OpenSubKey(ClassKey)) priorClass = c != null;
                    using (RegistryKey b = machine.OpenSubKey(BrowserKey)) priorBho = b != null;
                    using (RegistryKey d = machine.OpenSubKey(ClassKey + @"\InprocServer32"))
                        if (d != null) oldFile = d.GetValue(null) as string;
                    string prefix = PayloadPrefix(machine, arch);
                    string file = IsDeployment(oldFile, prefix) && MatchesPayload(oldFile, arch) ? oldFile : prefix + Guid.NewGuid().ToString("N") + ".dll";
                    InstallFile(file, arch);
                    try
                    {
                        using (RegistryKey c = machine.CreateSubKey(ClassKey))
                        {
                            c.SetValue(OwnerName, Owner); c.SetValue(null, Label);
                            using (RegistryKey d = c.CreateSubKey("InprocServer32"))
                            {
                                d.SetValue(null, file); d.SetValue("ThreadingModel", "Apartment");
                            }
                        }
                        using (RegistryKey b = machine.CreateSubKey(BrowserKey))
                        {
                            b.SetValue(OwnerName, Owner); b.SetValue("NoInternetExplorer", 1, RegistryValueKind.DWord);
                        }
                    }
                    catch
                    {
                        if (!priorBho) machine.DeleteSubKeyTree(BrowserKey, false);
                        if (!priorClass) machine.DeleteSubKeyTree(ClassKey, false);
                        else if (oldFile != null)
                            using (RegistryKey d = machine.CreateSubKey(ClassKey + @"\InprocServer32")) d.SetValue(null, oldFile);
                        if (!string.Equals(oldFile, file, StringComparison.OrdinalIgnoreCase)) CleanupFiles(dir, oldFile);
                        throw;
                    }
                    CleanupFiles(dir, file);
                    CleanupLegacyInstall(machine, file);
                }
            }
            if (!install && Directory.Exists(dir) && Directory.GetFileSystemEntries(dir).Length == 0) Directory.Delete(dir);
        }
        internal static string WindowMessage(int requested, int status)
        {
            if (requested == 0) return null;
            if ((status & 1) == 0) return "An Explorer window has not loaded the File Explorer extension. Reopen it.";
            if ((requested & HideUp) != 0 && (status & 4) == 0)
                return (status & 2) != 0 ? "Explorer could not hide its Up button." : "Click the Explorer address bar to locate the Up button.";
            if ((requested & HideSearch) != 0 && (status & 8) == 0)
                return "Explorer could not hide the Search box in this window.";
            if ((requested & HideAddress) != 0 && (status & 16) == 0)
                return "Explorer could not hide the address bar in this window.";
            if ((requested & HideBack) != 0 && (status & (256 | 2048)) == 0)
                return "Explorer could not hide the Back button in this window.";
            if ((requested & HideForward) != 0 && (status & (512 | 2048)) == 0)
                return "Explorer could not hide the Forward button in this window.";
            if ((requested & HideHistory) != 0 && (status & (1024 | 2048)) == 0)
                return "Explorer could not hide the history arrow in this window.";
            if ((requested & TravelReorder) != 0 && (status & (4096 | 2048)) == 0)
                return "Explorer could not reorder its navigation buttons in this window.";
            if ((requested & FileToolbar) != 0 && (status & (32 | 64)) == 0)
                return "File command buttons could not be added to this Explorer window.";
            if ((requested & CaptionLeft) != 0 && (status & 128) == 0)
                return "Title-bar buttons could not be moved safely in this Explorer window.";
            if ((requested & TallNavBar) != 0 && (status & (8192 | 2048)) == 0)
                return "Explorer could not apply the tall navigation bar in this window.";
            if ((requested & DetailsBottom) != 0 && (status & (16384 | 2048)) == 0)
                return "Explorer could not apply the bottom details pane in this window.";
            if ((requested & NavGlass) != 0 && (status & (32768 | 2048)) == 0)
                return "Explorer could not apply glass on the navigation bar in this window.";
            return null;
        }
        internal static string FindWindowError(int requested)
        {
            if (requested == 0) return null;
            string error = null;
            NativeMethods.EnumWindows(delegate(IntPtr h, IntPtr unused)
            {
                if (NativeMethods.IsWindowVisible(h) && ShellHelper.IsExplorerFrame(h))
                    error = WindowMessage(requested, unchecked((int)GetProp(h, WindowStatus).ToInt64()));
                return error == null;
            }, IntPtr.Zero);
            return error;
        }

        internal static string RegisteredDllPath()
        {
            try
            {
                using (RegistryKey machine = Machine())
                using (RegistryKey cls = machine.OpenSubKey(ClassKey))
                using (RegistryKey dll = machine.OpenSubKey(ClassKey + @"\InprocServer32"))
                {
                    if (!Owned(cls) || dll == null) return null;
                    return dll.GetValue(null) as string;
                }
            }
            catch { return null; }
        }

        internal static ExtensionRuntimeInfo InspectExtensionRuntime(bool restartPending)
        {
            string appVer = "3.0.0";
            bool registered = Registered();
            bool ready = registered && Installed();

            if (!registered)
            {
                return new ExtensionRuntimeInfo
                {
                    State = ExtensionLoadState.NotInstalled,
                    BadgeText = "Not installed",
                    Tooltip = "File Explorer extension is not installed. Click Add to register v" + appVer + "."
                };
            }
            if (!ready)
            {
                return new ExtensionRuntimeInfo
                {
                    State = ExtensionLoadState.UpdateNeeded,
                    BadgeText = "Update available · v" + appVer,
                    Tooltip = "An older extension registration is present on disk. Click Update and restart Explorer."
                };
            }
            if (restartPending)
            {
                return new ExtensionRuntimeInfo
                {
                    State = ExtensionLoadState.RestartNeeded,
                    BadgeText = "Restart Explorer needed",
                    Tooltip = "v" + appVer + " is installed on disk. Click Restart Explorer so explorer.exe loads it."
                };
            }

            string registeredPath = RegisteredDllPath();
            bool loadedCurrent = false;
            bool loadedOther = false;
            string loadedPath = null;

            try
            {
                foreach (Process proc in Process.GetProcessesByName("explorer"))
                {
                    try
                    {
                        foreach (ProcessModule mod in proc.Modules)
                        {
                            string file = mod.FileName;
                            if (string.IsNullOrEmpty(file)) continue;
                            string name = Path.GetFileName(file);
                            if (!name.StartsWith("Explorer Extraction-", StringComparison.OrdinalIgnoreCase) &&
                                file.IndexOf("TharaThemeExplorer.Navigation", StringComparison.OrdinalIgnoreCase) < 0)
                                continue;
                            loadedPath = file;
                            if (!string.IsNullOrEmpty(registeredPath) &&
                                string.Equals(file, registeredPath, StringComparison.OrdinalIgnoreCase))
                                loadedCurrent = true;
                            else
                                loadedOther = true;
                        }
                    }
                    catch { }
                    finally { proc.Dispose(); }
                }
            }
            catch { }

            int winVer = 0;
            bool hasVisibleExplorer = false;
            try
            {
                NativeMethods.EnumWindows(delegate(IntPtr h, IntPtr unused)
                {
                    if (NativeMethods.IsWindowVisible(h) && ShellHelper.IsExplorerFrame(h))
                    {
                        hasVisibleExplorer = true;
                        int v = unchecked((int)GetProp(h, WindowVersionProp).ToInt64());
                        if (v > winVer) winVer = v;
                    }
                    return true;
                }, IntPtr.Zero);
            }
            catch { }

            if (loadedOther || (hasVisibleExplorer && Read() != 0 && winVer > 0 && winVer != ExpectedExtensionBuild))
            {
                return new ExtensionRuntimeInfo
                {
                    State = ExtensionLoadState.RestartNeeded,
                    BadgeText = "Restart Explorer needed",
                    Tooltip = "v" + appVer + " is installed, but Explorer still holds an earlier module (" +
                        (winVer > 0 ? "build " + winVer : Path.GetFileName(loadedPath ?? "previous DLL")) + ")."
                };
            }
            if (loadedCurrent || winVer == ExpectedExtensionBuild)
            {
                return new ExtensionRuntimeInfo
                {
                    State = ExtensionLoadState.LoadedActive,
                    BadgeText = "Loaded · v" + appVer,
                    Tooltip = "Extension v" + appVer + " is loaded and active inside Explorer."
                };
            }
            if (hasVisibleExplorer && Read() != 0)
            {
                return new ExtensionRuntimeInfo
                {
                    State = ExtensionLoadState.RestartNeeded,
                    BadgeText = "Restart Explorer needed",
                    Tooltip = "Open Explorer windows have not loaded v" + appVer + " yet. Click Restart Explorer."
                };
            }
            return new ExtensionRuntimeInfo
            {
                State = ExtensionLoadState.ReadyIdle,
                BadgeText = "Ready · v" + appVer,
                Tooltip = "Extension v" + appVer + " is installed on disk and will load when Explorer opens a folder."
            };
        }
    }
}
