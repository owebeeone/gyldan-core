"""Generate the independent Core wire corpus with taut-proto 0.12.0."""
import argparse
import json
from pathlib import Path
from taut.ir.load import load_schema
from taut.wire.codec import encode
ROOT = Path(__file__).resolve().parents[1]

def corpus():
    schema = load_schema(ROOT/'schema/records.taut.py')
    uid = bytes(range(16))
    child = bytes(range(1,17))
    layer = dict(handle=uid, change=2**64-1)
    no_key = dict(kind='none')
    values = [dict(kind='text',text=b'hello\0\xff'), dict(kind='integer',integer=-2**63),
              dict(kind='real',real=bytes.fromhex('7ff8000000001234')),
              dict(kind='bigint',bigint=dict(negative=True,magnitude=b'\x01'+bytes(32))),
              dict(kind='boolean',boolean=True),dict(kind='null_value'),dict(kind='reference'),
              dict(kind='reference',target=uid)]
    cases = [('root',dict(kind='root',root=dict(handle=uid,parents=[],name=b'main'))),
             ('child',dict(kind='child',child=dict(handle=child,parents=[uid],mode=1,version=[layer]))),
             ('close',dict(kind='close',close=dict(handle=uid))),
             ('begin',dict(kind='begin',begin=dict(handle=uid,version=[layer]))),
             ('create',dict(kind='create',create=dict(instance=child,concept_id=uid))),
             ('remove',dict(kind='remove',remove=dict(instance=child,property=b'p',key=no_key))),
             ('set_store',dict(kind='set_store',set_store=dict(property=b's',key=no_key,value=values[0]))),
             ('merge',dict(kind='merge',merge=dict(source=child,destination=uid,
                   source_version=[dict(handle=child,change=1),layer],destination_version=[layer])))]
    for i, value in enumerate(values):
        cases.append((f'set_{i}',dict(kind='set',set=dict(instance=child,property=b'p',key=no_key,value=value))))
    keys = [dict(kind='boolean',boolean=False),dict(kind='integer',integer=dict(negative=False,magnitude=b'')),
            dict(kind='integer',integer=dict(negative=True,magnitude=b'\x01'+bytes(16))),
            dict(kind='real',real=bytes(8)),dict(kind='text',text=b'key\0\xff')]
    for i, key in enumerate(keys):
        cases.append((f'key_{i}',dict(kind='set',set=dict(instance=child,property=b'p',key=key,value=values[0]))))
    lines = [f'{name}\tRecord\t{encode(schema,"Record",value).hex()}' for name,value in cases]
    for name, value in [('numbered',dict(change=2**64-1,after_change=2**64-2,
         decisions=[dict(operation=1,effective=True),dict(operation=2,effective=False)],creations=[child])),
         ('lifecycle',dict(after_change=7,decisions=[],creations=[]))]:
        lines.append(f'{name}\tCommitBody\t{encode(schema,"CommitBody",value).hex()}')
    return '\n'.join(lines)+'\n'

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true')
    args=parser.parse_args()
    path=ROOT/'fixtures/records.v1.tsv'
    data=corpus()
    if args.check:
        assert path.read_text(encoding='utf-8')==data,'wire corpus stale'
    else:
        path.write_text(data,encoding='utf-8',newline='\n')
