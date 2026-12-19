using System;
using System.Collections.Generic;

// The runner injects the real Add, Remove and Apply methods from NavigationOptions.cs.
static class NavigationStyle
{
    public const int FileToolbar = 64;
    public const int TravelReorder = 4096;
    public const int TallNavBar = 8192;
    public static int options, addCalls, removeCalls, saves;
    public static bool registered, installed, cancel, verificationFails;
    public static int Read() { return options & (1 | 16 | 64 | 128 | 256 | 512 | 1024 | 2048 | TravelReorder | TallNavBar); }
    public static void Save(int value) { options = value; saves++; }
    public static bool Registered() { return registered; }
    public static bool Installed() { return installed; }
    public static void Configure(bool install)
    {
        if (cancel) throw new OperationCanceledException();
        if (install)
        {
            addCalls++;
            if (!verificationFails) { registered = true; installed = true; }
        }
        else { removeCalls++; registered = false; installed = false; }
    }
}
static class ShellHelper
{
    public static readonly List<string> RunLog = new List<string>();
    public static int restarts;
    public static bool failRestart;
    public static string MyName = "test";
    public static void RefreshExplorer(bool restart)
    {
        if (!restart) throw new Exception("A full Explorer restart was expected.");
        restarts++;
        if (failRestart) throw new InvalidOperationException("restart failed");
    }
    public static void SaveLog() { }
    public static void LogErr(string unused, Exception ex) { RunLog.Add(ex.Message); }
    public static string LogPath() { return "test.log"; }
}
static class ThemeColors { public static int CBlue = 1, CRed = 2; }
static class Cursors { public static object WaitCursor = new object(), Default = new object(); }
enum MessageBoxButtons { OK, YesNo }
enum MessageBoxIcon { Error, Question }
enum DialogResult { Yes, No }
static class MessageBox
{
    public static int errors;
    public static DialogResult answer = DialogResult.Yes;
    public static DialogResult Show(object owner, string text, string title, MessageBoxButtons buttons, MessageBoxIcon icon)
    {
        if (icon == MessageBoxIcon.Error) errors++;
        return answer;
    }
}
class ToolbarConfig
{
    public static int saves;
    public int Enabled;
    public void Save() { saves++; }
    public ToolbarConfig Clone() { return new ToolbarConfig { Enabled = Enabled }; }
}
class Scenario
{
    public object Cursor;
    public int navigationInitial;
    public bool extensionRegistered, extensionReady, extensionRestartPending, toolbarChanged;
    public string pendingNavigationError;
    public DateTime navigationCheckAfter;
    public ToolbarConfig toolbarInitial = new ToolbarConfig();
    public ToolbarConfig selectedToolbar = new ToolbarConfig();
    public int availabilityUpdates, dirtyUpdates;
    public ToolbarConfig ToolbarSelection() { return selectedToolbar; }
    public bool ToolbarChanged() { return toolbarChanged; }
    public void SetStatus(string text, int color) { }
    public void UpdateExtensionAvailability() { availabilityUpdates++; }
    public void UpdateDirty() { dirtyUpdates++; }
    // __TEST_METHODS__
    public bool Apply(int value) { return ApplyNavigationOptions(value); }
    public void Add() { AddNavigationExtension(); }
    public void Remove() { RemoveNavigationExtension(); }
}
public static class AdvanceWorkflowCheck
{
    static void Check(bool value) { if (!value) throw new Exception("Advance workflow check failed."); }
    static void Reset()
    {
        NavigationStyle.options = NavigationStyle.addCalls = NavigationStyle.removeCalls = NavigationStyle.saves = 0;
        NavigationStyle.registered = NavigationStyle.installed = NavigationStyle.cancel = NavigationStyle.verificationFails = false;
        ShellHelper.restarts = 0; ShellHelper.failRestart = false; ShellHelper.RunLog.Clear();
        MessageBox.answer = DialogResult.Yes; MessageBox.errors = 0;
        ToolbarConfig.saves = 0;
    }
    public static void Main()
    {
        Reset();
        var absent = new Scenario();
        Check(!absent.Apply(16));
        Check(NavigationStyle.options == 16 && NavigationStyle.addCalls == 0 && ShellHelper.restarts == 0);

        Reset();
        NavigationStyle.options = 64; NavigationStyle.registered = NavigationStyle.installed = true;
        var configured = new Scenario { extensionRegistered = true, extensionReady = true, navigationInitial = 64, toolbarChanged = true };
        Check(configured.Apply(64));
        Check(ToolbarConfig.saves == 1 && NavigationStyle.addCalls == 0 && ShellHelper.restarts == 0);

        Reset();
        NavigationStyle.options = NavigationStyle.TravelReorder;
        NavigationStyle.registered = NavigationStyle.installed = true;
        var reordered = new Scenario { extensionRegistered = true, extensionReady = true,
            navigationInitial = NavigationStyle.TravelReorder, toolbarChanged = true };
        Check(reordered.Apply(NavigationStyle.TravelReorder));
        Check(ToolbarConfig.saves == 1);

        Reset();
        NavigationStyle.options = 1 | 16 | 32 | 64 | 128;
        NavigationStyle.registered = true; // Older installed extension requires an explicit update.
        var upgrade = new Scenario { extensionRegistered = true, navigationInitial = NavigationStyle.Read() };
        upgrade.Add();
        Check(NavigationStyle.addCalls == 1 && ShellHelper.restarts == 1);
        Check(NavigationStyle.options == (1 | 16 | 64 | 128));
        Check(upgrade.extensionReady && upgrade.extensionRegistered && !upgrade.extensionRestartPending);

        Reset();
        NavigationStyle.cancel = true;
        var canceled = new Scenario(); canceled.Add();
        Check(NavigationStyle.saves == 0 && ShellHelper.restarts == 0 && !canceled.extensionReady);

        Reset();
        NavigationStyle.verificationFails = true;
        var invalid = new Scenario(); invalid.Add();
        Check(ShellHelper.restarts == 0 && NavigationStyle.saves == 0 && MessageBox.errors == 1 && !invalid.extensionReady);

        Reset();
        NavigationStyle.options = 16; ShellHelper.failRestart = true;
        var incomplete = new Scenario(); incomplete.Add();
        Check(incomplete.extensionReady && incomplete.extensionRestartPending && ShellHelper.restarts == 1 && MessageBox.errors == 1);
        ShellHelper.failRestart = false; incomplete.Add();
        Check(incomplete.extensionReady && !incomplete.extensionRestartPending && ShellHelper.restarts == 2 && NavigationStyle.options == 16);

        Reset();
        NavigationStyle.options = 1 | 64; NavigationStyle.registered = NavigationStyle.installed = true;
        var existing = new Scenario { extensionRegistered = true, extensionReady = true, navigationInitial = NavigationStyle.Read() };
        existing.Remove();
        Check(NavigationStyle.removeCalls == 1 && !existing.extensionReady && !existing.extensionRegistered);
        Check(ShellHelper.restarts == 1 && NavigationStyle.options == (1 | 64) && NavigationStyle.saves == 0);
        existing.Add();
        Check(existing.extensionReady && NavigationStyle.options == (1 | 64));

        Reset();
        NavigationStyle.options = 16; NavigationStyle.registered = NavigationStyle.installed = true; NavigationStyle.cancel = true;
        var keep = new Scenario { extensionRegistered = true, extensionReady = true, navigationInitial = 16 };
        keep.Remove();
        Check(keep.extensionRegistered && keep.extensionReady && NavigationStyle.options == 16 && ShellHelper.restarts == 0 && MessageBox.errors == 0);
        Console.WriteLine("PASS explicit Add, no implicit setup on Apply, upgrade migration, restart retry, and preference-preserving removal");
    }
}
