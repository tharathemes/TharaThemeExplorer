# Thara Theme Explorer (v3)

**Thara Theme Explorer** is a Windows 10 and Windows 11 customization utility that combines a DPI-aware, Light/Dark theme-adaptive C# Windows Forms app (`3.0.0.0`) with a native C++ File Explorer extension (`v2.2.0.62`, x86/x64/ARM64).

## Features (v3)

- **Windows 11 & Windows 10 Layout Switching**
  - Switch between **Windows 7 Command bar**, **Windows 10 Ribbon**, and **Windows 11 Modern bar** with theme-adaptive Explorer layout previews.
  - Switch between **Windows 10 Classic full menu** and **Windows 11 Modern Fluent acrylic** context menus, plus quick `"Add Take Ownership"` integration.
  - **Disable Mica effect in Explorer windows** across Windows 7 Command bar, Windows 10 Ribbon, and Windows 11 Modern bar layouts (enforced dynamically by the background `/watch` handler on open/reload/tab changes).
- **Navigation Pane & This PC Tweaks**
  - Show/hide special folders (`Home`, `Gallery`, `OneDrive`, `Libraries`, `Recycle Bin`, `Control Panel`, `User folder`, `Network`), reorder `Home` and `Gallery`, add custom folder entries with custom icons, and toggle user folders in `This PC`.
  - Classic window titlebar & status bar options (`Show status bar`, `Hide folder title in title bar`, `Hide folder icon in title bar`) with live inline mini previews.
- **Typography**
  - Customize Explorer icon/menu/message/status/caption fonts and point sizes cleanly.
- **Advanced Extension & Custom Navigation Bar**
  - Native C++ Explorer extension (`Add` / `Update` / `Remove` / `Restart`) with architecture auto-selection (`x86`, `x64`, `ARM64`).
  - **File Explorer Control** with live inline mini previews for:
    - **Sync Control Panel & theme colors** (merges Control Panel, Run dialog, copy/properties/MMC title bars, and theme bitmap synchronization)
    - **Move Title Bar Buttons** (left/right window caption controls)
    - **Tall navigation bar** (taller centered classic navigation bar)
    - **Show details pane on the bottom** (moves the classic details pane back to the bottom)
    - **Glass on navigation bar** (removes the navigation bar background so window backdrop / Mica shows through seamlessly)
  - **Custom Navigation bar** with a full-width real-time **`LIVE BAR PREVIEW`** directly above the drag-and-drop `Left / Middle / Right` command organizer, custom `.ico` icons, custom icon tint color, hover highlights, draggable spacers, and native control visibility toggles (`Back`, `Forward`, `History arrow`, `Up`, `Address bar`, `Search box`).
- **Import / Export Backup**
  - Save and restore complete multi-tab configurations cleanly.

## Build the Application on Windows

1. Clone or download the repository.
2. Open a Command Prompt in `src\` and run:
   ```bat
   build.bat
   ```
3. The self-contained AnyCPU executable is created at `src\bin\Release\TharaThemeExplorer.exe` (embedding the prebuilt native DLLs from `src\Resources\Navigation\`).

> **Note:** `build.bat` compiles with the built-in .NET Framework 4 C# compiler (`csc.exe`) directly and requires no Visual Studio installation. `src\TharaThemeExplorer.csproj` is also kept in sync for MSBuild/.NET 4.0 targeting packs.

## Rebuild the Native Extension (Optional)

Prebuilt `x86.dll`, `x64.dll`, and `arm64.dll` binaries are already included in `src\Resources\Navigation\`. To rebuild them from C++ source (`src\Native\`):

1. Install Visual Studio C++ Desktop Build Tools and a Windows SDK.
2. Open the Visual Studio Native Tools command prompt for **x86**, **x64**, or **ARM64**.
3. Run `src\Native\BuildNative.cmd` from the repository root for each architecture, then run `src\build.bat`.

## Repository Layout

- `src/Core`, `src/Forms`, `src/UI`: Windows Forms application source.
- `src/Native`: Native C++ Explorer extension (`Navigation.cpp`, `ClassicBand.cpp`, `ClassicToolbar.cpp`, `Modern.cpp`, `FileActions.cpp`, `ClassicNavGlass.h`, `DetailsPaneBottom.h`, etc.).
- `src/Resources`: Application icon, header logo, and embedded native DLLs (`src/Resources/Navigation/`).
- `tests/`: Unit and host-side simulation tests (`AdvanceStateCheck`, `AdvanceWorkflowCheck`, `CaptionStatusCheck`, `EmbeddedResourcesCheck`, `SettingsBackupCheck`, `ThemeColorSyncCheck`, `ToolbarConfigCheck`, `ToolbarLayoutStateCheck`, plus native C++ checks).
- `tools/`: Optional asset generators and standalone navigation diagnostics tool.
- `LICENSE.txt`: Software license.
