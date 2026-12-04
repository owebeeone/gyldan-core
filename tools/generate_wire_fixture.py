"""Generate the independent Core wire corpus with taut-proto 0.12.0."""
import argparse
import json
from pathlib import Path
from taut.ir.load import load_schema
from taut.wire import cbor
from taut.wire.codec import encode
ROOT = Path(__file__).resolve().parents[1]

def encode_record(schema, value):
    wire = encode(schema, "Record", value)
    if value["kind"] == "merge":
        decoded = cbor.loads(wire)
        decoded[10].pop(5, None)
        return cbor.dumps(decoded)
    fields = {"set": (7, 4), "set_store": (9, 3)}.get(value["kind"])
    if fields is None:
        return wire
    outer, inner = fields
    decoded = cbor.loads(wire)
    # Preserve the old canonical shape independently of Taut's optional null.
    field = decoded[outer][inner].pop(8, None)
    assert field is None
    return cbor.dumps(decoded)

def corpus():
    schema = load_schema(ROOT/'schema/records.taut.py')
    uid = bytes(range(16))
    child = bytes(range(1,17))
    layer = dict(handle=uid, change=2**64-1)
    graph = dict(nodes=[dict(**layer, links=[])])
    no_key = dict(kind='none')
    values = [dict(kind='text',text=b'hello\0\xff'), dict(kind='integer',integer=-2**63),
              dict(kind='real',real=bytes.fromhex('7ff8000000001234')),
              dict(kind='bigint',bigint=dict(negative=True,magnitude=b'\x01'+bytes(32))),
              dict(kind='boolean',boolean=True),dict(kind='null_value'),dict(kind='reference'),
              dict(kind='reference',target=uid)]
    cases = [('root',dict(kind='root',root=dict(handle=uid,parents=[],name=b'main'))),
             ('child',dict(kind='child',child=dict(handle=child,links=[dict(parent=uid,mode=1,capture=graph)]))),
             ('close',dict(kind='close',close=dict(handle=uid))),
             ('begin',dict(kind='begin',begin=dict(handle=uid,version=graph))),
             ('create',dict(kind='create',create=dict(instance=child,concept_id=uid))),
             ('remove',dict(kind='remove',remove=dict(instance=child,property=b'p',key=no_key))),
             ('set_store',dict(kind='set_store',set_store=dict(property=b's',key=no_key,value=values[0]))),
             ('merge',dict(kind='merge',merge=dict(source=child,destination=uid,
                   source_version=dict(nodes=[*graph["nodes"],dict(handle=child,change=1,links=[dict(mode=1,target=0)])]),destination_version=graph)))]
    for i, value in enumerate(values):
        cases.append((f'set_{i}',dict(kind='set',set=dict(instance=child,property=b'p',key=no_key,value=value))))
    keys = [dict(kind='boolean',boolean=False),dict(kind='integer',integer=dict(negative=False,magnitude=b'')),
            dict(kind='integer',integer=dict(negative=True,magnitude=b'\x01'+bytes(16))),
            dict(kind='real',real=bytes(8)),dict(kind='text',text=b'key\0\xff')]
    recipe = bytes(range(32))
    for i, key in enumerate(keys):
        incarnation = dict(rank=i+1, origin=uid)
        authored = dict(placement=dict(rank=i+7, origin=child), repeat_recipe=recipe) if i == 4 else {}
        cases.append((f'key_{i}',dict(kind='set',set=dict(instance=child,property=b'p',key=key,value=values[0],
                                                        incarnation=incarnation, **authored))))
    lines = [f'{name}\tRecord\t{encode_record(schema, value).hex()}' for name,value in cases]
    for name, value in [('numbered',dict(change=2**64-1,after_change=2**64-2,
         decisions=[dict(operation=1,effective=True),dict(operation=2,effective=False)],
         creations=[child],map_activations=[])),
         ('lifecycle',dict(after_change=7,decisions=[],creations=[],map_activations=[]))]:
        lines.append(f'{name}\tCommitBody\t{encode(schema,"CommitBody",value).hex()}')

    owner = dict(handle=uid, change=2)
    before = dict(handle=uid, change=1)
    activation = dict(
        owner=owner, scope=uid, before=dict(nodes=[dict(**before,links=[])]), instance=child, concept_id=uid, definition=child,
        property=b'p', binding_sources=[
            dict(instance=uid, property=b'properties', key=dict(kind='text', text=b'p'), supplied_by=before),
            dict(instance=child, property=b'shape', key=no_key, supplied_by=owner),
        ],
        entries=[
            dict(key=keys[0], incarnation=dict(rank=1, origin=uid), placement=dict(rank=3, origin=uid)),
            dict(key=keys[1], incarnation=dict(rank=2, origin=uid), placement=dict(rank=4, origin=uid),
                 repeat_recipe=recipe),
        ],
    )
    body = dict(change=2, after_change=1, decisions=[dict(operation=1, effective=True)],
                creations=[], map_activations=[activation])
    wire = cbor.loads(encode(schema, "CommitBody", body))
    first, second = wire[5][0][9]
    assert first.get(4) is None and second[4] == recipe
    # The Core application specifies omission for an absent activation recipe.
    # Taut's optional encoding may provide an explicit null instead.
    first.pop(4, None)
    valid = cbor.dumps(wire)
    lines.append(f'activation\tCommitBody\t{valid.hex()}')

    for name, malformed in (('null', None), ('wrong_kind', 7), ('wrong_size', bytes(31))):
        first[4] = malformed
        lines.append(f'activation_recipe_{name}\tDamagedCommitBody\t{cbor.dumps(wire).hex()}')
    first.pop(4)

    repeated = cbor.dumps(second)
    assert repeated[0] == 0xa4 and valid.count(repeated) == 1
    duplicate = bytes([0xa5]) + repeated[1:] + cbor.dumps(4) + cbor.dumps(recipe)
    lines.append(f'activation_recipe_duplicate\tDamagedCommitBody\t{valid.replace(repeated, duplicate).hex()}')
    return '\n'.join(lines)+'\n'

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true')
    args=parser.parse_args()
    path=ROOT/'fixtures/records.v4.tsv'
    data=corpus()
    if args.check:
        assert path.read_text(encoding='utf-8')==data,'wire corpus stale'
    else:
        path.write_text(data,encoding='utf-8',newline='\n')
