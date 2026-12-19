"""Check architecture and COM exports of the packaged native extension DLLs."""
from pathlib import Path
import struct

root = Path(__file__).resolve().parents[1] / 'src' / 'Resources' / 'Navigation'
for arch, machine in [('x86', 0x14c), ('x64', 0x8664), ('arm64', 0xaa64)]:
    data = (root / (arch + '.dll')).read_bytes()
    u16 = lambda pos: struct.unpack_from('<H', data, pos)[0]
    u32 = lambda pos: struct.unpack_from('<I', data, pos)[0]
    pe = u32(0x3c)
    assert data[:2] == b'MZ' and data[pe:pe+4] == b'PE\0\0'
    assert u16(pe+4) == machine and (u16(pe+22) & 0x2000)
    count, optsize = u16(pe+6), u16(pe+20)
    opt = pe+24
    dirs = opt + (112 if u16(opt) == 0x20b else 96)
    section_offset = opt + optsize
    sections = []
    for i in range(count):
        off = section_offset + 40*i
        virtual_size, virtual, raw_size, raw = struct.unpack_from('<IIII', data, off+8)
        sections.append((virtual, max(virtual_size, raw_size), raw))
    def offset(rva):
        for base, length, raw in sections:
            if base <= rva < base+length:
                return raw+rva-base
        raise ValueError('Invalid RVA: %x' % rva)
    def cstr(pos):
        return data[pos:data.index(b'\0', pos)].decode('ascii')
    exp = offset(u32(dirs))
    num_names, names_rva = u32(exp+24), u32(exp+32)
    names = {cstr(offset(u32(offset(names_rva)+4*i))) for i in range(num_names)}
    assert {'DllGetClassObject', 'DllCanUnloadNow'} <= names, (arch, names)
    imp_rva = u32(dirs+8)
    imports = []
    if imp_rva:
        imp = offset(imp_rva)
        while u32(imp+12):
            imports.append(cstr(offset(u32(imp+12))))
            imp += 20
    assert not any(x.lower().startswith(('libgcc', 'libstdc++', 'libwinpthread')) for x in imports), (arch, imports)
    print('PASS %s machine, COM exports, and Windows DLL dependencies' % arch)
