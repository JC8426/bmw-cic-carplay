"""Exercise the release launcher's mount-path handoff in a disposable directory.

No QNX binary runs. Compile the actual menu path parser for the host and stop
the shell at the first menu launch. Installation and vehicle access are excluded.
"""
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "cpl/tools"), str(ROOT / "aa/tools")]
from build import version  # noqa: E402
from encdec_sh import transform  # noqa: E402


def test_launcher(archive):
    with ZipFile(archive) as package:
        ver = version()
        if package.read('VERSION') != (ver + '\n').encode('ascii'):
            raise ValueError('Unexpected installer version')
        launcher = transform(package.read('copie_scr.sh')).decode()
        inst = package.read('INSTMENU/instmenu')
        if b'INST_STICK' not in inst or b'Dial preview' in inst:
            raise ValueError('Expected the community menu')
        plugin = package.read('CPL/libcicplay.so')
        for label in [b'HD Mode', b'Performance Mode']:
            if label not in plugin:
                raise ValueError('Missing Picture label')
        for label in [b'Auto 30/60', b'Map fit', b'Quality 30', b'Auto08', b'Auto07', b'Split 768x480']:
            if label in plugin:
                raise ValueError('Unexpected developer option')
    src = ROOT / 'com/instmenu'
    expected = (src / 'installer/copie_scr.plain.sh').read_text().replace('@VERSION@', ver)
    if launcher != expected:
        raise ValueError('Launcher differs from this source revision')
    # Stop before log collection. Redirect system paths to a sandbox.
    start, end = expected.index('USB=$1'), expected.index('MP=$!')
    prefix = expected[start:end].replace('/tmp/', '"$TMPDIR"/').replace('/mnt/', '"$TMPDIR"/mnt/')
    code = (src / 'src/instmenu.c').read_text()
    parser = code[code.index('static char g_usb['):code.index('/* A flag two threads')]
    program = '''#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
''' + parser + '''
int main(int argc, char **argv) {
    if (stick_paths() != 0 || !stick_look()) return 2;
    if (argc != 2 || strcmp(argv[1], "cpl")) return 3;
    FILE *f = fopen(g_logf, "w");
    if (!f) return 4;
    fprintf(f, "%s", g_usb);
    return fclose(f) != 0;
}
'''
    with tempfile.TemporaryDirectory(prefix="cic-", dir="/tmp") as base:
        tmp = Path(base)
        cfile = tmp / 'check.c'
        cfile.write_text(program)
        binary = tmp / 'probe'
        subprocess.run([os.environ.get("CC", "cc"), str(cfile), "-o", binary], check=True)
        env = dict(PATH='/bin:/usr/bin', TMPDIR=base)
        if subprocess.run([binary, 'cpl'], env=env).returncode != 2:
            raise ValueError('Missing mount path must be rejected')
        for name in ['usb0', 'umass drive']:
            drive = tmp / name
            (drive / 'CPL').mkdir(parents=True)
            menu = drive / 'INSTMENU'
            menu.mkdir()
            (menu / 'cpl.sh').touch()
            shutil.copyfile(binary, menu / 'instmenu')
            shell = shutil.which('ksh') or '/bin/sh'
            subprocess.run([shell, '-c', prefix+'wait $!\n', 'launch', str(drive)],
                           cwd=tmp, env=env, check=True, timeout=10)
            if (drive / 'INSTMENU.TXT').read_text() != str(drive):
                raise ValueError('The menu received a different drive')
    print('Launcher passed both simulated mount paths. Missing path rejected.')


if __name__ == '__main__':
    test_launcher(sys.argv[1] if len(sys.argv) > 1 else ROOT / 'downloads/CIC-Carplay-installer.zip')
