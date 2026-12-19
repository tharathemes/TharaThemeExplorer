using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;

namespace TharaThemeExplorer.Core
{
    // Serializes and parses full TharaThemeExplorer configuration snapshots as UTF-8 JSON
    // using zero external dependencies (.NET Framework 4.0 / C# 5 compatible).
    internal static class SettingsBackup
    {
        internal sealed class CustomItemSnapshot
        {
            public string Name;
            public string Path;
            public bool IsFile;
            public bool Enabled;
            public string IconPath;
        }

        internal sealed class Snapshot
        {
            public int Version = 1;
            public string Platform;
            public int Win11ExplorerStyle = 2;
            public int Win11ContextMenu = 1;
            public bool Win10RibbonOnWin10;
            public readonly Dictionary<string, int> Win11Choices = new Dictionary<string, int>(StringComparer.OrdinalIgnoreCase);
            public readonly Dictionary<string, bool> Options = new Dictionary<string, bool>(StringComparer.OrdinalIgnoreCase);
            public readonly Dictionary<string, bool> NavHidden = new Dictionary<string, bool>(StringComparer.OrdinalIgnoreCase);
            public string FontFace = "Segoe UI";
            public int FontSizePt = 9;
            public bool[] FontTargets = new bool[] { true, true, true, true, true };
            public int NavigationFlags;
            public ToolbarConfig Toolbar = new ToolbarConfig();
            public readonly List<CustomItemSnapshot> CustomItems = new List<CustomItemSnapshot>();
        }

        public static string OptionKey(RegOpt opt)
        {
            if (opt == null) return string.Empty;
            return (opt.Key ?? string.Empty) + "|" + (opt.Name ?? string.Empty);
        }

        public static string Serialize(Snapshot snap)
        {
            if (snap == null) throw new ArgumentNullException("snap");
            StringBuilder sb = new StringBuilder(4096);
            sb.Append("{\n");
            WriteProp(sb, "version", snap.Version, 1, true);
            WriteProp(sb, "platform", snap.Platform ?? string.Empty, 1, true);
            WriteProp(sb, "win11ExplorerStyle", snap.Win11ExplorerStyle, 1, true);
            WriteProp(sb, "win11ContextMenu", snap.Win11ContextMenu, 1, true);
            WriteProp(sb, "win10RibbonOnWin10", snap.Win10RibbonOnWin10, 1, true);
            WriteIntDict(sb, "win11Choices", snap.Win11Choices, 1, true);
            WriteBoolDict(sb, "options", snap.Options, 1, true);
            WriteBoolDict(sb, "navHidden", snap.NavHidden, 1, true);

            Indent(sb, 1).Append("\"typography\": {\n");
            WriteProp(sb, "fontFace", snap.FontFace ?? "Segoe UI", 2, true);
            WriteProp(sb, "fontSizePt", snap.FontSizePt, 2, true);
            Indent(sb, 2).Append("\"targets\": [");
            bool[] ft = snap.FontTargets ?? new bool[] { true, true, true, true, true };
            for (int i = 0; i < ft.Length; i++)
            {
                if (i > 0) sb.Append(", ");
                sb.Append(ft[i] ? "true" : "false");
            }
            sb.Append("]\n");
            Indent(sb, 1).Append("},\n");

            WriteProp(sb, "navigationFlags", snap.NavigationFlags, 1, true);

            ToolbarConfig tb = snap.Toolbar ?? new ToolbarConfig();
            Indent(sb, 1).Append("\"toolbar\": {\n");
            WriteProp(sb, "enabled", tb.Enabled, 2, true);
            WriteProp(sb, "left", tb.Left, 2, true);
            WriteProp(sb, "right", tb.Right, 2, true);
            WriteProp(sb, "spacerEnabled", tb.SpacerEnabled, 2, true);
            WriteProp(sb, "spacerLeft", tb.SpacerLeft, 2, true);
            WriteProp(sb, "spacerRight", tb.SpacerRight, 2, true);
            WriteProp(sb, "altBackground", tb.AltBackground, 2, true);
            WriteProp(sb, "iconColor", tb.IconColor, 2, true);
            WriteIntArray(sb, "travelPositions", tb.TravelPositions, 2, true);
            WriteIntArray(sb, "travelOrder", tb.TravelOrder, 2, true);

            Indent(sb, 2).Append("\"allOrder\": [");
            for (int i = 0; i < ToolbarConfig.TotalCount; i++)
            {
                if (i > 0) sb.Append(", ");
                int idx = tb.AllOrder != null && i < tb.AllOrder.Length ? tb.AllOrder[i] : i;
                string key = (idx >= 0 && idx < ToolbarConfig.TotalCount) ? ToolbarConfig.AllKeys[idx] : ToolbarConfig.AllKeys[i];
                WriteStr(sb, key);
            }
            sb.Append("],\n");

            Indent(sb, 2).Append("\"icons\": [");
            for (int i = 0; i < ToolbarConfig.Count; i++)
            {
                if (i > 0) sb.Append(", ");
                string icon = tb.Icons != null && i < tb.Icons.Length ? tb.Icons[i] : null;
                if (string.IsNullOrEmpty(icon)) sb.Append("null");
                else WriteStr(sb, icon);
            }
            sb.Append("]\n");
            Indent(sb, 1).Append("},\n");

            Indent(sb, 1).Append("\"customItems\": [");
            if (snap.CustomItems != null && snap.CustomItems.Count > 0)
            {
                sb.Append("\n");
                for (int i = 0; i < snap.CustomItems.Count; i++)
                {
                    CustomItemSnapshot item = snap.CustomItems[i];
                    Indent(sb, 2).Append("{\n");
                    WriteProp(sb, "name", item.Name ?? string.Empty, 3, true);
                    WriteProp(sb, "path", item.Path ?? string.Empty, 3, true);
                    WriteProp(sb, "isFile", item.IsFile, 3, true);
                    WriteProp(sb, "enabled", item.Enabled, 3, true);
                    Indent(sb, 3).Append("\"iconPath\": ");
                    if (string.IsNullOrEmpty(item.IconPath)) sb.Append("null");
                    else WriteStr(sb, item.IconPath);
                    sb.Append("\n");
                    Indent(sb, 2).Append(i + 1 < snap.CustomItems.Count ? "},\n" : "}\n");
                }
                Indent(sb, 1);
            }
            sb.Append("]\n");
            sb.Append("}\n");
            return sb.ToString();
        }

        public static Snapshot Deserialize(string json)
        {
            if (string.IsNullOrEmpty(json)) throw new InvalidDataException("The settings file is empty.");
            object parsed = new JsonParser(json).ParseRoot();
            Dictionary<string, object> root = parsed as Dictionary<string, object>;
            if (root == null) throw new InvalidDataException("Invalid settings file format.");

            Snapshot snap = new Snapshot();
            int ver = ReadInt(root, "version", -1);
            if (ver != 1) throw new InvalidDataException("Unsupported settings file version.");
            snap.Version = ver;
            snap.Platform = ReadString(root, "platform", string.Empty);
            snap.Win11ExplorerStyle = Clamp(ReadInt(root, "win11ExplorerStyle", 2), 0, 2);
            snap.Win11ContextMenu = Clamp(ReadInt(root, "win11ContextMenu", 1), 0, 1);
            snap.Win10RibbonOnWin10 = ReadBool(root, "win10RibbonOnWin10", false);

            Dictionary<string, object> choices = GetDict(root, "win11Choices");
            if (choices != null)
                foreach (KeyValuePair<string, object> kv in choices)
                    if (kv.Value is long) snap.Win11Choices[kv.Key] = (int)(long)kv.Value;

            Dictionary<string, object> opts = GetDict(root, "options");
            if (opts != null)
                foreach (KeyValuePair<string, object> kv in opts)
                    if (kv.Value is bool) snap.Options[kv.Key] = (bool)kv.Value;

            Dictionary<string, object> nav = GetDict(root, "navHidden");
            if (nav != null)
                foreach (KeyValuePair<string, object> kv in nav)
                    if (kv.Value is bool) snap.NavHidden[kv.Key] = (bool)kv.Value;

            Dictionary<string, object> typo = GetDict(root, "typography");
            if (typo != null)
            {
                string face = ReadString(typo, "fontFace", "Segoe UI");
                if (!string.IsNullOrEmpty(face)) snap.FontFace = face;
                snap.FontSizePt = Clamp(ReadInt(typo, "fontSizePt", 9), 8, 12);
                List<object> targets = GetList(typo, "targets");
                if (targets != null && targets.Count == 5)
                {
                    bool[] ft = new bool[5];
                    for (int i = 0; i < 5; i++) ft[i] = targets[i] is bool ? (bool)targets[i] : true;
                    snap.FontTargets = ft;
                }
            }

            snap.NavigationFlags = ReadInt(root, "navigationFlags", 0) & (NavigationStyle.HideUp | NavigationStyle.HideSearch |
                NavigationStyle.FileToolbar | NavigationStyle.CaptionLeft | NavigationStyle.HideAddress |
                NavigationStyle.HideBack | NavigationStyle.HideForward | NavigationStyle.HideHistory |
                NavigationStyle.TravelReorder | NavigationStyle.TallNavBar | NavigationStyle.DetailsBottom |
                NavigationStyle.NavGlass);

            Dictionary<string, object> tbObj = GetDict(root, "toolbar");
            if (tbObj != null)
            {
                ToolbarConfig tb = new ToolbarConfig();
                tb.Enabled = ReadInt(tbObj, "enabled", 0) & ToolbarConfig.Mask;
                tb.Right = ReadInt(tbObj, "right", 0) & ToolbarConfig.Mask;
                tb.Left = ReadInt(tbObj, "left", 0) & ToolbarConfig.Mask & ~tb.Right;
                tb.SpacerEnabled = ReadInt(tbObj, "spacerEnabled", 0) & ToolbarConfig.SpacerMask;
                tb.SpacerRight = ReadInt(tbObj, "spacerRight", 0) & ToolbarConfig.SpacerMask;
                tb.SpacerLeft = ReadInt(tbObj, "spacerLeft", 0) & ToolbarConfig.SpacerMask & ~tb.SpacerRight;
                tb.AltBackground = ReadBool(tbObj, "altBackground", false);
                tb.IconColor = ReadInt(tbObj, "iconColor", -1);

                List<object> tp = GetList(tbObj, "travelPositions");
                if (tp != null && tp.Count >= 2)
                {
                    tb.TravelPositions[0] = Clamp(ToInt(tp[0], 0), 0, 2);
                    tb.TravelPositions[1] = Clamp(ToInt(tp[1], 0), 0, 2);
                }

                List<object> to = GetList(tbObj, "travelOrder");
                if (to != null && to.Count >= 3)
                {
                    int[] norm = ToolbarConfig.NormalizeTravelOrder(new int[] { ToInt(to[0], 0), ToInt(to[1], 1), ToInt(to[2], 2) });
                    Array.Copy(norm, tb.TravelOrder, 3);
                }

                List<object> ao = GetList(tbObj, "allOrder");
                if (ao != null && ao.Count > 0)
                {
                    List<string> tokens = new List<string>();
                    foreach (object item in ao)
                    {
                        string s = item as string;
                        if (!string.IsNullOrEmpty(s)) tokens.Add(s);
                    }
                    int[] parsedAll = ToolbarConfig.ParseAllOrder(string.Join(",", tokens.ToArray()), null);
                    Array.Copy(parsedAll, tb.AllOrder, ToolbarConfig.TotalCount);
                    tb.SyncSubOrdersFromAll();
                }

                List<object> icons = GetList(tbObj, "icons");
                if (icons != null)
                {
                    for (int i = 0; i < ToolbarConfig.Count && i < icons.Count; i++)
                    {
                        tb.Icons[i] = SafeNormalizePath(icons[i] as string);
                    }
                }
                snap.Toolbar = tb;
            }

            List<object> customList = GetList(root, "customItems");
            if (customList != null)
            {
                foreach (object obj in customList)
                {
                    Dictionary<string, object> entry = obj as Dictionary<string, object>;
                    if (entry == null) continue;
                    string path = ReadString(entry, "path", string.Empty);
                    if (string.IsNullOrEmpty(path)) continue;
                    snap.CustomItems.Add(new CustomItemSnapshot
                    {
                        Name = ReadString(entry, "name", string.Empty),
                        Path = path,
                        IsFile = ReadBool(entry, "isFile", false),
                        Enabled = ReadBool(entry, "enabled", true),
                        IconPath = SafeNormalizePath(ReadString(entry, "iconPath", null))
                    });
                }
            }

            return snap;
        }

        public static void ExportToFile(string filePath, Snapshot snap)
        {
            File.WriteAllText(filePath, Serialize(snap), new UTF8Encoding(false));
        }

        public static Snapshot ImportFromFile(string filePath)
        {
            return Deserialize(File.ReadAllText(filePath, Encoding.UTF8));
        }

        private static string SafeNormalizePath(string value)
        {
            if (string.IsNullOrEmpty(value)) return null;
            try { return CustomNavigation.NormalizeIconPath(value); }
            catch (ArgumentException) { return null; }
            catch (NotSupportedException) { return null; }
        }

        private static int Clamp(int v, int min, int max) { return v < min ? min : (v > max ? max : v); }

        private static int ToInt(object o, int defVal)
        {
            if (o is long) return (int)(long)o;
            return defVal;
        }

        private static int ReadInt(Dictionary<string, object> d, string key, int defVal)
        {
            object v;
            if (d.TryGetValue(key, out v) && v is long) return (int)(long)v;
            return defVal;
        }

        private static bool ReadBool(Dictionary<string, object> d, string key, bool defVal)
        {
            object v;
            if (d.TryGetValue(key, out v) && v is bool) return (bool)v;
            return defVal;
        }

        private static string ReadString(Dictionary<string, object> d, string key, string defVal)
        {
            object v;
            if (d.TryGetValue(key, out v) && v is string) return (string)v;
            return defVal;
        }

        private static Dictionary<string, object> GetDict(Dictionary<string, object> d, string key)
        {
            object v;
            return d.TryGetValue(key, out v) ? v as Dictionary<string, object> : null;
        }

        private static List<object> GetList(Dictionary<string, object> d, string key)
        {
            object v;
            return d.TryGetValue(key, out v) ? v as List<object> : null;
        }

        private static StringBuilder Indent(StringBuilder sb, int level)
        {
            for (int i = 0; i < level; i++) sb.Append("  ");
            return sb;
        }

        private static void WriteProp(StringBuilder sb, string key, int val, int level, bool comma)
        {
            Indent(sb, level);
            WriteStr(sb, key);
            sb.Append(": ").Append(val.ToString(CultureInfo.InvariantCulture)).Append(comma ? ",\n" : "\n");
        }

        private static void WriteProp(StringBuilder sb, string key, bool val, int level, bool comma)
        {
            Indent(sb, level);
            WriteStr(sb, key);
            sb.Append(": ").Append(val ? "true" : "false").Append(comma ? ",\n" : "\n");
        }

        private static void WriteProp(StringBuilder sb, string key, string val, int level, bool comma)
        {
            Indent(sb, level);
            WriteStr(sb, key);
            sb.Append(": ");
            WriteStr(sb, val ?? string.Empty);
            sb.Append(comma ? ",\n" : "\n");
        }

        private static void WriteIntArray(StringBuilder sb, string key, int[] vals, int level, bool comma)
        {
            Indent(sb, level);
            WriteStr(sb, key);
            sb.Append(": [");
            if (vals != null)
            {
                for (int i = 0; i < vals.Length; i++)
                {
                    if (i > 0) sb.Append(", ");
                    sb.Append(vals[i].ToString(CultureInfo.InvariantCulture));
                }
            }
            sb.Append(comma ? "],\n" : "]\n");
        }

        private static void WriteBoolDict(StringBuilder sb, string key, Dictionary<string, bool> dict, int level, bool comma)
        {
            Indent(sb, level);
            WriteStr(sb, key);
            sb.Append(": {");
            if (dict != null && dict.Count > 0)
            {
                sb.Append("\n");
                List<string> keys = new List<string>(dict.Keys);
                keys.Sort(StringComparer.OrdinalIgnoreCase);
                for (int i = 0; i < keys.Count; i++)
                {
                    WriteProp(sb, keys[i], dict[keys[i]], level + 1, i + 1 < keys.Count);
                }
                Indent(sb, level);
            }
            sb.Append(comma ? "},\n" : "}\n");
        }

        private static void WriteIntDict(StringBuilder sb, string key, Dictionary<string, int> dict, int level, bool comma)
        {
            Indent(sb, level);
            WriteStr(sb, key);
            sb.Append(": {");
            if (dict != null && dict.Count > 0)
            {
                sb.Append("\n");
                List<string> keys = new List<string>(dict.Keys);
                keys.Sort(StringComparer.OrdinalIgnoreCase);
                for (int i = 0; i < keys.Count; i++)
                {
                    WriteProp(sb, keys[i], dict[keys[i]], level + 1, i + 1 < keys.Count);
                }
                Indent(sb, level);
            }
            sb.Append(comma ? "},\n" : "}\n");
        }

        private static void WriteStr(StringBuilder sb, string s)
        {
            sb.Append('"');
            for (int i = 0; i < s.Length; i++)
            {
                char ch = s[i];
                switch (ch)
                {
                    case '"': sb.Append("\\\""); break;
                    case '\\': sb.Append("\\\\"); break;
                    case '\b': sb.Append("\\b"); break;
                    case '\f': sb.Append("\\f"); break;
                    case '\n': sb.Append("\\n"); break;
                    case '\r': sb.Append("\\r"); break;
                    case '\t': sb.Append("\\t"); break;
                    default:
                        if (ch < 32) sb.AppendFormat(CultureInfo.InvariantCulture, "\\u{0:x4}", (int)ch);
                        else sb.Append(ch);
                        break;
                }
            }
            sb.Append('"');
        }

        private sealed class JsonParser
        {
            private readonly string text;
            private int pos;

            public JsonParser(string text)
            {
                this.text = text ?? string.Empty;
            }

            public object ParseRoot()
            {
                SkipWs();
                object val = ParseValue();
                SkipWs();
                if (pos != text.Length) throw new InvalidDataException("Unexpected trailing JSON content.");
                return val;
            }

            private object ParseValue()
            {
                SkipWs();
                if (pos >= text.Length) throw new InvalidDataException("Unexpected end of JSON.");
                char c = text[pos];
                if (c == '{') return ParseObject();
                if (c == '[') return ParseArray();
                if (c == '"') return ParseString();
                if (c == 't') { Expect("true"); return true; }
                if (c == 'f') { Expect("false"); return false; }
                if (c == 'n') { Expect("null"); return null; }
                if (c == '-' || (c >= '0' && c <= '9')) return ParseInt();
                throw new InvalidDataException("Unexpected JSON token.");
            }

            private Dictionary<string, object> ParseObject()
            {
                pos++;
                Dictionary<string, object> dict = new Dictionary<string, object>(StringComparer.OrdinalIgnoreCase);
                SkipWs();
                if (pos < text.Length && text[pos] == '}') { pos++; return dict; }
                while (true)
                {
                    SkipWs();
                    if (pos >= text.Length || text[pos] != '"') throw new InvalidDataException("Expected JSON property name.");
                    string key = ParseString();
                    SkipWs();
                    if (pos >= text.Length || text[pos] != ':') throw new InvalidDataException("Expected ':' after property name.");
                    pos++;
                    dict[key] = ParseValue();
                    SkipWs();
                    if (pos >= text.Length) throw new InvalidDataException("Unterminated JSON object.");
                    if (text[pos] == '}') { pos++; break; }
                    if (text[pos] != ',') throw new InvalidDataException("Expected ',' in JSON object.");
                    pos++;
                }
                return dict;
            }

            private List<object> ParseArray()
            {
                pos++;
                List<object> list = new List<object>();
                SkipWs();
                if (pos < text.Length && text[pos] == ']') { pos++; return list; }
                while (true)
                {
                    list.Add(ParseValue());
                    SkipWs();
                    if (pos >= text.Length) throw new InvalidDataException("Unterminated JSON array.");
                    if (text[pos] == ']') { pos++; break; }
                    if (text[pos] != ',') throw new InvalidDataException("Expected ',' in JSON array.");
                    pos++;
                }
                return list;
            }

            private string ParseString()
            {
                pos++;
                StringBuilder sb = new StringBuilder();
                while (pos < text.Length)
                {
                    char c = text[pos++];
                    if (c == '"') return sb.ToString();
                    if (c == '\\')
                    {
                        if (pos >= text.Length) throw new InvalidDataException("Unterminated escape in JSON string.");
                        char esc = text[pos++];
                        switch (esc)
                        {
                            case '"': sb.Append('"'); break;
                            case '\\': sb.Append('\\'); break;
                            case '/': sb.Append('/'); break;
                            case 'b': sb.Append('\b'); break;
                            case 'f': sb.Append('\f'); break;
                            case 'n': sb.Append('\n'); break;
                            case 'r': sb.Append('\r'); break;
                            case 't': sb.Append('\t'); break;
                            case 'u':
                                if (pos + 4 > text.Length) throw new InvalidDataException("Invalid unicode escape.");
                                int code = int.Parse(text.Substring(pos, 4), NumberStyles.HexNumber, CultureInfo.InvariantCulture);
                                sb.Append((char)code);
                                pos += 4;
                                break;
                            default:
                                throw new InvalidDataException("Invalid escape in JSON string.");
                        }
                    }
                    else sb.Append(c);
                }
                throw new InvalidDataException("Unterminated JSON string.");
            }

            private long ParseInt()
            {
                int start = pos;
                if (text[pos] == '-') pos++;
                int digits = 0;
                while (pos < text.Length && text[pos] >= '0' && text[pos] <= '9') { pos++; digits++; }
                if (digits == 0) throw new InvalidDataException("Invalid JSON number.");
                // Consume fractional/exponent part cleanly if present, though only ints are written.
                if (pos < text.Length && text[pos] == '.')
                {
                    pos++;
                    while (pos < text.Length && text[pos] >= '0' && text[pos] <= '9') pos++;
                }
                long result;
                if (!long.TryParse(text.Substring(start, pos - start), NumberStyles.Integer, CultureInfo.InvariantCulture, out result))
                {
                    double dbl;
                    if (!double.TryParse(text.Substring(start, pos - start), NumberStyles.Float, CultureInfo.InvariantCulture, out dbl))
                        throw new InvalidDataException("Invalid JSON number.");
                    result = (long)dbl;
                }
                return result;
            }

            private void Expect(string lit)
            {
                if (pos + lit.Length > text.Length || string.Compare(text, pos, lit, 0, lit.Length, StringComparison.Ordinal) != 0)
                    throw new InvalidDataException("Unexpected JSON literal.");
                pos += lit.Length;
            }

            private void SkipWs()
            {
                while (pos < text.Length && char.IsWhiteSpace(text[pos])) pos++;
            }
        }
    }
}
