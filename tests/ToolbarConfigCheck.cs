using System;
using Microsoft.Win32;
using TharaThemeExplorer.Core;
namespace TharaThemeExplorer.Core
{
    internal static class NavigationStyle
    {
        internal const int FileToolbar = 64;
        internal const string Key = @"HKEY_CURRENT_USER\Software\TharaThemeExplorerAltBgIsolatedTest";
        internal static int Read() { return FileToolbar; }
    }
}
public static class ToolbarConfigCheck
{
    private static void Check(bool ok) { if (!ok) throw new Exception("Toolbar configuration check failed"); }
    public static void Main()
    {
        const string subkey = @"Software\TharaThemeExplorerAltBgIsolatedTest";
        try
        {
            Registry.CurrentUser.DeleteSubKeyTree(subkey, false);
            Check(!ToolbarConfig.Read().AltBackground);
            // Legacy Right=0 meant before the address bar: now Middle.
            Registry.SetValue(NavigationStyle.Key, "ToolbarEnabled", 7, RegistryValueKind.DWord);
            Registry.SetValue(NavigationStyle.Key, "ToolbarRight", 2, RegistryValueKind.DWord);
            ToolbarConfig old = ToolbarConfig.Read();
            Check(old.Left == 0 && old.Right == 2 && old.IconColor == -1);
            for (int i = 0; i < ToolbarConfig.Count; ++i) Check(old.Order[i] == i);
            Check(ToolbarConfig.Count == 9 && (old.Enabled & (3 << 7)) == 0);
            ToolbarConfig settings = new ToolbarConfig { Enabled = 7, Left = 1, Right = 2, AltBackground = true };
            settings.Save();
            ToolbarConfig loaded = ToolbarConfig.Read();
            Check(settings.Same(loaded) && loaded.Left == 1 && loaded.Right == 2 && loaded.AltBackground && loaded.Clone().Same(loaded));
            loaded.Left = 4; Check(!settings.Same(loaded)); loaded.Left = 1;
            loaded.AltBackground = false;
            Check(!settings.Same(loaded));
            loaded.Save();
            Check(!ToolbarConfig.Read().AltBackground && ToolbarConfig.Read().Enabled == 7);
            Registry.SetValue(NavigationStyle.Key, "ToolbarLeft", 3, RegistryValueKind.DWord);
            Check(ToolbarConfig.Read().Left == 1 && ToolbarConfig.Read().Right == 2);
            Registry.SetValue(NavigationStyle.Key, "ToolbarAltBackground", 2, RegistryValueKind.DWord);
            Check(!ToolbarConfig.Read().AltBackground);
            settings.IconColor = 0x00563412;
            settings.Order[0] = 8; settings.Order[8] = 0;
            settings.Enabled = 0x1ff;
            settings.Save();
            loaded = ToolbarConfig.Read();
            Check(settings.Same(loaded) && loaded.IconColor == 0x00563412 && loaded.Order[0] == 8 && loaded.Order[8] == 0);
            ToolbarConfig copy = loaded.Clone(); copy.Order[0] = 0;
            Check(!copy.Same(loaded) && loaded.Order[0] == 8);
            loaded.IconColor = -1; loaded.Save(); Check(ToolbarConfig.Read().IconColor == -1);
            Registry.SetValue(NavigationStyle.Key, "ToolbarOrder", " ViewMode, Copy, Copy, missing, CUT ", RegistryValueKind.String);
            int[] order = ToolbarConfig.Read().Order;
            Check(order[0] == 8 && order[1] == 0 && order[2] == 2 && order[3] == 1 && order[8] == 7);
            loaded = ToolbarConfig.Read(); loaded.Order[1] = loaded.Order[0];
            bool rejected = false; try { loaded.Save(); } catch (ArgumentException) { rejected = true; }
            Check(rejected);
            Registry.SetValue(NavigationStyle.Key, "ToolbarIconColor", -2, RegistryValueKind.DWord);
            Check(ToolbarConfig.Read().IconColor == -1);
            // Space container persistence and TravelOrder normalization keep History last before Up.
            ToolbarConfig sp = ToolbarConfig.Read();
            sp.SpacerEnabled = 5; sp.SpacerLeft = 1; sp.SpacerRight = 4;
            sp.TravelOrder[0] = 1; sp.TravelOrder[1] = 2; sp.TravelOrder[2] = 0;
            sp.Save();
            ToolbarConfig withSpacers = ToolbarConfig.Read();
            Check(withSpacers.SpacerEnabled == 5 && withSpacers.SpacerLeft == 1 && withSpacers.SpacerRight == 4);
            Check(withSpacers.UsesToolbarBands());
            Check(withSpacers.TravelOrder[0] == 1 && withSpacers.TravelOrder[1] == 0 && withSpacers.TravelOrder[2] == 2);
            Console.WriteLine("PASS position migration, three-way persistence, spacers, clone, change detection, and invalid values");
        }
        finally { Registry.CurrentUser.DeleteSubKeyTree(subkey, false); }
    }
}
