using System;
using System.Collections.Generic;

namespace TharaThemeExplorer.Core
{
    // Keeps the existing registry format while presenting a three-section layout.
    internal sealed class ToolbarLayoutState
    {
        internal int Enabled { get; private set; }
        internal int Left { get; private set; }
        internal int Right { get; private set; }
        internal int SpacerEnabled { get; private set; }
        internal int SpacerLeft { get; private set; }
        internal int SpacerRight { get; private set; }
        private int[] order;
        private int[] fullOrder;
        private int[] allOrder;
        private int[] travelOrder;
        private int[] travelPositions;
        // Up, Address, Search and History remain anchored to Explorer's native
        // bands; History stays permanently before Up. Back, Forward and space
        // containers can move across Left, Middle and Right.
        internal const int Back = 9, Forward = 10, History = 11, Up = 12, Address = 13, Search = 14;
        internal const int SpacerBase = 15, SpacerCount = ToolbarConfig.SpacerCount;
        private int hiddenNative;
        internal event EventHandler Changed;

        internal ToolbarLayoutState(ToolbarConfig config)
        {
            travelPositions = new int[ToolbarConfig.TravelCount];
            ApplyConfig(config);
        }

        private void ApplyConfig(ToolbarConfig config)
        {
            ToolbarConfig source = config ?? new ToolbarConfig();
            Enabled = source.Enabled & ToolbarConfig.Mask;
            Right = source.Right & ToolbarConfig.Mask;
            Left = source.Left & ToolbarConfig.Mask & ~Right;
            SpacerEnabled = source.SpacerEnabled & ToolbarConfig.SpacerMask;
            SpacerRight = source.SpacerRight & ToolbarConfig.SpacerMask;
            SpacerLeft = source.SpacerLeft & ToolbarConfig.SpacerMask & ~SpacerRight;
            order = (int[])source.Order.Clone();
            fullOrder = (int[])source.FullOrder.Clone();
            allOrder = (int[])source.AllOrder.Clone();
            if (ConfigMatchesDefault(source)) allOrder = MergeAllOrderFromConfig(source);
            SyncOrdersFromAll();
            travelOrder = ToolbarConfig.NormalizeTravelOrder(source.TravelOrder);
            travelPositions[0] = source.TravelPositions != null && source.TravelPositions.Length > 0 ? source.TravelPositions[0] : 0;
            travelPositions[1] = source.TravelPositions != null && source.TravelPositions.Length > 1 ? source.TravelPositions[1] : 0;
        }

        internal void LoadFrom(ToolbarConfig config)
        {
            ApplyConfig(config);
            NotifyChanged();
        }

        private static bool ConfigMatchesDefault(ToolbarConfig config)
        {
            for (int i = 0; i < ToolbarConfig.TotalCount; ++i)
                if (config.AllOrder[i] != i) return false;
            return true;
        }

        private static int[] MergeAllOrderFromConfig(ToolbarConfig config)
        {
            // Keep existing behavior if tests or callers mutate Order/FullOrder directly.
            bool fullDefault = true, ordDefault = true;
            for (int i = 0; i < ToolbarConfig.FullCount; ++i) if (config.FullOrder[i] != i) { fullDefault = false; break; }
            for (int i = 0; i < ToolbarConfig.Count; ++i) if (config.Order[i] != i) { ordDefault = false; break; }
            int[] merged = new int[ToolbarConfig.TotalCount];
            int idx = 0;
            if (!fullDefault)
                for (int i = 0; i < ToolbarConfig.FullCount; ++i) merged[idx++] = config.FullOrder[i];
            else if (!ordDefault)
            {
                for (int i = 0; i < ToolbarConfig.Count; ++i) merged[idx++] = config.Order[i];
                merged[idx++] = ToolbarConfig.Count;
                merged[idx++] = ToolbarConfig.Count + 1;
            }
            else return (int[])config.AllOrder.Clone();
            for (int i = ToolbarConfig.FullCount; i < ToolbarConfig.TotalCount; ++i) merged[idx++] = i;
            return merged;
        }

        internal static bool IsSpacer(int id)
        {
            return id >= SpacerBase && id < SpacerBase + SpacerCount;
        }

        internal static bool IsMovableItem(int id)
        {
            return (id >= 0 && id < ToolbarConfig.Count) || id == Back || id == Forward || IsSpacer(id);
        }

        private static int ToConfigId(int id)
        {
            return IsSpacer(id) ? ToolbarConfig.FullCount + (id - SpacerBase) : id;
        }

        private static int FromConfigId(int cid)
        {
            return cid >= ToolbarConfig.FullCount ? SpacerBase + (cid - ToolbarConfig.FullCount) : cid;
        }

        private void NotifyChanged()
        {
            EventHandler handler = Changed;
            if (handler != null) handler(this, EventArgs.Empty);
        }

        internal int Position(int id)
        {
            if (id == Back || id == Forward) return travelPositions[id - Back];
            if (id == History || id == Up) return 0;
            if (id == Address) return 1;
            if (id == Search) return 2;
            if (IsSpacer(id))
            {
                int bit = 1 << (id - SpacerBase);
                return (SpacerRight & bit) != 0 ? 2 : (SpacerLeft & bit) != 0 ? 0 : 1;
            }
            int cmdBit = 1 << id;
            return (Right & cmdBit) != 0 ? 2 : (Left & cmdBit) != 0 ? 0 : 1;
        }

        internal bool IsMovableVisible(int id)
        {
            if (id >= 0 && id < ToolbarConfig.Count) return (Enabled & (1 << id)) != 0;
            if (IsSpacer(id)) return (SpacerEnabled & (1 << (id - SpacerBase))) != 0;
            return (id == Back || id == Forward) && NativeVisible(id);
        }

        private bool HasLeftTravelInterleave(int ignoreId = -1)
        {
            bool seenCustomAfter = false;
            for (int i = allOrder.Length - 1; i >= 0; --i)
            {
                int id = FromConfigId(allOrder[i]);
                if (id == ignoreId || Position(id) != 0 || !IsMovableVisible(id)) continue;
                if (id < ToolbarConfig.Count || IsSpacer(id)) seenCustomAfter = true;
                else if (seenCustomAfter) return true;
            }
            return false;
        }

        internal int[] Items(int position)
        {
            List<int> result = new List<int>();
            foreach (int id in order)
                if ((Enabled & (1 << id)) != 0 && Position(id) == position) result.Add(id);
            return result.ToArray();
        }

        internal void SetNativeHidden(int id, bool hidden)
        {
            if (id < Back || id > Search) return;
            int bit = 1 << (id - Back);
            int next = hidden ? hiddenNative | bit : hiddenNative & ~bit;
            if (hiddenNative == next) return;
            hiddenNative = next;
            NotifyChanged();
        }

        private void AddNative(List<int> result, int id)
        {
            if ((hiddenNative & (1 << (id - Back))) == 0) result.Add(id);
        }

        internal bool NativeVisible(int id)
        { return id >= Back && id <= Search && (hiddenNative & (1 << (id - Back))) == 0; }

        internal int[] DisplayItems(int position)
        {
            List<int> result = new List<int>();
            if (position == 2) AddNative(result, Search);
            if (position == 0 && !HasLeftTravelInterleave())
            {
                foreach (int cid in allOrder)
                {
                    int id = FromConfigId(cid);
                    if ((id < ToolbarConfig.Count || IsSpacer(id)) && IsMovableVisible(id) && Position(id) == 0)
                        result.Add(id);
                }
                foreach (int id in travelOrder)
                {
                    int item = Back + id;
                    if (Position(item) == 0) AddNative(result, item);
                }
                AddNative(result, Up);
                return result.ToArray();
            }
            foreach (int cid in allOrder)
            {
                int id = FromConfigId(cid);
                if (Position(id) == position && IsMovableVisible(id)) result.Add(id);
            }
            if (position == 0)
            {
                AddNative(result, History);
                AddNative(result, Up);
            }
            else if (position == 1) AddNative(result, Address);
            return result.ToArray();
        }

        private void SyncOrdersFromAll()
        {
            int idx = 0, fullIdx = 0;
            foreach (int item in allOrder)
            {
                if (item >= 0 && item < ToolbarConfig.Count) order[idx++] = item;
                if (item >= 0 && item < ToolbarConfig.FullCount) fullOrder[fullIdx++] = item;
            }
        }

        internal void SetEnabled(int id, bool value)
        {
            if (id < 0 || id >= ToolbarConfig.Count) return;
            int bit = 1 << id;
            if (((Enabled & bit) != 0) == value) return;
            if (value)
            {
                Enabled |= bit;
                // New activations always start at the end of the middle section.
                Left &= ~bit; Right &= ~bit;
                List<int> nextAll = new List<int>(allOrder);
                nextAll.Remove(id); nextAll.Add(id); allOrder = nextAll.ToArray();
                SyncOrdersFromAll();
            }
            else Enabled &= ~bit;
            NotifyChanged();
        }

        internal int AddSpacer(int position)
        {
            if (position < 0 || position > 2) return -1;
            int slot = -1;
            for (int i = 0; i < SpacerCount; ++i)
                if ((SpacerEnabled & (1 << i)) == 0) { slot = i; break; }
            if (slot < 0) return -1;
            int bit = 1 << slot;
            SpacerEnabled |= bit;
            SpacerLeft &= ~bit; SpacerRight &= ~bit;
            if (position == 0) SpacerLeft |= bit;
            else if (position == 2) SpacerRight |= bit;
            int id = SpacerBase + slot;
            int cid = ToConfigId(id);
            List<int> nextAll = new List<int>(allOrder);
            nextAll.Remove(cid);
            int insertion = -1;
            for (int i = 0; i < nextAll.Count; ++i)
            {
                int item = FromConfigId(nextAll[i]);
                if (Position(item) == position && IsMovableVisible(item)) insertion = i + 1;
            }
            if (insertion < 0) insertion = nextAll.Count;
            nextAll.Insert(insertion, cid);
            allOrder = nextAll.ToArray();
            SyncOrdersFromAll();
            if (position == 0) HasLeftTravelInterleave();
            NotifyChanged();
            return id;
        }

        internal bool RemoveSpacer(int id)
        {
            if (!IsSpacer(id)) return false;
            int bit = 1 << (id - SpacerBase);
            if ((SpacerEnabled & bit) == 0) return false;
            SpacerEnabled &= ~bit;
            SpacerLeft &= ~bit;
            SpacerRight &= ~bit;
            NotifyChanged();
            return true;
        }

        // target == -1 means append to that section. History stays permanently
        // before Up, so nothing can be dropped between History and Up.
        internal void Move(int id, int position, int target, bool after)
        {
            if (id == History) return;
            bool isTravel = id == Back || id == Forward;
            if (!IsMovableItem(id) || position < 0 || position > 2 || !IsMovableVisible(id) || id == target) return;

            bool insertBeforeHistory = false;
            if (target == History || target == Up)
            {
                if (position != 0) target = -1;
                else { target = -1; insertBeforeHistory = true; }
            }
            else if (!IsMovableItem(target) || !IsMovableVisible(target) || Position(target) != position)
                target = -1;

            int oldLeft = Left, oldRight = Right;
            int oldSpacerLeft = SpacerLeft, oldSpacerRight = SpacerRight;
            int oldPos = Position(id);
            int[] oldTravelOrder = (int[])travelOrder.Clone();
            if (isTravel)
            {
                travelPositions[id - Back] = position;
            }
            else if (IsSpacer(id))
            {
                int bit = 1 << (id - SpacerBase);
                SpacerLeft &= ~bit; SpacerRight &= ~bit;
                if (position == 0) SpacerLeft |= bit;
                else if (position == 2) SpacerRight |= bit;
            }
            else
            {
                int bit = 1 << id;
                Left &= ~bit; Right &= ~bit;
                if (position == 0) Left |= bit;
                else if (position == 2) Right |= bit;
            }

            int cid = ToConfigId(id);
            List<int> nextAll = new List<int>(allOrder);
            nextAll.Remove(cid);
            int insertion = -1;
            if (target >= 0)
            {
                insertion = nextAll.IndexOf(ToConfigId(target)) + (after ? 1 : 0);
            }
            else
            {
                bool customOnlyInLeft = !isTravel && !insertBeforeHistory && position == 0 && !HasLeftTravelInterleave(id);
                for (int i = 0; i < nextAll.Count; ++i)
                {
                    int item = FromConfigId(nextAll[i]);
                    if (Position(item) != position || !IsMovableVisible(item)) continue;
                    if (!customOnlyInLeft || item < ToolbarConfig.Count || IsSpacer(item)) insertion = i + 1;
                }
                if (insertion < 0 && customOnlyInLeft)
                {
                    for (int i = 0; i < nextAll.Count; ++i)
                    {
                        int item = FromConfigId(nextAll[i]);
                        if (Position(item) == 0 && IsMovableVisible(item)) { insertion = i; break; }
                    }
                }
            }
            if (insertion < 0) insertion = nextAll.Count;
            nextAll.Insert(insertion, cid);

            bool changed = oldLeft != Left || oldRight != Right ||
                oldSpacerLeft != SpacerLeft || oldSpacerRight != SpacerRight || oldPos != position;
            for (int i = 0; i < allOrder.Length && !changed; ++i) changed = allOrder[i] != nextAll[i];
            allOrder = nextAll.ToArray();
            SyncOrdersFromAll();

            if (isTravel && position == 0)
            {
                List<int> nextTravel = new List<int>(travelOrder);
                nextTravel.Remove(id - Back);
                if (target >= Back && target <= Forward)
                {
                    int tSlot = nextTravel.IndexOf(target - Back);
                    nextTravel.Insert((tSlot >= 0 ? tSlot : nextTravel.Count - 1) + (after ? 1 : 0), id - Back);
                }
                else
                {
                    int other = id == Back ? Forward : Back;
                    int hist = nextTravel.IndexOf(2);
                    if (Position(other) == 0 && Array.IndexOf(allOrder, ToConfigId(id)) < Array.IndexOf(allOrder, ToConfigId(other)))
                        nextTravel.Insert(Math.Max(0, nextTravel.IndexOf(other - Back)), id - Back);
                    else
                        nextTravel.Insert(hist >= 0 ? hist : nextTravel.Count, id - Back);
                }
                travelOrder = ToolbarConfig.NormalizeTravelOrder(nextTravel.ToArray());
            }
            for (int i = 0; i < 3 && !changed; ++i) changed = oldTravelOrder[i] != travelOrder[i];
            if (changed) NotifyChanged();
        }

        internal void CopyTo(ToolbarConfig config)
        {
            config.Enabled = Enabled; config.Left = Left; config.Right = Right;
            config.SpacerEnabled = SpacerEnabled; config.SpacerLeft = SpacerLeft; config.SpacerRight = SpacerRight;
            Array.Copy(allOrder, config.AllOrder, ToolbarConfig.TotalCount);
            config.SyncSubOrdersFromAll();
            Array.Copy(travelPositions, config.TravelPositions, ToolbarConfig.TravelCount);
            Array.Copy(ToolbarConfig.NormalizeTravelOrder(travelOrder), config.TravelOrder, 3);
        }

        internal void Reset()
        {
            Enabled = 0; Left = 0; Right = 0;
            SpacerEnabled = 0; SpacerLeft = 0; SpacerRight = 0;
            order = ToolbarConfig.DefaultOrder();
            fullOrder = ToolbarConfig.DefaultFullOrder();
            allOrder = ToolbarConfig.DefaultAllOrder();
            travelPositions[0] = 0; travelPositions[1] = 0;
            travelOrder = new int[] { 0, 1, 2 };
            NotifyChanged();
        }
    }
}
