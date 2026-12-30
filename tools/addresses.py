"""Copies the addresses the game needs out of the picture banks, and checks
that all of them agree on them.

    python3 tools/addresses.py build/gen/picture_addresses.inc
"""
import re
import sys

NAMES = ['Picture', 'Digits', 'Pics', 'PicColours', 'Runner', 'RunnerColour', 'Turn0']
found = []
for n in ('01', '02', '03', '11', '12', '13'):
    text = open(f'build/picture{n}.sym').read()
    found.append({m[1]: m[2] for m in re.finditer(r'^(\w+)\s+([0-9a-f]{4})\b', text, re.M) if m[1] in NAMES})
assert all(f == found[0] for f in found), found
assert len(found[0]) == len(NAMES), found[0]
open(sys.argv[1], 'w').write(''.join(f'{k} = ${v}\n' for k, v in found[0].items()))
