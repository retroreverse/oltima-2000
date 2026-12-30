"""Diagnostic: side-by-side disassembly of one function, target and candidate."""
import difflib, re, subprocess, sys
from pathlib import Path
from config import HERE, OUTPUT, TARGET
from make_sources import FUNCTIONS, UNIT_START
pub = {}
for line in (HERE / (Path(OUTPUT).stem + '.MAP')).read_text(errors='replace').splitlines():
    m = re.match(r'\s*0001:([0-9A-F]{8})\s+(?:Idle\s+)?(\S+)', line)
    if m:
        pub[m.group(2)] = 0x401000 + int(m.group(1), 16)
def dis(path, a, b):
    t = subprocess.run(['objdump', '-d', '-Mintel', '--no-show-raw-insn', '--start-address=%d' % a,
                        '--stop-address=%d' % b, str(path)], capture_output=True, text=True).stdout
    return [re.sub(r'\s+', ' ', l.split('\t', 1)[1].split('<')[0].strip()) for l in t.splitlines() if '\t' in l]
i = next(i for i, f in enumerate(FUNCTIONS) if f[1] == sys.argv[1])
va = FUNCTIONS[i][0]; end = FUNCTIONS[i + 1][0]
got = pub['_' + sys.argv[1]]; gend = pub['_' + FUNCTIONS[i + 1][1]]
norm = lambda l: [re.sub(r'(call|j\w+) 0x\w+', r'\1 X', x) for x in l]
print('\n'.join(difflib.unified_diff(norm(dis(TARGET, va, end)), norm(dis(HERE / OUTPUT, got, gend)), 'target', 'built', lineterm='', n=int(sys.argv[2]) if len(sys.argv) > 2 else 4)))
