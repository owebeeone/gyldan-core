"""Reproducible independent numeric ordering oracle; uses only Python stdlib."""
import argparse
import math
from pathlib import Path
import struct

def fixture():
    values = []
    for n in [-2**63, -2**53-1, -1, 0, 1, 5, 2**53-1, 2**53, 2**53+1, 2**63-1]:
        values.append(('i', str(n), n))
    for n in [-10**200, -2**200, -2**63-1, -2**63, -2**53-1, -1, 0, 1, 5,
              2**53-1, 2**53, 2**53+1, 2**63-1, 2**63, 2**200, 10**200]:
        values.append(('b', str(n), n))
    for n in [-math.inf, -float(2**200), -float(2**63), math.nextafter(-float(2**63), 0),
              -float(2**53), -5.5, -1., -.5, -5e-324, -0., 0., 5e-324, .5, 1., 5., 5.5,
              float(2**53), math.nextafter(float(2**53), math.inf), float(2**63),
              math.nextafter(float(2**63), 0), float(2**200), math.inf]:
        values.append(('r', struct.pack('>d', n).hex(), n))
    assert len(values) == 48
    return ''.join(f'{ak}\t{at}\t{bk}\t{bt}\t{(a>b)-(a<b)}\n'
                   for ak, at, a in values for bk, bt, b in values)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    path = Path(__file__).with_name('data') / 'numeric_relations.tsv'
    expected = fixture()
    if args.check:
        if path.read_text(encoding='utf-8') != expected:
            raise SystemExit('Numeric golden fixture is stale')
    else:
        path.parent.mkdir(exist_ok=True)
        path.write_text(expected, encoding='utf-8', newline='\n')
