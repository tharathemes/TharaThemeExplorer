using System;
using System.Reflection;
using TharaThemeExplorer.Core;

public static class AdvanceStateCheck
{
    public static void Main()
    {
        FieldInfo field = typeof(NavigationStyle).GetField("Supported", BindingFlags.NonPublic | BindingFlags.Static);
        int flags = (int)field.GetRawConstantValue();
        int kept = NavigationStyle.HideUp | NavigationStyle.HideSearch | NavigationStyle.FileToolbar | NavigationStyle.CaptionLeft | NavigationStyle.HideAddress |
            NavigationStyle.HideBack | NavigationStyle.HideForward | NavigationStyle.HideHistory | NavigationStyle.TravelReorder | NavigationStyle.TallNavBar |
            NavigationStyle.DetailsBottom | NavigationStyle.NavGlass;
        if (flags != kept || (flags & 32) != 0) throw new Exception("Incorrect supported extension flags.");
        bool rejected = false;
        try { NavigationStyle.Save(32); }
        catch (ArgumentOutOfRangeException) { rejected = true; }
        if (!rejected) throw new Exception("Retired pane-color settings were accepted.");
        Console.WriteLine("PASS active extension options and retired pane-color flag");
    }
}
