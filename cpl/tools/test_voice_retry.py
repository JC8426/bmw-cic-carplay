#!/usr/bin/env python3
"""Host test of the production CIC voice state machine. No SDK or hardware needed."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


HERE = Path(__file__).resolve().parent
SRC = HERE.parent / 'src'


def section(path, start, stop):
    """Keep source locations and fail if an upstream edit moves a boundary."""
    source = (SRC / path).read_text(encoding='utf-8')
    begin = source.index(start)
    end = source.index(stop, begin)
    line = source.count('\n', 0, begin) + 1
    return f'#line {line} "{path}"\n{source[begin:end]}\n'


def main():
    hmi = 'plugin/cpl_hmi.cpp'
    audio = 'cic/voice_qnx.c'
    # Keep only production decisions. Mock the QNX and BMW calls in the harness.
    state = section(hmi, 'enum { V_IDLE =', 'static int voice_lib()')
    state += section(hmi, 'static int voice_in_flight() {', '\n')
    car = section(hmi, '    int session() { return voice_session(); }', '    int read(SvsSnap& s) {')
    control = section(hmi, 'static int svs_needs_tick() {', '/* 0x80 is ours per')
    decisions = section(hmi, 'static void voice_granted() {', 'static int voice_blocks_begin() {')
    timing = section(hmi, 'static int voice_ptt_wanted(long now) {',
                     '/* ======================= prompts:')
    mic = section(audio, 'int voice_busy(void)', 'void voice_nav_connection(')
    demand = section('cic/cicplay.c', 'int cicplay_voice_wanted(void) {', '\n\n')
    queue = section(audio, 'struct survey {', 'static void reap(')
    with tempfile.TemporaryDirectory() as d:
        tmp = Path(d)
        (tmp / 'state.inc').write_text(state)
        (tmp / 'car.inc').write_text(car)
        (tmp / 'voice.inc').write_text(control + decisions + timing)
        (tmp / 'audio.inc').write_text(mic + demand + queue)
        exe = tmp / 'voice'
        subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++98', '-O1',
                        *shlex.split(os.environ.get('CXXFLAGS', '')), '-UNDEBUG',
                        '-I', str(tmp), '-I', str(SRC / 'cic'),
                        str(HERE / 'test_voice_retry.cpp'), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    main()
