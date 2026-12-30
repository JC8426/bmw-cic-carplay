#!/usr/bin/env python3
"""Assemble the CarPlay-only community ZIP from clean local build outputs.

Run with --usb <cpl-build>/usb --menu <menu-build>/instmenu
         --out <release>/CIC-Carplay-installer.zip
Only the menu launcher is encoded. Its two child scripts run directly under ksh.
"""

import argparse
import hashlib
import os
from pathlib import Path
import re
import struct
import sys
from tempfile import NamedTemporaryFile
import xml.etree.ElementTree as ET
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path[:0] = [str(ROOT / 'cpl/tools'), str(ROOT / 'aa/tools')]
from build import BLOB_HDR_VERSIONS, DSP_IMAGES, REALTEK_FW_FILES, fnv1a, version  # noqa: E402
from encdec_sh import transform  # noqa: E402

NOTICES = {
    'LICENSE': 'cpl/LICENSE',
    'NOTICE': 'NOTICE',
    'AAPLUGIN-LICENSE.md': 'cpl/src/dsp/LICENSE.md',
    'AAPLUGIN-NOTICE.md': 'cpl/src/dsp/NOTICE.md',
    'INSTMENU-LICENSE.md': 'com/instmenu/LICENSE.md',
    'INSTMENU-NOTICE.md': 'com/instmenu/NOTICE.md',
    'LICENCE.rtlwifi-firmware.txt': 'com/wireless/realtek/LICENCE.rtlwifi-firmware.txt',
}
SETTINGS = ('autostart.off', 'buttons.txt', 'drive.txt', 'maxfps.txt',
            'name.txt', 'split.on', 'split_width.txt', 'switches.list')
PROGRAMS = ('CPPlugin.so', 'libcicplay.so', 'cicaalive', 'dspload', 'auxsrc')


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def read(path):
    # Never enumerate a stick or follow a link into an unrelated directory.
    require(not any(part.casefold() == 'mfi' for part in path.parts),
            'Refusing a private identity directory')
    require(not any(p.is_symlink() for p in (path, *path.parents)),
            f'Refusing symlink in release input: {path}')
    require(path.is_file(), f'Missing release input: {path}')
    return path.read_bytes()


def check_elf(name, data):
    kind = 3 if name.endswith('.so') else 2
    require(len(data) >= 52 and data[:6] == b'\x7fELF\x01\x01'
            and struct.unpack_from('<HHI', data, 16) == (kind, 42, 1),
            f'{name}: expected a little-endian SH4 executable or library')


def menu_files(menu, ver):
    inst = read(menu)
    check_elf(menu.name, inst)
    for marker in (b'INST_STICK', b'CIC Carplay installer', b'by johnny chan', b'v' + ver + b'\0'):
        require(marker in inst, f'Wrong menu build: missing {marker!r}')
    require(b'Dial preview' not in inst, 'Preview menu detected')

    # Never use the standalone launcher from the CarPlay USB staging directory.
    base = ROOT / 'com/instmenu/installer'
    template = read(base / 'copie_scr.plain.sh')
    require(b'@VERSION@' in template, 'Missing launcher version placeholder')
    launcher = template.replace(b'@VERSION@', ver)
    lines = launcher.splitlines()
    require(b'USB=$1' in lines and b'INST_STICK=$USB' in lines and b'export INST_STICK' in lines
            and launcher.index(b'\nUSB=$1\n') < launcher.index(b'\nINST_STICK=$USB\n')
            < launcher.index(b'\nexport INST_STICK\n') < launcher.find(b'"$M" $HAVE $ONCIC'),
            'Menu launcher must export the mount path before starting the menu')
    cpl = read(ROOT / 'cpl/installer/copie_scr.plain.sh')
    uninstall = read(base / 'uninstall.plain.sh')
    require(b'USB=${INST_STICK:-$1}' in cpl and b'USB=$INST_STICK' in uninstall,
            'Child scripts do not use the launcher mount path')
    for script in (launcher, cpl, uninstall):
        require(script.startswith(b'#!/bin/ksh\n') and b'\r' not in script,
                'Expected a plain LF-terminated ksh script')
    encoded = transform(launcher)
    require(transform(encoded) == launcher, 'Launcher did not round-trip')
    return {'copie_scr.sh': encoded, 'INSTMENU/instmenu': inst,
            'INSTMENU/cpl.sh': cpl, 'INSTMENU/uninstall.sh': uninstall}


def payload(usb, menu):
    ver = version().encode('ascii')
    files = menu_files(menu, ver)
    files.update({name: read(ROOT / path) for name, path in NOTICES.items()})

    def take(name, expected=None):
        data = read(usb / name)
        if expected is not None:
            require(data == expected, f'Stale build or non-release settings: {name}')
        files[name] = data
        return data

    take('VERSION', ver + b'\n')
    take('CPL/install.sh', read(ROOT / 'cpl/installer/cpl_install.sh'))
    plugin = ROOT / 'cpl/src/plugin'
    take('CPL/CPPlugin.manifest', read(plugin / 'CPPlugin.manifest'))
    xml = take('CPL/CPPlugin.xml', read(plugin / 'CPPlugin.xml'))
    prop = b'<property id="26" value="2,0,8" />'
    require(xml.count(prop) == 1, 'Unexpected terminal layout')
    take('CPL/CPPlugin-split.xml', xml.replace(prop, prop.replace(b'2,0,8', b'0,0,8')))
    require(len(ET.fromstring(xml).findall(".//hmiState[@id='680']//radiobutton")) == 2,
            'Expected exactly two Picture choices')
    # Different builds can share a date. Verify the entire set against a
    # single compiler output instead of trusting the VERSION file alone.
    built = usb.parent / 'build-gcc13'
    if not built.is_dir():
        built = usb.parent / 'build'
    for name in PROGRAMS:
        check_elf(name, take('CPL/' + name, read(built / name)))
    lib = files['CPL/libcicplay.so']
    require(ver in lib and ver in files['CPL/CPPlugin.so'], 'Version mismatch in plugin pair')
    require(b'Performance Mode' in lib and b'HD Mode' in lib, 'Missing community picture modes')
    for image in DSP_IMAGES:
        path = 'CPL/h264blob' + ('' if image == '2356132' else '_' + image) + '.bin'
        blob = take(path)
        raw = blob[20:]
        address = 0x819f30e0 if image == '2356132' else 0x819f70e0
        require(len(raw) >= 0x24 and len(raw) % 4 == 0 and raw.startswith(b'AVCB')
                and struct.unpack_from('<I', raw, 4)[0] in BLOB_HDR_VERSIONS
                and struct.unpack_from('<I', raw, 0x1c)[0] == address + len(raw)
                and blob[:20] == struct.pack('<4sIIII', b'AAPB', 1, address, len(raw), fnv1a(raw)),
                f'Bad DSP image: {path}')
    for name in REALTEK_FW_FILES:
        take('CPL/fw/' + name, read(ROOT / 'com/wireless/realtek' / name))
    for name in SETTINGS:
        take('CPLSET/' + name, read(ROOT / 'cpl/stick/CPLSET' / name))
    for size in (104, 156, 256):
        icon = take(f'ICONS/icon_{size}.png')
        require(icon.startswith(b'\x89PNG\r\n\x1a\n') and icon[16:24] == struct.pack('>II', size, size)
                and icon.endswith(b'IEND\xaeB`\x82'), f'Unexpected icon: {size}')
    for name, data in files.items():
        check_public_data(name, data)
    return files


def check_public_data(name, data):
    # The linked mbed TLS parser and writer contain delimiters as C strings.
    # Allow each known empty literal once, in this library only. The writer's
    # suffix is LF then NUL. A PEM body does not match either suffix.
    if name == 'CPL/libcicplay.so':
        for kind in (b'', b'RSA ', b'EC ', b'ENCRYPTED '):
            header = b'\x00-----BEGIN ' + kind + b'PRIVATE KEY-----'
            data = data.replace(header + b'\x00', b'\x00', 1)
            if kind != b'ENCRYPTED ':
                data = data.replace(header + b'\n\x00', b'\x00', 1)
    require(b'/Users/' not in data and not re.search(
        rb'-----BEGIN (?:[A-Z0-9]+ )*PRIVATE KEY', data
    ), f'Unexpected local data in {name}')


def package(files, output):
    output.parent.mkdir(parents=True, exist_ok=True)
    require(not output.exists() and not output.is_symlink(), f'Output already exists: {output}')
    with NamedTemporaryFile(dir=output.parent, delete=False) as f:
        tmp = Path(f.name)
    try:
        with ZipFile(tmp, 'w') as z:
            for name, data in sorted(files.items()):
                entry = ZipInfo(name)  # constant timestamp, no host metadata
                entry.create_system = 3
                executable = name.endswith('.sh') or name == 'INSTMENU/instmenu' or name in (
                    'CPL/cicaalive', 'CPL/dspload', 'CPL/auxsrc')
                entry.external_attr = (0o100755 if executable else 0o100644) << 16
                z.writestr(entry, data, compress_type=ZIP_DEFLATED)
        with ZipFile(tmp) as z:
            require(z.namelist() == sorted(files), 'Missing, duplicate or unexpected ZIP entry')
            for name, data in files.items():
                require(z.read(name) == data, f'ZIP readback mismatch: {name}')
        tmp.chmod(0o644)
        os.link(tmp, output)  # atomic publication without replacing a concurrent build
    finally:
        tmp.unlink(missing_ok=True)
    print(hashlib.sha256(output.read_bytes()).hexdigest(), output.name)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('usb', 'menu', 'out'):
        parser.add_argument('--' + arg, type=Path, required=True)
    args = parser.parse_args()
    package(payload(args.usb, args.menu), args.out)
