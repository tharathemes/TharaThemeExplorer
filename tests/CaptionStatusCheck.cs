using System;
using TharaThemeExplorer.Core;

public static class CaptionStatusCheck
{
    private static void Check(bool value)
    {
        if (!value) throw new Exception("Caption status check failed.");
    }

    public static void Main()
    {
        int caption = NavigationStyle.CaptionLeft;
        Check(NavigationStyle.WindowMessage(caption, 0) != null);
        Check(NavigationStyle.WindowMessage(caption, 1) != null);
        Check(NavigationStyle.WindowMessage(caption, 1 | 128) == null);
        Check(NavigationStyle.WindowMessage(caption | NavigationStyle.HideSearch, 1 | 8 | 128) == null);
        Check(NavigationStyle.WindowMessage(caption | NavigationStyle.HideSearch, 1 | 8) != null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.HideAddress, 1) != null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.HideAddress | NavigationStyle.HideSearch, 1 | 8 | 16) == null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.HideAddress | NavigationStyle.HideSearch, 1 | 16) != null);
        int travel = NavigationStyle.HideBack | NavigationStyle.HideForward | NavigationStyle.HideHistory;
        Check(NavigationStyle.WindowMessage(travel, 1 | 256 | 512 | 1024) == null);
        Check(NavigationStyle.WindowMessage(travel, 1 | 512 | 1024) != null);
        Check(NavigationStyle.WindowMessage(travel, 1 | 256 | 1024) != null);
        Check(NavigationStyle.WindowMessage(travel, 1 | 256 | 512) != null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.TravelReorder, 1 | 4096) == null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.TravelReorder, 1) != null);
        Check(NavigationStyle.WindowMessage(travel | NavigationStyle.TravelReorder, 1 | 2048) == null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.TallNavBar, 1 | 8192) == null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.TallNavBar, 1) != null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.TallNavBar, 1 | 2048) == null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.DetailsBottom, 1 | 16384) == null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.DetailsBottom, 1) != null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.DetailsBottom, 1 | 2048) == null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.NavGlass, 1 | 32768) == null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.NavGlass, 1) != null);
        Check(NavigationStyle.WindowMessage(NavigationStyle.NavGlass, 1 | 2048) == null);
        Check(NavigationStyle.WindowMessage(0, 0) == null);
        Console.WriteLine("PASS caption status reports failures only and composes with other navigation options");
    }
}
