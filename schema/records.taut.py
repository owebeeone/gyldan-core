"""Core logical records. Fixed choice/field IDs; no journal framing."""
from taut.ir.dsl import BIGINT, BOOL, BYTES, INT, Case, Enum, F, List, Msg, OneOf, Ref, schema
ValueKind = Enum('ValueKind', text=0, integer=1, real=2, bigint=3, boolean=4, null_value=5, reference=6)
KeyKind = Enum('KeyKind', none=0, boolean=1, integer=2, real=3, text=4)
RecordKind = Enum('RecordKind', root=0, child=1, close=2, begin=3, create=4, set=5, remove=6, set_store=7, merge=8)
SCHEMA = schema(ValueKind, KeyKind, RecordKind,
    Layer=Msg(handle=F(1,BYTES), change=F(2,BIGINT)),
    BigInteger=Msg(negative=F(1,BOOL), magnitude=F(2,BYTES)),
    ModelValue=Msg(kind=F(1,OneOf(ValueKind)), text=F(2,BYTES,Case(kind=ValueKind.text)),
        integer=F(3,INT,Case(kind=ValueKind.integer)), real=F(4,BYTES,Case(kind=ValueKind.real)),
        bigint=F(5,Ref('BigInteger'),Case(kind=ValueKind.bigint)),
        boolean=F(6,BOOL,Case(kind=ValueKind.boolean)), target=F(7,BYTES,Case(kind=ValueKind.reference),optional=True)),
    ModelKey=Msg(kind=F(1,OneOf(KeyKind)), boolean=F(2,BOOL,Case(kind=KeyKind.boolean)),
        integer=F(3,Ref('BigInteger'),Case(kind=KeyKind.integer)), real=F(4,BYTES,Case(kind=KeyKind.real)),
        text=F(5,BYTES,Case(kind=KeyKind.text))),
    Root=Msg(handle=F(1,BYTES), parents=F(2,List(BYTES)), name=F(3,BYTES)),
    Child=Msg(handle=F(1,BYTES), parents=F(2,List(BYTES)), mode=F(3,INT), version=F(4,List(Ref('Layer')))),
    Close=Msg(handle=F(1,BYTES)), Begin=Msg(handle=F(1,BYTES), version=F(2,List(Ref('Layer')))),
    Create=Msg(instance=F(1,BYTES), concept_id=F(2,BYTES)),
    Set=Msg(instance=F(1,BYTES), property=F(2,BYTES), key=F(3,Ref('ModelKey')), value=F(4,Ref('ModelValue'))),
    Remove=Msg(instance=F(1,BYTES), property=F(2,BYTES), key=F(3,Ref('ModelKey'))),
    SetStore=Msg(property=F(1,BYTES), key=F(2,Ref('ModelKey')), value=F(3,Ref('ModelValue'))),
    Merge=Msg(source=F(1,BYTES), destination=F(2,BYTES), source_version=F(3,List(Ref('Layer'))), destination_version=F(4,List(Ref('Layer')))),
    Record=Msg(kind=F(1,OneOf(RecordKind)), root=F(2,Ref('Root'),Case(kind=RecordKind.root)),
        child=F(3,Ref('Child'),Case(kind=RecordKind.child)), close=F(4,Ref('Close'),Case(kind=RecordKind.close)),
        begin=F(5,Ref('Begin'),Case(kind=RecordKind.begin)), create=F(6,Ref('Create'),Case(kind=RecordKind.create)),
        set=F(7,Ref('Set'),Case(kind=RecordKind.set)), remove=F(8,Ref('Remove'),Case(kind=RecordKind.remove)),
        set_store=F(9,Ref('SetStore'),Case(kind=RecordKind.set_store)), merge=F(10,Ref('Merge'),Case(kind=RecordKind.merge))),
    Decision=Msg(operation=F(1,BIGINT), effective=F(2,BOOL)),
    CommitBody=Msg(change=F(1,BIGINT,optional=True), after_change=F(2,BIGINT), decisions=F(3,List(Ref('Decision'))), creations=F(4,List(BYTES))),
)
