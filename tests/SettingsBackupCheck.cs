using System;
using System.IO;
using TharaThemeExplorer.Core;

public static class SettingsBackupCheck
{
    private static void Check(bool cond, string msg)
    {
        if (!cond) throw new Exception(msg);
    }

    public static void Main(string[] args)
    {
        string sampleIcon = (args != null && args.Length > 0) ? Path.GetFullPath(args[0]) : null;
        SettingsBackup.Snapshot snap = new SettingsBackup.Snapshot();
        snap.Platform = "win11";
        snap.Win11ExplorerStyle = 0;
        snap.Win11ContextMenu = 0;
        snap.Win10RibbonOnWin10 = true;
        snap.Win11Choices["Compact view"] = 1;
        snap.Options[@"HKEY_CURRENT_USER\Software\TharaThemeExplorer|SyncThemeColors"] = true;
        snap.Options[@"HKEY_CURRENT_USER\Software\TharaThemeExplorer|DisableMica"] = false;
        snap.NavHidden["{f874310e-b6b7-47dc-bc84-b9e6b38f5903}"] = true;
        snap.FontFace = "JetBrains Mono";
        snap.FontSizePt = 10;
        snap.FontTargets = new bool[] { true, false, true, false, true };
        snap.NavigationFlags = NavigationStyle.HideUp | NavigationStyle.TallNavBar | NavigationStyle.CaptionLeft |
            NavigationStyle.DetailsBottom | NavigationStyle.NavGlass;

        snap.Toolbar.Enabled = 0x15;
        snap.Toolbar.Left = 0x05;
        snap.Toolbar.Right = 0x10;
        snap.Toolbar.SpacerEnabled = 0x03;
        snap.Toolbar.SpacerLeft = 0x01;
        snap.Toolbar.SpacerRight = 0x02;
        snap.Toolbar.AltBackground = true;
        snap.Toolbar.IconColor = 0x00282828;
        snap.Toolbar.TravelPositions[0] = 1;
        snap.Toolbar.TravelPositions[1] = 2;
        snap.Toolbar.TravelOrder[0] = 1;
        snap.Toolbar.TravelOrder[1] = 0;
        snap.Toolbar.TravelOrder[2] = 2;
        snap.Toolbar.Icons[0] = sampleIcon;
        snap.Toolbar.Icons[1] = @"C:\DoesNotExist\missing_icon.ico";
        snap.CustomItems.Add(new SettingsBackup.CustomItemSnapshot
        {
            Name = @"Projects ""Main"" & Work",
            Path = @"C:\Users\Test\Projects",
            IsFile = false,
            Enabled = true,
            IconPath = sampleIcon
        });

        string json = SettingsBackup.Serialize(snap);
        SettingsBackup.Snapshot rt = SettingsBackup.Deserialize(json);

        Check(rt.Version == 1, "Version mismatch");
        Check(rt.Platform == "win11", "Platform mismatch");
        Check(rt.Win11ExplorerStyle == 0 && rt.Win11ContextMenu == 0, "Win11 style mismatch");
        Check(rt.Win10RibbonOnWin10, "Win10 ribbon mismatch");
        Check(rt.Win11Choices["Compact view"] == 1, "Win11 choice mismatch");
        Check(rt.Options[@"HKEY_CURRENT_USER\Software\TharaThemeExplorer|SyncThemeColors"], "Option true mismatch");
        Check(!rt.Options[@"HKEY_CURRENT_USER\Software\TharaThemeExplorer|DisableMica"], "Option false mismatch");
        Check(rt.NavHidden["{f874310e-b6b7-47dc-bc84-b9e6b38f5903}"], "NavHidden mismatch");
        Check(rt.FontFace == "JetBrains Mono" && rt.FontSizePt == 10, "Typography font mismatch");
        Check(rt.FontTargets[0] && !rt.FontTargets[1] && rt.FontTargets[4], "Typography targets mismatch");
        Check(rt.NavigationFlags == snap.NavigationFlags, "NavigationFlags mismatch");
        Check(rt.Toolbar.Enabled == 0x15 && rt.Toolbar.Left == 0x05 && rt.Toolbar.Right == 0x10, "Toolbar bits mismatch");
        Check(rt.Toolbar.SpacerEnabled == 0x03 && rt.Toolbar.AltBackground && rt.Toolbar.IconColor == 0x00282828, "Toolbar style mismatch");
        Check(rt.Toolbar.TravelPositions[0] == 1 && rt.Toolbar.TravelPositions[1] == 2, "TravelPositions mismatch");
        Check(rt.Toolbar.TravelOrder[0] == 1 && rt.Toolbar.TravelOrder[1] == 0 && rt.Toolbar.TravelOrder[2] == 2, "TravelOrder mismatch");
        Check(rt.Toolbar.Icons[0] == sampleIcon, "Valid icon path mismatch");
        Check(rt.Toolbar.Icons[1] == null, "Missing icon should safely degrade to null");
        Check(rt.CustomItems.Count == 1 && rt.CustomItems[0].Name == @"Projects ""Main"" & Work" &&
            rt.CustomItems[0].Path == @"C:\Users\Test\Projects" && rt.CustomItems[0].Enabled && rt.CustomItems[0].IconPath == sampleIcon, "CustomItem mismatch");

        ToolbarLayoutState state = new ToolbarLayoutState(new ToolbarConfig());
        int changedCount = 0;
        state.Changed += delegate { changedCount++; };
        state.LoadFrom(rt.Toolbar);
        Check(changedCount == 1 && state.Enabled == 0x15 && state.Right == 0x10 && state.SpacerRight == 0x02, "LoadFrom failed");

        bool rejectedBad = false;
        try { SettingsBackup.Deserialize("{\"version\": 99}"); }
        catch (InvalidDataException) { rejectedBad = true; }
        Check(rejectedBad, "Expected unsupported version rejection");

        Console.WriteLine("PASS SettingsBackup round-trips all tabs, escaped paths, layout reload, and rejects invalid versions");
    }
}
