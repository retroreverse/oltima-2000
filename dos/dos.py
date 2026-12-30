"""Headless DOSBox Staging runner (Borland C++ 3.1: BCC 3.1, TLINK 5.1, IMPLIB 1.0).

    dos.py <workdir> <batch-file-in-workdir> [timeout-seconds]

Mounts  B: Borland C++ 3.1   P: Phar Lap RUN286   S: Worldgroup 2 SDK src
        C: workdir (current directory)
"""
import os, subprocess, sys
from pathlib import Path

DEDOS = Path(os.environ.get('DEDOS', '/home/retroreverse/agent/dedos'))
MOUNTS = {
    'b': DEDOS / 'research/mbbs-62-td/toolchain/BC31',
    'p': DEDOS / 'research/mbbs-62-td/toolchain/RUN286',
    's': DEDOS / 'research/wg200-patches/work/base200/src',
}
CONF = ('[sdl]\noutput=surface\n[dosbox]\nmemsize=32\n'
        '[cpu]\ncore=normal\ncpu_cycles=max\n[mixer]\nnosound=true\n')


def run(work, batch, timeout=600):
    work = Path(work).resolve()
    conf = work / 'dosbox.conf'
    conf.write_text(CONF)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    env.pop('DISPLAY', None); env.pop('WAYLAND_DISPLAY', None)
    for kind in ('CONFIG', 'STATE', 'CACHE', 'DATA'):
        q = work / 'xdg' / kind.lower()
        q.mkdir(parents=True, exist_ok=True)
        env['XDG_' + kind + '_HOME'] = str(q)
    args = ['timeout', str(timeout), 'dosbox-staging', '-conf', str(conf), '-noprimaryconf']
    for drive, path in MOUNTS.items():
        args += ['-c', f'mount {drive} {path}']
    args += ['-c', f'mount c {work}', '-c', 'c:', '-c', batch, '-c', 'exit']
    with (work / 'dosbox.log').open('w') as f:
        return subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode


if __name__ == '__main__':
    sys.exit(run(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 600))
