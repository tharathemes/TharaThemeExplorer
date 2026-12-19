"""Run isolated, host-side simulations of the native toolbar code."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
native = root / "src" / "Native"
tests = root / "tests"
compiler = os.environ.get("CXX", "g++")

with tempfile.TemporaryDirectory(prefix="thara-native-tests-") as temporary:
    work = Path(temporary)
    classic = (native / "ClassicToolbar.cpp").read_text(encoding="utf-8")
    modern = (native / "Modern.cpp").read_text(encoding="utf-8")
    settings = (native / "ToolbarSettings.h").read_text(encoding="utf-8")
    band = (native / "ClassicBand.cpp").read_text(encoding="utf-8")
    navigation = (native / "Navigation.cpp").read_text(encoding="utf-8")
    actions = (native / "FileActions.cpp").read_text(encoding="utf-8")
    (work / "FileActionsCycleImpl.inc").write_text(
        actions[actions.index("HRESULT CycleSelection("):actions.index("\n}\n\nDWORD QueryFileActionState")], encoding="utf-8")
    (work / "FileActionsStateImpl.inc").write_text(
        actions[actions.index("DWORD QueryFileActionState("):actions.index("\nHRESULT ExecuteFileAction(")], encoding="utf-8")
    (work / "WindowsFontGlyphImpl.inc").write_text(
        classic[classic.index("static const wchar_t WindowsCommandGlyphs"):classic.index("// Fallback masks are embedded")], encoding="utf-8")
    (work / "WindowsFontIconImpl.inc").write_text(
        classic[classic.index("HICON DefaultIcon("):classic.index("BOOL CALLBACK FindBackToolbar")], encoding="utf-8")
    (work / "LayoutDetectionImpl.inc").write_text(
        navigation[navigation.index("static bool IsModernExplorerLayout()"):navigation.index("struct Frame;\n")], encoding="utf-8")
    (work / "ClassicToolbarImpl.inc").write_text(
        classic[classic.index("struct ClassicToolbar\n"):classic.index("} // namespace TharaNav")], encoding="utf-8")
    (work / "FolderDrawingImpl.inc").write_text(
        classic[classic.index("static bool DrawFolderCommand("):classic.index("struct ClassicToolbar\n")], encoding="utf-8")
    (work / "ModernToolbarImpl.inc").write_text(
        modern[modern.index("class ToolbarClick final"):modern.index("struct Modern;")], encoding="utf-8")
    (work / "RetryGateImpl.inc").write_text(
        settings[settings.index("struct ToolbarRetryGate"):settings.index("ToolbarSettings ReadToolbarSettings()")], encoding="utf-8")
    (work / "BandImplementation.inc").write_text(
        band[band.index("int ClassicBand::FindIndex()"):band.index("} // namespace TharaNav")], encoding="utf-8")
    (work / "FrameImplementation.inc").write_text(
        navigation[navigation.index("constexpr DWORD Attached"):navigation.index("static bool IsExplorer()")]
        + "\nDWORD Options(){return simulatedOptions;}\n"
        + navigation[navigation.index("struct Frame;\n"):navigation.index("class Site final")], encoding="utf-8")
    travel = (native / "ClassicTravelControls.h").read_text(encoding="utf-8")
    (work / "ClassicTravelControlsImpl.inc").write_text(travel[travel.index("namespace TharaNav"):], encoding="utf-8")
    tallnav = (native / "ClassicTallNav.h").read_text(encoding="utf-8")
    (work / "ClassicTallNavImpl.inc").write_text(tallnav[tallnav.index("namespace TharaNav"):], encoding="utf-8")
    for name in ("ClassicTallNavCheck", "ClassicTravelControlsCheck", "ToolbarPaletteCheck", "WindowsFontGlyphCheck", "FolderDrawingCheck", "LayoutDetectionCheck", "FileActionsCycleCheck", "ClassicToolbarCheck", "ModernToolbarCheck", "FrameCheck", "CaptionPlacementCheck"):
        source = work / (name + ".cpp")
        shutil.copyfile(tests / source.name, source)
        output = work / (name + (".exe" if os.name == "nt" else ""))
        subprocess.run([compiler, "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                        "-I", str(native), str(source), "-o", str(output)], check=True)
        args = [str(output)]
        if name == "ModernToolbarCheck": args.append(str(work / "modern-alt.xaml"))
        subprocess.run(args, check=True)
        if name == "ModernToolbarCheck":
            xaml = ET.parse(work / "modern-alt.xaml").getroot()
            assert xaml.tag.endswith("AppBarButton")
            assert len([node for node in xaml.iter() if node.tag.endswith("VisualState")]) >= 4
            print("PASS generated modern button markup is well-formed XML")
