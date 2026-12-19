using System;
using System.Collections.Generic;
using TharaThemeExplorer.Core;

public static class ThemeColorSyncCheck
{
    private static void Check(bool value, string message)
    {
        if (!value) throw new Exception(message);
    }

    public static void Main()
    {
        // Desktop fill (1) and unassigned slot (25) must never be modified.
        foreach (int id in ThemeColorSync.SyncIndices)
        {
            Check(id != 1 && id != 25, "Unexpected SysColor index " + id);
        }
        Check(Array.IndexOf(ThemeColorSync.SyncIndices, 5) >= 0, "Missing COLOR_WINDOW");
        Check(Array.IndexOf(ThemeColorSync.SyncIndices, 8) >= 0, "Missing COLOR_WINDOWTEXT");
        Check(Array.IndexOf(ThemeColorSync.SyncIndices, 15) >= 0, "Missing COLOR_BTNFACE");
        Check(Array.IndexOf(ThemeColorSync.SyncIndices, 18) >= 0, "Missing COLOR_BTNTEXT");

        // ComputeColorDiff emits only indices whose low 24-bit COLORREF differs.
        Dictionary<int, int> current = new Dictionary<int, int>();
        Dictionary<int, int> target = new Dictionary<int, int>();
        foreach (int id in ThemeColorSync.SyncIndices)
        {
            current[id] = 0x00282828;
            target[id] = 0x00282828;
        }
        current[15] = 0x00F0F0F0; // BtnFace reset by DefaultColors
        current[5] = 0x00FFFFFF;  // Window reset by DefaultColors
        current[8] = unchecked((int)0xFF000000);  // WindowText with non-zero upper byte
        target[8] = 0x00B2DBEB;
        target[4] = unchecked((int)0xFF282828); // Identical 24-bit RGB despite upper bits

        int[] outIds;
        int[] outColors;
        ThemeColorSync.ComputeColorDiff(ThemeColorSync.SyncIndices, id => current[id], id => target[id], out outIds, out outColors);
        Check(outIds.Length == 3 && outColors.Length == 3, "Expected exactly 3 changed SysColors, got " + outIds.Length);
        Check(outIds[0] == 5 && outColors[0] == 0x00282828, "Expected Window change");
        Check(outIds[1] == 8 && outColors[1] == 0x00B2DBEB, "Expected WindowText change");
        Check(outIds[2] == 15 && outColors[2] == 0x00282828, "Expected BtnFace change");

        // Desktop index (1) passed manually is still skipped.
        ThemeColorSync.ComputeColorDiff(new int[] { 1, 15 }, id => id == 1 ? 0x111111 : 0xF0F0F0, id => 0x282828, out outIds, out outColors);
        Check(outIds.Length == 1 && outIds[0] == 15, "Desktop color index 1 must be skipped");

        // Luminance & watcher dialog classification checks.
        Check(ThemeColorSync.IsDarkColor(0x00282828), "Expected #282828 to be detected as dark");
        Check(!ThemeColorSync.IsDarkColor(0x00F0F0F0), "Expected #F0F0F0 to be detected as light");
        Check(!ThemeColorSync.IsDarkColor(0x00FFFFFF), "Expected #FFFFFF to be detected as light");
        Check(Watcher.IsThemeDialogClass("#32770"), "Expected #32770 dialogs (Run, winver, Folder Options, MessageBox) matched");
        Check(Watcher.IsThemeDialogClass("OperationStatusWindow"), "Expected OperationStatusWindow matched");
        Check(Watcher.IsThemeDialogClass("TaskDialog"), "Expected TaskDialog matched");
        Check(Watcher.IsThemeDialogClass("WFS_MainFrame"), "Expected WFS_MainFrame matched");
        Check(!Watcher.IsThemeDialogClass("Chrome_WidgetWin_1"), "Unexpected match for third-party browser class");

        int cap, txt, brd;
        bool isDark;
        ThemeColorSync.BuildDialogPalette(0x00282828, 0x002D353B, 0x00E0E0E0, 0x002D353B, out cap, out txt, out brd, out isDark);
        Check(isDark && cap == 0x002D353B && txt == 0x00E0E0E0 && brd != cap, "Expected dark extended dialog palette with visible border contrast");
        ThemeColorSync.BuildDialogPalette(0x00FFFFFF, 0x00F0F0F0, 0x00101010, 0x00C0C0C0, out cap, out txt, out brd, out isDark);
        Check(!isDark && cap == 0x00F0F0F0 && txt == 0x00101010 && brd == 0x00C0C0C0, "Expected light extended dialog palette");
        Check(Watcher.ParseWatcherExePath("\"C:\\Apps\\TharaThemeExplorer.exe\" /watch") == "C:\\Apps\\TharaThemeExplorer.exe",
            "Expected ParseWatcherExePath extraction");
        Check(Watcher.IsCaptionLeftBounds(474, 7, 56), "Expected left caption bounds (7..56 in 474) detected as left");
        Check(!Watcher.IsCaptionLeftBounds(474, 418, 467), "Expected right caption bounds (418..467 in 474) detected as right");

        Console.WriteLine("PASS ThemeColorSync diffs only mismatched SysColors, masks upper bits, detects dark theme & dialog targets");
    }
}
