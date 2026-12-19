"""Exercise the real command layout and registry persistence code."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
sources = [root / 'tests/ToolbarLayoutStateCheck.cs', root / 'src/Core/ToolbarLayoutState.cs', root / 'src/Core/ToolbarConfig.cs']
with tempfile.TemporaryDirectory(prefix='thara-layout-tests-') as folder:
    exe = Path(folder) / 'ToolbarLayoutStateCheck.exe'
    if os.name == 'nt':
        compiler = Path(os.environ['WINDIR']) / 'Microsoft.NET/Framework/v4.0.30319/csc.exe'
        command = [str(compiler), '/nologo', '/target:exe', '/reference:System.Core.dll', '/out:' + str(exe)]
        subprocess.run(command + [str(p) for p in sources], check=True)
        subprocess.run([str(exe)], check=True)
    else:
        workspace = root.parent
        refs = workspace / 'net40refs/build/.NETFramework/v4.0'
        dotnet = workspace / 'dotnet-sdk/dotnet'
        csc = workspace / 'dotnet-sdk/sdk/8.0.428/Roslyn/bincore/csc.dll'
        mono = workspace / 'mono-root/usr/bin/mono-sgen'
        command = [str(dotnet), str(csc), '/nologo', '/noconfig', '/nostdlib+', '/target:exe', '/langversion:5',
                   '/reference:' + str(refs / 'mscorlib.dll'), '/reference:' + str(refs / 'System.dll'),
                   '/reference:' + str(refs / 'System.Core.dll'), '/out:' + str(exe)]
        subprocess.run(command + [str(p) for p in sources], check=True)
        env = dict(os.environ, MONO_CFG_DIR=str(workspace / 'mono-root/etc'),
                   MONO_PATH=str(workspace / 'mono-root/usr/lib/mono/4.5'),
                   LD_LIBRARY_PATH=str(workspace / 'mono-root/usr/lib'))
        subprocess.run([str(mono), str(exe)], env=env, check=True)
