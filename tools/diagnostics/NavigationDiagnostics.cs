using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using Microsoft.Win32;
using Accessibility;

// Read-only Explorer toolbar inspection. Window titles, file paths and arbitrary
// accessibility text are deliberately not included in the report.
internal static class NavigationDiagnostics
{
    private const uint ProcessVmOperation = 0x0008, ProcessVmRead = 0x0010, ProcessQuery = 0x1000;
    private const uint MemCommit = 0x1000, MemReserve = 0x2000, MemRelease = 0x8000, PageReadWrite = 0x04;
    private const uint WmUser = 0x0400, TbGetButton = WmUser + 23, TbButtonCount = WmUser + 24, TbGetItemRect = WmUser + 29;
    private delegate bool EnumProc(IntPtr hwnd, IntPtr data);
    [DllImport("user32.dll")] private static extern bool EnumWindows(EnumProc callback, IntPtr data);
    [DllImport("user32.dll")] private static extern bool EnumChildWindows(IntPtr parent, EnumProc callback, IntPtr data);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] private static extern int GetClassName(IntPtr hwnd, StringBuilder text, int maxCount);
    [DllImport("user32.dll")] private static extern bool IsWindowVisible(IntPtr hwnd);
    [DllImport("user32.dll")] private static extern IntPtr GetParent(IntPtr hwnd);
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint processId);
    [DllImport("user32.dll", SetLastError = true)] private static extern IntPtr SendMessageTimeout(IntPtr hwnd, uint message, IntPtr wParam, IntPtr lParam, uint flags, uint timeout, out IntPtr result);
    [DllImport("kernel32.dll", SetLastError = true)] private static extern IntPtr OpenProcess(uint access, bool inherit, uint processId);
    [DllImport("kernel32.dll", SetLastError = true)] private static extern IntPtr VirtualAllocEx(IntPtr process, IntPtr address, UIntPtr size, uint allocType, uint protect);
    [DllImport("kernel32.dll", SetLastError = true)] private static extern bool VirtualFreeEx(IntPtr process, IntPtr address, UIntPtr size, uint freeType);
    [DllImport("kernel32.dll", SetLastError = true)] private static extern bool ReadProcessMemory(IntPtr process, IntPtr address, byte[] buffer, UIntPtr size, out UIntPtr read);
    [DllImport("kernel32.dll")] private static extern bool CloseHandle(IntPtr handle);
    [DllImport("oleacc.dll")] private static extern int AccessibleObjectFromWindow(IntPtr hwnd, uint objectId, ref Guid iid, [MarshalAs(UnmanagedType.Interface)] out IAccessible accessible);

    private static string ClassOf(IntPtr hwnd)
    {
        StringBuilder text = new StringBuilder(128);
        return GetClassName(hwnd, text, text.Capacity) > 0 ? text.ToString() : "";
    }
    private static bool Message(IntPtr hwnd, uint msg, int index, IntPtr param, out long value)
    {
        IntPtr result;
        bool ok = SendMessageTimeout(hwnd, msg, new IntPtr(index), param, 2, 1000, out result) != IntPtr.Zero;
        value = result.ToInt64(); return ok;
    }
    private static string SanitizeName(string value)
    {
        // Never include the full name; the accessible name can contain a folder.
        string s = (value ?? "").Trim();
        if (s.StartsWith("Back", StringComparison.OrdinalIgnoreCase)) return "Back";
        if (s.StartsWith("Forward", StringComparison.OrdinalIgnoreCase)) return "Forward";
        if (s.StartsWith("History", StringComparison.OrdinalIgnoreCase) || s.StartsWith("Recent", StringComparison.OrdinalIgnoreCase)) return "History/Recent";
        return "unclassified";
    }
    private static string AccessibilityInfoCore(IntPtr hwnd)
    {
        StringBuilder report = new StringBuilder();
        IAccessible accessible = null;
        try
        {
            Guid iid = new Guid("618736E0-3C3D-11CF-810C-00AA00389B71");
            if (AccessibleObjectFromWindow(hwnd, unchecked((uint)-4), ref iid, out accessible) < 0 || accessible == null) return "";
            int count = Math.Min(32, accessible.accChildCount);
            report.AppendLine("  Accessible children: " + count);
            for (int i = 1; i <= count; ++i)
            {
                string category;
                try { category = SanitizeName(accessible.get_accName(i)); }
                catch { category = "unavailable"; }
                report.AppendLine("    Child " + i + ": " + category);
            }
        }
        catch (Exception ex) { report.AppendLine("  Accessibility query: " + ex.GetType().Name); }
        finally { if (accessible != null && Marshal.IsComObject(accessible)) Marshal.ReleaseComObject(accessible); }
        return report.ToString();
    }
    private static void AccessibilityInfo(IntPtr hwnd, StringBuilder report)
    {
        string result = null;
        Thread worker = new Thread(delegate() { result = AccessibilityInfoCore(hwnd); });
        worker.IsBackground = true;
        worker.SetApartmentState(ApartmentState.STA);
        worker.Start();
        if (worker.Join(2000)) report.Append(result);
        else report.AppendLine("  Accessibility query timed out.");
    }
    private static void ToolbarInfo(IntPtr toolbar, StringBuilder report)
    {
        long count;
        if (!Message(toolbar, TbButtonCount, 0, IntPtr.Zero, out count) || count < 0 || count > 32)
        { report.AppendLine("  Toolbar count unavailable or outside the expected range."); return; }
        report.AppendLine("  Toolbar button count: " + count);
        AccessibilityInfo(toolbar, report);
        uint pid; GetWindowThreadProcessId(toolbar, out pid);
        IntPtr process = OpenProcess(ProcessVmOperation | ProcessVmRead | ProcessQuery, false, pid);
        if (process == IntPtr.Zero)
        { report.AppendLine("  Button details unavailable: " + new Win32Exception(Marshal.GetLastWin32Error()).Message); return; }
        IntPtr memory = IntPtr.Zero;
        try
        {
            memory = VirtualAllocEx(process, IntPtr.Zero, (UIntPtr)64, MemCommit | MemReserve, PageReadWrite);
            if (memory == IntPtr.Zero) { report.AppendLine("  Could not allocate temporary query buffer."); return; }
            int buttonSize = IntPtr.Size == 8 ? 32 : 20;
            byte[] buffer = new byte[buttonSize];
            for (int i = 0; i < count; ++i)
            {
                long received; UIntPtr bytes;
                if (!Message(toolbar, TbGetButton, i, memory, out received) || received == 0 ||
                    !ReadProcessMemory(process, memory, buffer, (UIntPtr)buttonSize, out bytes) || bytes.ToUInt64() != (ulong)buttonSize)
                { report.AppendLine("    Button " + i + ": query failed"); continue; }
                int bitmap = BitConverter.ToInt32(buffer, 0), command = BitConverter.ToInt32(buffer, 4);
                byte state = buffer[8], style = buffer[9];
                string rect = "unavailable";
                byte[] dimensions = new byte[16];
                if (Message(toolbar, TbGetItemRect, i, memory, out received) && received != 0 &&
                    ReadProcessMemory(process, memory, dimensions, (UIntPtr)16, out bytes) && bytes.ToUInt64() == 16)
                {
                    int x1 = BitConverter.ToInt32(dimensions, 0), y1 = BitConverter.ToInt32(dimensions, 4);
                    int x2 = BitConverter.ToInt32(dimensions, 8), y2 = BitConverter.ToInt32(dimensions, 12);
                    rect = x1 + "," + y1 + "," + (x2-x1) + "," + (y2-y1);
                }
                report.AppendLine("    Button " + i + ": command=" + command + ", image=" + bitmap +
                    ", state=0x" + state.ToString("X2") + ", style=0x" + style.ToString("X2") + ", bounds=" + rect);
            }
        }
        finally
        {
            if (memory != IntPtr.Zero) VirtualFreeEx(process, memory, UIntPtr.Zero, MemRelease);
            CloseHandle(process);
        }
    }
    private static string Inspect()
    {
        StringBuilder report = new StringBuilder();
        report.AppendLine("Thara Theme Explorer navigation diagnostics v1");
        try
        {
            using (RegistryKey key = Registry.LocalMachine.OpenSubKey(@"SOFTWARE\Microsoft\Windows NT\CurrentVersion"))
                report.AppendLine("Windows build: " + (key == null ? "unavailable" : Convert.ToString(key.GetValue("CurrentBuild", "unavailable"))));
            report.AppendLine("Operating system: " + (Environment.Is64BitOperatingSystem ? "64-bit" : "32-bit") + "; probe: " + (IntPtr.Size * 8) + "-bit");
            report.AppendLine("Report excludes folder names, paths, and window titles.");
            if (Environment.Is64BitOperatingSystem && IntPtr.Size != 8)
            { report.AppendLine("This probe could not match Explorer's architecture."); return report.ToString(); }
            List<IntPtr> frames = new List<IntPtr>();
            EnumWindows(delegate(IntPtr h, IntPtr data) {
                string c = ClassOf(h);
                if ((c == "CabinetWClass" || c == "ExploreWClass") && IsWindowVisible(h) && frames.Count < 5) frames.Add(h);
                return true;
            }, IntPtr.Zero);
            report.AppendLine("Visible Explorer windows inspected: " + frames.Count);
            foreach (IntPtr frame in frames)
            {
                report.AppendLine("Explorer window:");
                List<IntPtr> travel = new List<IntPtr>();
                EnumChildWindows(frame, delegate(IntPtr h, IntPtr data) {
                    string c = ClassOf(h);
                    if (c == "TravelBand") travel.Add(h);
                    else if (c == "UpBand" || c == "Address Band Root" || c == "UniversalSearchBand") report.AppendLine("  Native control: " + c);
                    return true;
                }, IntPtr.Zero);
                report.AppendLine("  Travel bands: " + travel.Count);
                foreach (IntPtr band in travel)
                {
                    report.AppendLine("  Travel band parent: " + ClassOf(GetParent(band)));
                    List<IntPtr> bars = new List<IntPtr>();
                    EnumChildWindows(band, delegate(IntPtr h, IntPtr data) { if (ClassOf(h) == "ToolbarWindow32") bars.Add(h); return true; }, IntPtr.Zero);
                    report.AppendLine("  Travel toolbars: " + bars.Count);
                    foreach (IntPtr bar in bars) ToolbarInfo(bar, report);
                }
            }
            if (frames.Count == 0) report.AppendLine("Open File Explorer using the Windows 7 / 10 layout, then click Refresh report.");
        }
        catch (Exception ex) { report.AppendLine("Diagnostic error: " + ex.GetType().Name); }
        return report.ToString();
    }
    [STAThread] private static void Main()
    {
        Application.EnableVisualStyles();
        Form form = new Form { Text = "Thara Explorer Navigation Diagnostics", StartPosition = FormStartPosition.CenterScreen,
            ClientSize = new Size(700, 500), MinimumSize = new Size(590, 400), Font = new Font("Segoe UI", 9f) };
        Label label = new Label { Dock = DockStyle.Top, Height = 54, Padding = new Padding(10),
            Text = "Open File Explorer in its Windows 7 / 10 layout, then refresh this report.\r\nThe report does not include folder names, paths or window titles." };
        TextBox output = new TextBox { Dock = DockStyle.Fill, Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Both,
            WordWrap = false, Font = new Font("Consolas", 9f) };
        FlowLayoutPanel bar = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 47, Padding = new Padding(7), FlowDirection = FlowDirection.RightToLeft };
        Button close = new Button { Text = "Close", AutoSize = true };
        Button copy = new Button { Text = "Copy report", AutoSize = true };
        Button refresh = new Button { Text = "Refresh report", AutoSize = true };
        close.Click += delegate { form.Close(); };
        copy.Click += delegate { try { Clipboard.SetText(output.Text); } catch (Exception) { MessageBox.Show(form, "Could not copy the report. Select and copy the text instead."); } };
        refresh.Click += delegate { output.Text = Inspect(); };
        bar.Controls.Add(close); bar.Controls.Add(copy); bar.Controls.Add(refresh);
        form.Controls.Add(output); form.Controls.Add(bar); form.Controls.Add(label);
        form.Shown += delegate { output.Text = Inspect(); };
        Application.Run(form);
    }
}
