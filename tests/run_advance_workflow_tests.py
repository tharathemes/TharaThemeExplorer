"""Exercise the actual extension workflow methods against simulated Windows operations."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / 'src/Forms/NavigationOptions.cs').read_text(encoding='utf-8')
template = (root / 'tests/AdvanceWorkflowCheck.cs').read_text(encoding='utf-8')

def method(signature):
    start = src.index(signature)
    opening = src.index('{', start)
    depth = 1
    for index in range(opening + 1, len(src)):
        if src[index] == '{': depth += 1
        if src[index] == '}':
            depth -= 1
            if not depth:
                return src[start:index + 1]
    raise ValueError(signature)

methods = '\n'.join(method(s) for s in (
    'private bool ApplyNavigationOptions(int selection)',
    'private void AddNavigationExtension()',
    'private void RemoveNavigationExtension()'))

with tempfile.TemporaryDirectory(prefix='thara-advance-tests-') as temp:
    temp = Path(temp)
    source = temp / 'AdvanceWorkflowCheck.cs'
    exe = temp / 'AdvanceWorkflowCheck.exe'
    source.write_text(template.replace('// __TEST_METHODS__', methods), encoding='utf-8')
    if os.name == 'nt':
        framework = Path(os.environ['WINDIR']) / 'Microsoft.NET/Framework/v4.0.30319/csc.exe'
        subprocess.run([str(framework), '/nologo', '/target:exe', '/out:' + str(exe), str(source)], check=True)
        subprocess.run([str(exe)], check=True)
    else:
        # Use the same locally supplied compiler and reference assemblies as build.py.
        workspace = root.parent
        refs = workspace / 'net40refs/build/.NETFramework/v4.0'
        dotnet = workspace / 'dotnet-sdk/dotnet'
        csc = workspace / 'dotnet-sdk/sdk/8.0.428/Roslyn/bincore/csc.dll'
        mono = workspace / 'mono-root/usr/bin/mono-sgen'
        subprocess.run([str(dotnet), str(csc), '/nologo', '/noconfig', '/nostdlib+',
                        '/target:exe', '/langversion:5', '/reference:' + str(refs / 'mscorlib.dll'),
                        '/reference:' + str(refs / 'System.dll'), '/out:' + str(exe), str(source)], check=True)
        env = dict(os.environ)
        env['MONO_CFG_DIR'] = str(workspace / 'mono-root/etc')
        env['MONO_PATH'] = str(workspace / 'mono-root/usr/lib/mono/4.5')
        env['LD_LIBRARY_PATH'] = str(workspace / 'mono-root/usr/lib')
        subprocess.run([str(mono), str(exe)], env=env, check=True)
