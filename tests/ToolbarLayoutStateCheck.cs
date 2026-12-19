using System;
using Microsoft.Win32;
using TharaThemeExplorer.Core;
namespace TharaThemeExplorer.Core
{
    internal static class NavigationStyle
    {
        internal const int FileToolbar = 64;
        internal static readonly string Subkey = @"Software\TharaToolbarLayoutIsolatedTest\" + Guid.NewGuid().ToString("N");
        internal static readonly string Key = @"HKEY_CURRENT_USER\" + Subkey;
        internal static int Read() { return FileToolbar; }
    }
}
public static class ToolbarLayoutStateCheck
{
    private static void Check(bool value) { if (!value) throw new Exception("Layout state check failed"); }
    private static void Expect(int[] actual, params int[] expected)
    {
        Check(actual.Length == expected.Length);
        for (int i = 0; i < actual.Length; ++i) Check(actual[i] == expected[i]);
    }
    public static void Main()
    {
        try
        {
            ToolbarConfig original = new ToolbarConfig();
            ToolbarLayoutState state = new ToolbarLayoutState(original);
            Expect(state.Items(0)); Expect(state.Items(1)); Expect(state.Items(2));
            Expect(state.DisplayItems(0), 9, 10, 11, 12);
            Expect(state.DisplayItems(1), 13); Expect(state.DisplayItems(2), 14);
            state.Move(9, 0, 10, true);
            Expect(state.DisplayItems(0), 10, 9, 11, 12);
            // Back and Forward can move across Left, Middle and Right; History stays in Left.
            state.Move(9, 2, -1, false);
            Expect(state.DisplayItems(0), 10, 11, 12);
            Expect(state.DisplayItems(2), 14, 9);
            state.Move(10, 1, -1, false);
            Expect(state.DisplayItems(0), 11, 12);
            Expect(state.DisplayItems(1), 10, 13);
            state.Move(11, 2, -1, false); // History stays inside Left.
            Expect(state.DisplayItems(0), 11, 12);
            ToolbarConfig movedConfig = new ToolbarConfig(); state.CopyTo(movedConfig);
            Check(movedConfig.UsesToolbarBands() && movedConfig.TravelPositions[0] == 2 && movedConfig.TravelPositions[1] == 1);
            movedConfig.Save();
            ToolbarConfig loadedMoved = ToolbarConfig.Read();
            Check(movedConfig.Same(loadedMoved) && loadedMoved.TravelPositions[0] == 2 && loadedMoved.TravelPositions[1] == 1);
            state.Move(9, 0, -1, false); state.Move(10, 0, -1, false);
            state.Move(9, 0, 10, true);
            Expect(state.DisplayItems(0), 10, 9, 11, 12);
            ToolbarConfig travelConfig = new ToolbarConfig(); state.CopyTo(travelConfig);
            Check(travelConfig.TravelOrderChanged()); travelConfig.Save();
            ToolbarConfig loadedTravel = ToolbarConfig.Read();
            Check(loadedTravel.TravelOrder[0] == 1 && loadedTravel.TravelOrder[1] == 0 && loadedTravel.TravelOrder[2] == 2);
            state.Move(9, 0, 10, false);
            Expect(state.DisplayItems(0), 9, 10, 11, 12);
            state.SetNativeHidden(ToolbarLayoutState.Up, true);
            state.SetNativeHidden(ToolbarLayoutState.Address, true);
            state.SetNativeHidden(ToolbarLayoutState.Search, true);
            Expect(state.DisplayItems(0), 9, 10, 11); Expect(state.DisplayItems(1)); Expect(state.DisplayItems(2));
            state.SetNativeHidden(ToolbarLayoutState.Up, false);
            state.SetNativeHidden(ToolbarLayoutState.Address, false);
            state.SetNativeHidden(ToolbarLayoutState.Search, false);
            state.SetEnabled(1, true); state.SetEnabled(0, true); state.SetEnabled(5, true);
            Expect(state.Items(1), 1, 0, 5);
            Expect(state.DisplayItems(1), 1, 0, 5, 13);
            state.Move(0, 0, -1, false); state.Move(5, 2, -1, false);
            Expect(state.Items(0), 0); Expect(state.Items(1), 1); Expect(state.Items(2), 5);
            Expect(state.DisplayItems(0), 0, 9, 10, 11, 12); Expect(state.DisplayItems(2), 14, 5);
            state.Move(1, 2, 5, false); Expect(state.Items(2), 1, 5);
            state.Move(1, 2, 5, true); Expect(state.Items(2), 5, 1);
            state.SetEnabled(0, false); Expect(state.Items(0));
            state.SetEnabled(0, true); Expect(state.Items(1), 0);
            state.Move(5, 2, -1, false); Expect(state.Items(2), 1, 5);
            ToolbarConfig saved = new ToolbarConfig(); state.CopyTo(saved); saved.Save();
            ToolbarConfig loaded = ToolbarConfig.Read(); Check(saved.Same(loaded));
            ToolbarLayoutState migrated = new ToolbarLayoutState(loaded);
            Expect(migrated.Items(0)); Expect(migrated.Items(1), 0); Expect(migrated.Items(2), 1, 5);
            // Moving Back/Forward into Left after a Left custom button preserves interleaved Left order.
            migrated.Move(0, 0, -1, false);
            migrated.Move(10, 0, 0, false);
            migrated.Move(9, 0, 0, true);
            Expect(migrated.DisplayItems(0), 10, 0, 9, 11, 12);
            ToolbarConfig interleaved = new ToolbarConfig(); migrated.CopyTo(interleaved);
            Check(interleaved.HasHostedLeftTravel());
            interleaved.Save();
            ToolbarLayoutState reloadedInterleaved = new ToolbarLayoutState(ToolbarConfig.Read());
            Expect(reloadedInterleaved.DisplayItems(0), 10, 0, 9, 11, 12);
            // Existing saved placements and relative order remain intact.
            loaded.Left = 1 << 0; loaded.Right = 1 << 1;
            migrated = new ToolbarLayoutState(loaded);
            Expect(migrated.Items(0), 0); Expect(migrated.Items(2), 1);
            for (int i = 0; i < ToolbarConfig.Count; ++i) migrated.SetEnabled(i, true);
            for (int i = 0; i < ToolbarConfig.Count; ++i) migrated.Move(i, 0, -1, false);
            Expect(migrated.Items(0), 0, 1, 2, 3, 4, 5, 6, 7, 8);
            migrated.Move(8, 0, 0, false); Expect(migrated.Items(0), 8, 0, 1, 2, 3, 4, 5, 6, 7);
            migrated.Move(8, 0, 1, true); Expect(migrated.Items(0), 0, 1, 8, 2, 3, 4, 5, 6, 7);
            // History stays permanently before Up and cannot be moved or split from Up.
            ToolbarLayoutState locked = new ToolbarLayoutState(new ToolbarConfig());
            locked.SetEnabled(0, true);
            locked.Move(ToolbarLayoutState.History, 0, ToolbarLayoutState.Back, false);
            Expect(locked.DisplayItems(0), 9, 10, 11, 12);
            locked.Move(0, 0, ToolbarLayoutState.History, true);
            Expect(locked.DisplayItems(0), 9, 10, 0, 11, 12);
            locked.Move(ToolbarLayoutState.Back, 0, ToolbarLayoutState.Up, true);
            Expect(locked.DisplayItems(0), 10, 0, 9, 11, 12);
            // Space containers can be added to each section, reordered, persisted and removed.
            int spLeft = locked.AddSpacer(0);
            int spMid = locked.AddSpacer(1);
            int spRight = locked.AddSpacer(2);
            Check(spLeft >= ToolbarLayoutState.SpacerBase && spMid > spLeft && spRight > spMid);
            Expect(locked.DisplayItems(0), 10, 0, 9, spLeft, 11, 12);
            Expect(locked.DisplayItems(1), spMid, 13);
            Expect(locked.DisplayItems(2), 14, spRight);
            locked.Move(spMid, 0, 0, false);
            Expect(locked.DisplayItems(0), 10, spMid, 0, 9, spLeft, 11, 12);
            ToolbarConfig spConfig = new ToolbarConfig();
            locked.CopyTo(spConfig); spConfig.Save();
            ToolbarLayoutState spLoaded = new ToolbarLayoutState(ToolbarConfig.Read());
            Expect(spLoaded.DisplayItems(0), 10, spMid, 0, 9, spLeft, 11, 12);
            Check(spLoaded.RemoveSpacer(spMid));
            Expect(spLoaded.DisplayItems(0), 10, 0, 9, spLeft, 11, 12);
            migrated.Reset(); Expect(migrated.Items(0)); Expect(migrated.Items(1)); Expect(migrated.Items(2));
            ToolbarConfig reset = new ToolbarConfig(); migrated.CopyTo(reset);
            for (int i = 0; i < ToolbarConfig.Count; ++i) Check(reset.Order[i] == i);
            Console.WriteLine("PASS layout migration, default middle, drag ordering, History lock, space containers and persistence");
        }
        finally { Registry.CurrentUser.DeleteSubKeyTree(NavigationStyle.Subkey, false); }
    }
}
