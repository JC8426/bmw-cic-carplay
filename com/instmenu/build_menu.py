#!/usr/bin/env python3
"""Build the CIC menu with the QNX6_SH4 toolchain. Only instmenu is shipped."""
import argparse
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / 'cpl/tools'))
from build import Qnx6Sh4Tool, rel, stub_lib, version


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='output directory')
    out = parser.parse_args().directory.resolve()
    out.mkdir(parents=True, exist_ok=True)
    src = ROOT / 'com/instmenu/src/instmenu.c'
    declarations = src.read_text(encoding='utf-8')
    ver = version()
    tool = Qnx6Sh4Tool()
    # Link-only stubs are built beside the executable and never distributed.
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        work = Path(tmp)
        libs = []
        for prefix, name in [('gf_', 'libgf.so.1'),
                             ('lmgr', 'libproject_qnxapp_collect_srvlayermanager_client.so')]:
            symbols = set(re.findall(r'^extern .*?\b(' + prefix + r'\w+)\(', declarations, re.M))
            if not symbols:
                raise SystemExit(f'Missing function declarations for {name}')
            libs.append(stub_lib(tool, work, name, symbols))
        exe = work / 'instmenu'
        flags = ['-m4', '-ml', '-std=gnu99', '-D_QNX_SOURCE', '-DIM_LOOKUP_STDIO',
                 '-Os', '-Wall', '-Werror=array-bounds', f'-DIM_VERSION="{ver}"', '-Isrc/plugin']
        print(tool.run('ntosh-gcc-3.3.5', flags + [rel(src), *libs, '-o', exe]), end='')
        tool.run('ntosh-strip', [exe])
        data = exe.read_bytes()
        if data[:6] != b'\x7fELF\x01\x01' or int.from_bytes(data[18:20], 'little') != 42:
            raise SystemExit('Expected a little-endian 32-bit SH executable')
        for marker in ('CIC Carplay installer', 'by johnny chan', 'v' + ver, 'INST_STICK'):
            if marker.encode('ascii') not in data:
                raise SystemExit(f'Missing menu marker {marker!r}')
        exe.replace(out / 'instmenu')
    print(f'instmenu {ver}  {len(data)} bytes')


if __name__ == '__main__':
    main()
