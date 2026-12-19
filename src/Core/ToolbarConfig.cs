using System;
using Microsoft.Win32;

namespace TharaThemeExplorer.Core
{
    internal sealed class ToolbarConfig
    {
        internal const int Count = 9;
        internal const int TravelCount = 2;
        internal const int FullCount = Count + TravelCount;
        internal const int SpacerCount = 8;
        internal const int SpacerMask = (1 << SpacerCount) - 1;
        internal const int TotalCount = FullCount + SpacerCount;
        internal const int Mask = (1 << Count) - 1;
        internal const int LegacyMask = 0x5f; // The previous preview contained the six commands other than Refresh.
        internal static readonly string[] Keys = { "Copy", "Paste", "Cut", "Delete", "Rename", "Refresh", "NewFolder", "Selection", "ViewMode" };
        internal static readonly string[] AllKeys = {
            "Copy", "Paste", "Cut", "Delete", "Rename", "Refresh", "NewFolder", "Selection", "ViewMode", "Back", "Forward",
            "Space1", "Space2", "Space3", "Space4", "Space5", "Space6", "Space7", "Space8"
        };
        internal static readonly string[] Labels = { "Copy", "Paste", "Cut", "Delete", "Rename", "Refresh", "New folder", "Select / Invert", "View mode" };
        internal int Enabled, Left, Right;
        internal int SpacerEnabled, SpacerLeft, SpacerRight;
        internal bool AltBackground;
        // -1 means use Explorer's current theme color; otherwise a COLORREF.
        internal int IconColor = -1;
        internal readonly string[] Icons = new string[Count];
        internal readonly int[] Order = DefaultOrder();
        // 0 = Left, 1 = Middle, 2 = Right for Back and Forward.
        internal readonly int[] TravelPositions = { 0, 0 };
        internal readonly int[] FullOrder = DefaultFullOrder();
        internal readonly int[] AllOrder = DefaultAllOrder();
        // Back and Forward can swap within their Explorer-owned toolbar while
        // History stays permanently anchored immediately before the Up button.
        internal readonly int[] TravelOrder = { 0, 1, 2 };

        internal static int TravelOrderValue(int[] values)
        {
            if (values == null || values.Length != 3) throw new ArgumentException("Invalid travel button order.");
            int used = 0, value = 0;
            for (int i = 0; i < 3; ++i)
            {
                int item = values[i];
                if (item < 0 || item > 2 || (used & (1 << item)) != 0) throw new ArgumentException("Invalid travel button order.");
                used |= 1 << item; value |= item << (8 * i);
            }
            return value;
        }
        // Keep History (2) permanently last so nothing sits between History and Up.
        internal static int[] NormalizeTravelOrder(int[] values)
        {
            if (values == null || values.Length != 3) return new int[] { 0, 1, 2 };
            int first = -1, second = -1;
            for (int i = 0; i < 3; ++i)
            {
                int item = values[i];
                if (item == 0 || item == 1)
                {
                    if (first < 0) first = item;
                    else if (item != first) second = item;
                }
            }
            if (first < 0) first = 0;
            if (second < 0) second = 1 - first;
            return new int[] { first, second, 2 };
        }
        internal bool TravelOrderChanged() { return TravelOrderValue(NormalizeTravelOrder(TravelOrder)) != 0x020100; }

        internal static int[] DefaultOrder()
        {
            int[] order = new int[Count];
            for (int i = 0; i < Count; ++i) order[i] = i;
            return order;
        }

        internal static int[] DefaultFullOrder()
        {
            int[] order = new int[FullCount];
            for (int i = 0; i < FullCount; ++i) order[i] = i;
            return order;
        }

        internal static int[] DefaultAllOrder()
        {
            int[] order = new int[TotalCount];
            for (int i = 0; i < TotalCount; ++i) order[i] = i;
            return order;
        }

        internal static int[] ParseAllOrder(string value, int[] fallbackCommands)
        {
            int[] order = new int[TotalCount]; bool[] used = new bool[TotalCount]; int length = 0;
            if (!string.IsNullOrEmpty(value))
                foreach (string token in value.Split(','))
                    for (int i = 0; i < TotalCount; ++i)
                        if (!used[i] && string.Equals(token.Trim(), AllKeys[i], StringComparison.OrdinalIgnoreCase))
                        { order[length++] = i; used[i] = true; break; }
            if (fallbackCommands != null)
                foreach (int item in fallbackCommands)
                    if (item >= 0 && item < Count && !used[item]) { order[length++] = item; used[item] = true; }
            for (int i = 0; i < TotalCount; ++i) if (!used[i]) order[length++] = i;
            return order;
        }

        internal static int[] ParseFullOrder(string value, int[] fallbackCommands)
        {
            int[] all = ParseAllOrder(value, fallbackCommands);
            int[] full = new int[FullCount];
            int idx = 0;
            for (int i = 0; i < TotalCount; ++i)
                if (all[i] < FullCount) full[idx++] = all[i];
            return full;
        }

        internal void SyncSubOrdersFromAll()
        {
            int ordIdx = 0, fullIdx = 0;
            for (int i = 0; i < TotalCount; ++i)
            {
                int item = AllOrder[i];
                if (item < Count) Order[ordIdx++] = item;
                if (item < FullCount) FullOrder[fullIdx++] = item;
            }
        }

        internal bool HasHostedLeftTravel()
        {
            int leftEnabled = Enabled & Left;
            int leftSpacers = SpacerEnabled & SpacerLeft;
            if (leftEnabled == 0 && leftSpacers == 0) return false;
            bool customAfter = false, seenHostedTravel = false;
            for (int i = TotalCount - 1; i >= 0; --i)
            {
                int item = AllOrder[i];
                if (item < Count)
                {
                    if ((leftEnabled & (1 << item)) != 0) customAfter = true;
                }
                else if (item >= FullCount)
                {
                    if ((leftSpacers & (1 << (item - FullCount))) != 0) customAfter = true;
                }
                else if (TravelPositions[item - Count] == 0 && customAfter)
                {
                    seenHostedTravel = true;
                    break;
                }
            }
            return seenHostedTravel;
        }

        internal bool UsesToolbarBands()
        {
            return Enabled != 0 || SpacerEnabled != 0 || TravelPositions[0] != 0 || TravelPositions[1] != 0 || HasHostedLeftTravel();
        }

        internal static int[] ParseOrder(string value)
        {
            int[] order = new int[Count]; bool[] used = new bool[Count]; int length = 0;
            if (!string.IsNullOrEmpty(value))
                foreach (string token in value.Split(','))
                    for (int i = 0; i < Count; ++i)
                        if (!used[i] && string.Equals(token.Trim(), Keys[i], StringComparison.OrdinalIgnoreCase))
                        { order[length++] = i; used[i] = true; break; }
            for (int i = 0; i < Count; ++i) if (!used[i]) order[length++] = i;
            return order;
        }

        internal ToolbarConfig Clone()
        {
            ToolbarConfig value = new ToolbarConfig
            {
                Enabled = Enabled, Left = Left, Right = Right,
                SpacerEnabled = SpacerEnabled, SpacerLeft = SpacerLeft, SpacerRight = SpacerRight,
                AltBackground = AltBackground, IconColor = IconColor
            };
            Array.Copy(Icons, value.Icons, Count);
            Array.Copy(Order, value.Order, Count);
            Array.Copy(TravelPositions, value.TravelPositions, TravelCount);
            Array.Copy(FullOrder, value.FullOrder, FullCount);
            Array.Copy(AllOrder, value.AllOrder, TotalCount);
            Array.Copy(TravelOrder, value.TravelOrder, 3);
            return value;
        }
        internal bool Same(ToolbarConfig other)
        {
            if (other == null || Enabled != other.Enabled || Left != other.Left || Right != other.Right ||
                SpacerEnabled != other.SpacerEnabled || SpacerLeft != other.SpacerLeft || SpacerRight != other.SpacerRight ||
                AltBackground != other.AltBackground || IconColor != other.IconColor) return false;
            for (int i = 0; i < Count; ++i)
                if (Order[i] != other.Order[i] || !string.Equals(Icons[i], other.Icons[i], StringComparison.OrdinalIgnoreCase)) return false;
            for (int i = 0; i < TravelCount; ++i) if (TravelPositions[i] != other.TravelPositions[i]) return false;
            for (int i = 0; i < FullCount; ++i) if (FullOrder[i] != other.FullOrder[i]) return false;
            for (int i = 0; i < TotalCount; ++i) if (AllOrder[i] != other.AllOrder[i]) return false;
            for (int i = 0; i < 3; ++i) if (TravelOrder[i] != other.TravelOrder[i]) return false;
            return true;
        }
        internal static ToolbarConfig Read()
        {
            ToolbarConfig config = new ToolbarConfig();
            object enabled = Registry.GetValue(NavigationStyle.Key, "ToolbarEnabled", null);
            object right = Registry.GetValue(NavigationStyle.Key, "ToolbarRight", 0);
            object left = Registry.GetValue(NavigationStyle.Key, "ToolbarLeft", 0);
            bool toolbarActive = (NavigationStyle.Read() & NavigationStyle.FileToolbar) != 0;
            config.Enabled = enabled is int ? (int)enabled & Mask :
                (toolbarActive ? LegacyMask : 0);
            if (!toolbarActive) config.Enabled = 0;
            config.Right = right is int ? (int)right & Mask : 0;
            // Old previews used unset Right for before the address bar. That
            // becomes Middle; the new Left value is opt-in and defaults to 0.
            config.Left = left is int ? (int)left & Mask & ~config.Right : 0;
            object spacerEnabled = Registry.GetValue(NavigationStyle.Key, "ToolbarSpacersEnabled", 0);
            object spacerRight = Registry.GetValue(NavigationStyle.Key, "ToolbarSpacersRight", 0);
            object spacerLeft = Registry.GetValue(NavigationStyle.Key, "ToolbarSpacersLeft", 0);
            config.SpacerEnabled = toolbarActive && spacerEnabled is int ? (int)spacerEnabled & SpacerMask : 0;
            config.SpacerRight = spacerRight is int ? (int)spacerRight & SpacerMask : 0;
            config.SpacerLeft = spacerLeft is int ? (int)spacerLeft & SpacerMask & ~config.SpacerRight : 0;
            object alt = Registry.GetValue(NavigationStyle.Key, "ToolbarAltBackground", 0);
            config.AltBackground = alt is int && (int)alt == 1;
            object color = Registry.GetValue(NavigationStyle.Key, "ToolbarIconColor", null);
            config.IconColor = color is int && (int)color >= 0 && (int)color <= 0x00ffffff ? (int)color : -1;
            int[] order = ParseOrder(Registry.GetValue(NavigationStyle.Key, "ToolbarOrder", null) as string);
            Array.Copy(order, config.Order, Count);
            object locations = Registry.GetValue(NavigationStyle.Key, "TravelLocations", 0);
            if (locations is int)
            {
                int v = (int)locations;
                int back = v & 3, fwd = (v >> 2) & 3;
                if (back <= 2) config.TravelPositions[0] = back;
                if (fwd <= 2) config.TravelPositions[1] = fwd;
            }
            string rawFull = Registry.GetValue(NavigationStyle.Key, "ToolbarFullOrder", null) as string;
            int[] fullOrder = ParseFullOrder(rawFull, config.Order);
            Array.Copy(fullOrder, config.FullOrder, FullCount);
            int[] allOrder = ParseAllOrder(rawFull, config.Order);
            Array.Copy(allOrder, config.AllOrder, TotalCount);
            object travel = Registry.GetValue(NavigationStyle.Key, "TravelOrder", 0x020100);
            if (travel is int)
            {
                int v = (int)travel;
                int[] candidate = { v & 0xff, (v >> 8) & 0xff, (v >> 16) & 0xff };
                try
                {
                    if ((v & unchecked((int)0xff000000)) == 0)
                    {
                        TravelOrderValue(candidate);
                        Array.Copy(NormalizeTravelOrder(candidate), config.TravelOrder, 3);
                    }
                }
                catch (ArgumentException) { }
            }
            for (int i = 0; i < Count; ++i)
                config.Icons[i] = Registry.GetValue(NavigationStyle.Key, "ToolbarIcon" + Keys[i], null) as string;
            return config;
        }
        internal void Save()
        {
            int[] normalizedTravel = NormalizeTravelOrder(TravelOrder);
            Array.Copy(normalizedTravel, TravelOrder, 3);
            int travelOrder = TravelOrderValue(TravelOrder);
            if (((Enabled | Left | Right) & ~Mask) != 0 || (Left & Right) != 0 ||
                ((SpacerEnabled | SpacerLeft | SpacerRight) & ~SpacerMask) != 0 || (SpacerLeft & SpacerRight) != 0)
                throw new ArgumentOutOfRangeException("Toolbar selection");
            if (IconColor < -1 || IconColor > 0x00ffffff) throw new ArgumentOutOfRangeException("IconColor");
            bool[] seen = new bool[Count];
            string[] names = new string[Count];
            for (int i = 0; i < Count; ++i)
            {
                if (Order[i] < 0 || Order[i] >= Count || seen[Order[i]]) throw new ArgumentException("Invalid toolbar order.");
                seen[Order[i]] = true;
                names[i] = Keys[Order[i]];
            }
            for (int i = 0; i < TravelCount; ++i)
                if (TravelPositions[i] < 0 || TravelPositions[i] > 2) throw new ArgumentOutOfRangeException("TravelPositions");
            bool[] fullSeen = new bool[FullCount];
            for (int i = 0; i < FullCount; ++i)
            {
                if (FullOrder[i] < 0 || FullOrder[i] >= FullCount || fullSeen[FullOrder[i]]) throw new ArgumentException("Invalid full toolbar order.");
                fullSeen[FullOrder[i]] = true;
            }
            bool[] allSeen = new bool[TotalCount];
            string[] allNames = new string[TotalCount];
            for (int i = 0; i < TotalCount; ++i)
            {
                if (AllOrder[i] < 0 || AllOrder[i] >= TotalCount || allSeen[AllOrder[i]]) throw new ArgumentException("Invalid full toolbar order.");
                allSeen[AllOrder[i]] = true;
                allNames[i] = AllKeys[AllOrder[i]];
            }
            string[] paths = new string[Count];
            string[] uris = new string[Count];
            for (int i = 0; i < Count; ++i)
            {
                if (!string.IsNullOrEmpty(Icons[i]))
                {
                    paths[i] = System.IO.Path.GetFullPath(Environment.ExpandEnvironmentVariables(Icons[i]));
                    if (!string.Equals(System.IO.Path.GetExtension(paths[i]), ".ico", StringComparison.OrdinalIgnoreCase))
                        throw new ArgumentException("Choose an .ico file for each custom toolbar icon.");
                    uris[i] = new Uri(paths[i], UriKind.Absolute).AbsoluteUri;
                }
            }
            using (RegistryKey key = Registry.CurrentUser.CreateSubKey(NavigationStyle.Key.Substring("HKEY_CURRENT_USER\\".Length)))
            {
                if (key == null) throw new InvalidOperationException("Cannot save toolbar settings.");
                for (int i = 0; i < Count; ++i)
                {
                    if (paths[i] == null)
                    {
                        key.DeleteValue("ToolbarIcon" + Keys[i], false);
                        key.DeleteValue("ToolbarIconUri" + Keys[i], false);
                    }
                    else
                    {
                        key.SetValue("ToolbarIcon" + Keys[i], paths[i], RegistryValueKind.String);
                        key.SetValue("ToolbarIconUri" + Keys[i], uris[i], RegistryValueKind.String);
                    }
                    Icons[i] = paths[i];
                }
                key.SetValue("ToolbarAltBackground", AltBackground ? 1 : 0, RegistryValueKind.DWord);
                if (IconColor < 0) key.DeleteValue("ToolbarIconColor", false);
                else key.SetValue("ToolbarIconColor", IconColor, RegistryValueKind.DWord);
                key.SetValue("ToolbarOrder", string.Join(",", names), RegistryValueKind.String);
                key.SetValue("ToolbarFullOrder", string.Join(",", allNames), RegistryValueKind.String);
                key.SetValue("TravelLocations", (TravelPositions[0] & 3) | ((TravelPositions[1] & 3) << 2), RegistryValueKind.DWord);
                key.SetValue("TravelOrder", travelOrder, RegistryValueKind.DWord);
                key.SetValue("ToolbarLeft", Left, RegistryValueKind.DWord);
                key.SetValue("ToolbarRight", Right, RegistryValueKind.DWord);
                key.SetValue("ToolbarEnabled", Enabled, RegistryValueKind.DWord);
                key.SetValue("ToolbarSpacersLeft", SpacerLeft, RegistryValueKind.DWord);
                key.SetValue("ToolbarSpacersRight", SpacerRight, RegistryValueKind.DWord);
                key.SetValue("ToolbarSpacersEnabled", SpacerEnabled, RegistryValueKind.DWord);
                object previous = key.GetValue("ToolbarRevision", 0);
                int revision = previous is int ? (int)previous : 0;
                key.SetValue("ToolbarRevision", unchecked(revision + 1), RegistryValueKind.DWord);
            }
        }
    }
}
