# gyldan-core design

Status: 16 November 2026. First-build design, not an implemented API.
[Requirements](REQUIREMENTS.md) are authoritative. New API names, wire tags and
semantic choices explicitly called proposals below remain design proposals;
they are not changes to requirements. See the workspace
[brief](../../dev-docs/DESIGN_BRIEF.md) and
[contract record](../../dev-docs/DEPENDENCY_CONTRACTS.md).

The query contracts implement Python requirements PY-27 and
PY-37 through PY-41: explicit condition trees, eager builder validation and
iteration-start views including a transaction's flushed object edits.

## Responsibility and implementation boundary

This repository defines the C++ database model, its abstract caller interface,
the logical records that reproduce it, and tests that all implementations must
pass. Its production dependencies are **gyldan-base** for UUIDs, bytes, typed
quantities, byte-order operations and `Damaged`, and **gyldan-bigint** for
arbitrary signed integers. It has no store, engine, filesystem, journal framing,
Python, YIDL or platform dependency.

An implementation agent may add headers, unit tests, conformance headers,
fixtures and local build/package metadata in this repository. Changing another
repository or an external package requires separate coordination. This design
task itself changes documentation only.

Core owns meaning and serialization. Engine owns executing that meaning;
memory/shared own assembling concrete databases. Python owns conversion to the
Python contract and generated object behavior. Test-only dependencies are
gyldan-testing and GoogleTest; neither becomes part of the runtime interface.

## Modules and public form

Use small header-only components under `include/gyldan/core/`, with a public
umbrella header containing includes rather than implementation:

| Header group | Contents and boundary |
| --- | --- |
| `identities.h`, `numbers.h` | Unit/transaction identities, change numbers, typed positions, read-version tokens; no stored pointer forms. |
| `value.h`, `key.h` | Owning logical variants, normalization, equality, ordering and checked extraction. |
| `definition.h`, `builtins.h` | Property-definition values and the finite bootstrap manifest. |
| `condition.h` | Immutable query expression values and exact comparison helpers. |
| `errors.h` | Named error categories/reasons, distinct from byte damage. |
| `handle.h`, `storage.h`, `cursor.h` | Public values and abstract implementation boundaries. |
| `record.h`, `record_codec.h` | Logical record variants and bounded hand-written encoding/decoding. |
| `conformance/` | Reusable model tests parameterized by a factory/world. |

The settled handle-as-value choice supersedes the requirements' illustrative
owning-pointer returns. A `Handle` value shares a lifetime-managed abstract
implementation; copying it shares transaction and close state. `fixed()` and
`at()` create new read-only view values, rather than changing the original.
The virtual implementation boundary is declared in headers; collaborators of
generic codec/test helpers are template parameters. No concrete database is
linked here and no `.cpp` is required to use core's definitions.

Every public integer quantity has meaning: `ChangeNumber`, `ListPosition`,
`OperationNumber`, `ModelFormatVersion`, and counts/lengths from base. Model
integer data uses a named `IntegerValue` wrapper. The requirements' raw
`int64_t` arguments are proposed spelling, not an exception to the stated
no-bare-integer rule. Conversions from a host integer occur at a named numeric
codec boundary (not through an implicit conversion), including the Python
binding. Widths used in tests can be reduced through traits; wire widths remain
fixed and overflow is refused before state changes.

## Values, keys and definitions

### Logical representation

`Value` is an owning discriminated union of text, signed 64-bit integer,
binary64 real, `BigInt`, boolean, explicit null, and reference. A reference
contains an optional UUID: null-reference, explicit null and reference-to-nil
UUID are structurally different. Schema validation can reject a reference
whose target does not exist; the codec still represents its exact value.
`UNKNOWN` is a declaration accepting any concrete value, never a stored value
variant. `PropertyType::number` admits integer and real; bigint has its own
declaration and value arm. Text is well-formed UTF-8 with no normalization;
embedded NUL is valid and length-delimited.

Value identity compares variant then payload. Thus integer 1, real 1.0 and
bigint 1 remain different values, and rewriting one as another is a change.
**Proposed float-value rule:** preserve signed zero, canonicalize every NaN to
one quiet-NaN payload at construction, and compare canonical payload bits for
identity. This gives reflexive value equality/hash and deterministic no-op
tests, while retaining ordinary infinities. Query numeric comparison, below,
is a separate operation. Core and Python must share these fixtures.

`Key` is a tagged value: no key, position, arbitrary integer, text, boolean or
real. All integer keys use one logical signed magnitude, regardless of width;
an optimized small representation cannot change equality, hashing or bytes.
Position 1, integer 1, boolean true, real 1.0 and text "1" are five distinct
keys. A real key rejects NaN and canonicalizes both zeros to positive zero.
Infinities are accepted and ordered. The proposed inter-kind order follows
the declared core Key arm order; within a kind use numeric order, UTF-8 byte
order, or false before true. Engine may use a different physical type-tag order
provided it preserves required within-kind scans and exposes this core order
where an API promises it.

Public `Key` is unrelated to the ordered encoder's primitive kind enumeration.
Engine owns the adaptation to that dependency-free encoder, including reversing
bigint's least-significant-first magnitude export for a most-significant-first
input. To encode a complete model value, engine uses a semantic variant tag
and payload tuple. A reference has an explicit presence subtag; a null reference
must not collapse into explicit null or nil UUID. Core's record codec never
stores those derived ordered-key bytes.

### Definitions and bootstrap

`PropertyDefinition` is an owning logical value: definition UUID, attachment
name, property type, required flag, optional default and optional target
concept. The reference target field has meaning only for reference types.
`own_property_definitions` returns local attachments; `all_property_definitions`
resolves inherited attachments in one read view. **Proposed inheritance rule:**
reaching the same definition UUID through several paths yields it once; two
different definition UUIDs under one name are a conflict, even if an own
attachment tries to replace an inherited one. Cycles in concept ancestry are
refused. Changing a definition attachment or parent link checks descendants
that could acquire a name conflict. The engine implements these checks.

Core owns a finite versioned bootstrap manifest: the `concept` and `property`
concepts, their fixed UUIDs, and definitions for `name`, `properties`,
`property_type`, `required`, `default`, `extends` and `target_concept`.
`properties` maps property-name keys to definition references; `extends` names
parent concepts. The attachment name must agree with the definition's `name`.
The model has no special create-concept opcode: bootstrap and ordinary concepts
are created by the same logical create/set operations. Bootstrap application
has a narrowly scoped validation mode for the mutually referring initial
concepts, then validates the complete graph before it becomes visible.

The fixed UUID byte table and complete manifest are a core-owned implementation
fixture to freeze before engine/Python fixtures are generated. The manifest provides
named lookup by builtin symbol. Python's reserved `__concept__` and
`__property__` identifiers map exactly to these two UUIDs; ordinary text UUIDs
round-trip canonically. No other arbitrary text ID is accepted as a UUID.

Generator-specific metadata (`python_name`, `shape`, `element_type`,
`value_type`) belongs to the Python facade's ordinary schema extension, not
core's evaluator. Python and core-py must coordinate installation of that
extension before generation of builtin wrapper classes; no generator dependency
is introduced here. The manifest/version boundary leaves this extension
explicit rather than relying on unrecorded Python setup.

## Handles, views and transaction state

### Read identity and consistent pinning

Each independently written handle is a unit with a stable UUID and its own
increasing change sequence. A change number is meaningful only with its unit;
numbers from different units are never compared to invent a global history.
Root names are lookup aliases, not unit identity. The proposed common factory
contract creates a root named `main` with the database; an optional explicit
root-name argument belongs to the factory, with spelling still provisional.
`Storage::get_handle(name)` only looks up an existing root and raises a named
unknown-root error when absent, including on read-only storage. It performs no
hidden creation or journal write. A new create-root API is not a prerequisite
of the first build. The first no-change origin
has a named representation, separate from incrementable committed numbers.

The scalar `version()` reports the handle unit's local change. It cannot
identify a complete overlay view: a parent can advance while that scalar is
unchanged. **Proposed addition:** an immutable opaque `ReadVersion` records the
ordered `(unit UUID, local change)` chain and pinning mode of a read. It contains
no segment or generation type. The Python boundary exposes an equivalent
immutable token for definition/cache identity, while its existing integer
`get_version()` remains local.

`fixed()` is one operation capturing the complete current view. A backend may
implement it with an optimistic double collect: acquire immutable publication
identities down the child's ancestry; COW links retain their recorded parent
view, overlay links sample the current parent; collect the mutable identities
again; accept only if identities and ancestry agree. Publication identities
must be monotone/non-ABA, and descriptor lifetimes must remain valid throughout.
Unchanged double collects identify a common instant between them; mixed
parent/child samples never escape. Retry if anything changed or return the
named replaced/closed-storage error when that applies. This introduces no
reader lock or shared reader registration. It is not a wait-free guarantee
under endlessly changing publishers.

`at(n)` reconstructs the view recorded with this unit's committed change `n`,
including its ancestor vector. A live `fixed()` may therefore have a newer
overlay ancestor at the same local `n` than `at(n)`. The complete token makes
the distinction observable. Past/future numbers are checked in the target
unit; an unavailable change is a named error, never a silently clamped value.
Inside an open transaction the read view is the complete pinned start view
plus that transaction's own writes and creations. Parent commits cannot change
the transaction's meaning halfway through. `fixed()` captures committed state;
it does not expose an open transaction's mutable state to another caller.

Every ordinary live read captures one view at entry. Multi-part reads such as
`reading`, inherited definitions and a query reuse that view. `InstanceCursor`
owns its read-view lifetime and yields each UUID once in creation order. A
cursor opened inside a transaction captures an immutable copy of the current
pending logical overlay, including schema and creations, over the transaction's
pinned base view. Later transaction mutations, commit or rollback cannot alter
that run. **Proposed cursor addition:** `result_view()` returns the same read-only
handle used for result-instance reads, so the Python wrapper never binds a
yielded object to a moving live handle. This snapshot does not keep a writer
transaction open and cannot itself commit. It retains its copied overlay and
base-view lifetime until released; closing the owning storage session still
invalidates it by the session contract. Its opaque token includes transaction
UUID and revision and is not durable/reopenable after that session ends. This
query snapshot differs from `fixed()`, which captures committed state only.

### Writers and lifecycle

Interpret CORE-10's database-wide lock wording according to ENG-42 and
SHR-60..SHR-64: one writer per target unit, with independent units writable
concurrently. A client session may prohibit nested transactions without taking
a database-wide lock. Copies of the same handle share the same session's open
transaction; a separate fixed view has none. Lock implementation stays outside
core. A refusal is immediate `WriterBusy` with a reason identifying contention.

The observable states are readable/live, transaction-open, readable/closed,
fixed/read-only and write-poisoned. Begin requires writable live state. Commit
ends a transaction and returns its unit change; a no-op commit returns its
starting local change and publishes nothing. Rollback discards all visible
effects and ends the transaction. A failed mutation has no partial model
effect, so the transaction remains usable unless the backend identifies a
fatal/unknown outcome. An exception from an invalid call does not pretend a
transaction was committed or rolled back.

Creating a child, closing a unit and merging require no active caller
transaction and each run as their own atomic administrative transaction;
nesting them inside an ordinary transaction is refused by name. Closing an
already closed unit is an idempotent no-op. Closing a unit is a persistent model event: writes through all values naming
that closed unit are refused while valid historical reads remain available.
Closing a Python storage/session is different: its wrapper invalidates all
handles of that session (PY-9) and may release the underlying storage. It does
not journal a close-unit record. Handles own their implementation lifetime;
destroying the final handle/session releases resources through the concrete
backend. Core does not own file descriptors or a reopen mechanism.

After `CommitOutcomeUnknown`, the whole client storage session is write-poisoned
until reopened (CORE-13). Existing pinned reads remain valid unless the backend
separately reports replacement. No rollback or subsequent successful operation
may turn an unknown outcome into a claimed failure. Concrete implementations
settle the result by recovery; core has no retry-by-transaction-ID promise in
the first-build public interface.

## Reads, queries, history and merge

Raw `try_get` returns an optional stored value. Missing slots return absence
without exception; explicit null and null-reference are present values.
An unknown instance remains `KeyError(unknown_instance)`. A raw read does not
need a current definition: stored data remains inspectable after a definition
is detached. `get` differs only by raising for an absent slot. `reading` returns
raw optional value, required and optional default from one state; if the needed
definition does not exist it raises a named definition error. The Python object
layer applies defaults/required policy, so native and reference stores agree
without silently materializing defaults. Writes validate current definitions.

**Proposed batch seam:** `entries(instance, property)` returns owning
`KeyValueEntry` values for every live keyed slot in core Key order, all from
one captured view. It excludes the single-valued no-key slot. Missing entries
give an empty vector; invalid instance remains an error. This supports a list
or map attribute's one-read requirement (PY-24) without `keys()` followed by
one store call per entry. Core-py mirrors this operation; the Python layer
assembles its generated container from the returned values. Reference-valued
attributes use the richer compound read below so resolving the actual target
class does not introduce additional store calls. A record codec or store
implementation is not exposed by either seam.

### Compound property reads

**Proposed public operation:**
`read_property_contents(instance, property, selection, known_schemas)` returns
one owning `PropertyContents` from one captured read view. Selection is a
named single-value, one-key or all-keyed-entries case; ordered keyed results
exclude the single-valued no-key slot. This is a model operation implemented
by engine and mirrored by core-py, not a hidden evaluator in the native binding.

The envelope contains the complete view token and a read-only result handle,
the selected raw optional Value or ordered KeyValueEntry sequence, required and
optional default metadata, a map from each present reference/default target
UUID to its actual concept UUID, and a `SchemaGraph` for those target concepts.
Explicit null and null-reference have no target descriptor. An inaccessible
target is a named reference-target error; it is not silently made null.
The default remains metadata: returning it does not materialize a stored value.
The result handle includes any captured transaction overlay by the same rule
as a query result view.

`SchemaGraph` contains identity-keyed logical concept/definition descriptors,
their inheritance and property attachments, and ordinary typed metadata slots
on those schema instances. It follows ancestry and schema/type references
needed to describe the returned target concepts; it never traverses target
instances' arbitrary property graphs. Identity references represent cycles,
so each concept/definition appears once and consumers can bind recursive
classes in two phases. Descriptors contain data, no generated source,
generator names, executable expressions or language callbacks. This supplies
enough same-view metadata to prepare the actual target subclass without a
second `concept_of`, definition or property read.

Each descriptor carries an opaque `SchemaStamp` identifying its complete
definition, including affected inherited metadata. `known_schemas` supplies
stamps for descriptors the caller already holds, associated with the views in
which they were obtained. The provider validates those stamps against the
captured view using schema revision/identity metadata and omits unchanged
descriptors. It returns changed/missing nodes and all graph edges needed to
join them to verified cached nodes. Thus an attribute read does not reread
unchanged definitions (PY-23); the first reference to a new target class
returns its needed schema closure once. With an empty cache the envelope is
self-contained. Maintaining schema revision metadata is engine's derived
state responsibility; it is not new journal data or core-py store logic.

The basic raw `try_get`, `reading` and `entries` calls remain useful for
callers that do not need resolved reference classes. The object facade uses
this compound operation whenever its getter would otherwise need several
calls. PY-24's one-call path applies to scalar, reference, list and map
attributes; a separate default fallback may use the permitted second call.

### Atomic compound mutations

**Proposed public operations:**
`create_instance_with_values(concept, name, ordered_assignments)`,
`define_property(concept, definition_spec)` and
`attach_property(concept, definition)` execute within the caller's existing
transaction. An assignment contains property name, tagged key and typed value.
`definition_spec` contains the model's name/type/required/default/target fields
and optional ordinary metadata assignments; it contains no generator vocabulary.
The first two operations return the created UUID; attach returns a named
attached/already-attached result. None commits the transaction.

Each operation opens a private staging savepoint, assembles and validates the
prospective complete instance/definition graph, and merges its delta into the
caller's pending state only on success. Define-property creates the property
instance and its concept attachment together; attach validates the attachment
name and inheritance conflicts. Validation considers the final combination of
type/default/metadata, rather than exposing transient per-field combinations.
Allocation, validation or ID-source failure leaves all prior staged writes,
records and caller-visible IDs unchanged and the transaction usable. The
engine may consume an external UUID-source draw that cannot be rolled back;
an unpublished reservation is discarded and no UUID is returned on failure.
Do validation possible without a new identity before drawing it. This promises
model atomicity, not restoration of an external entropy stream.

Internally these operations produce ordinary create/set records in explicit
order, using the same validation/application path as scalar operations. They
introduce no record kind and no new schema mechanism. `ConceptBuilder.build`,
`define_property` and `use_property` therefore cross the native interface once
each (PY-3), rather than looping over an unbounded number of Python-to-native
scalar calls. Provider implementation still performs work proportional to the
supplied assignments. Successful-build reuse is refused by the builder, while
a failed build can be corrected and retried.

Queries evaluate one immutable condition tree over one view. The candidate
sequence includes instances of descendant concepts and pending creations,
deduplicated by UUID in creation order. `single_value`, `entry(key)` and
`any_entry` distinguish the slot set; `any_entry` succeeds if any live keyed
entry satisfies its test. Empty `all_of` is true; empty `any_of` is false;
negation complements the complete child result. An absent value fails exists,
equals, membership and range; explicit null exists. Queries use stored values,
not implicit defaults. First-build implementation is a scan; indexes are
deferred without changing this meaning.

The revised Python query builder lowers to this existing algebra, without a
Python predicate callback or object-layer filtering:

| Python construction | Core condition tree |
| --- | --- |
| `term == value`, `term.is_in(values)` | equals, one_of on the term's Look |
| `term != value` | negation of equals; by this proposed rule an absent slot matches inequality |
| `<`, `<=`, `>`, `>=`, `between` | in_range with the corresponding exclusive/inclusive bounds; `between` includes both endpoints |
| `exists()`, `missing()` | exists and its negation |
| `contains(value)` | any_entry + equals |
| `has_key(key)` | entry(key) + exists |
| `term[key]` | replace Look with entry(key) for the following test |
| `&`, `|`, `~` | all_of, any_of, negation |

A reference range is invalid. Python validates property names, operand types,
reference ranges, generated-class identity and view provenance while building
the tree, using the class's captured schema metadata and no store reads
(PY-38). Core's immutable condition constructors validate structural shape;
engine additionally checks schema-dependent validity when executing a tree
received directly through C++ or decoded from another caller. Neither layer
silently widens an invalid type. These checks serve different callers and do
not authorize delaying Python builder errors until iteration.

A Python Query is reusable and starts a new run on each iteration or `first()`.
Only at run start does it call core `find`; a condition-free query calls
`instances_of`, with the same result-view rule. Inside a transaction the object
layer first flushes its pending object edits through ordinary mutation calls,
then starts the store query (PY-40). A failed flush starts no query. The core
cursor captures the now-current transaction revision, so conditions, result
membership and subsequently read result attributes all see the same state.
`first()` consumes at most the first result but uses exactly this path.

**Proposed comparison semantics:** numeric query comparisons may compare int,
bigint and finite real mathematically, without converting a large integer to
double. Decompose a real into sign, integer significand and power-of-two scale
and compare exactly; numeric 5 matches real 5.0 but adjacent integers beyond
binary64 precision stay distinct. Boolean is not numeric. NaN is unequal to
every query operand and outside ordered ranges. Cross-family ordered ranges
are invalid; membership/equality use logical family rules. This differs
deliberately from Value identity and is fixed by shared conformance vectors.

History results are unit-local changes through the selected handle's recorded
views; they are not sorted by bare counters from independent units. The
implementation records parent read versions with each local change, so
`at`, last-change, previous-change and property histories reproduce the same
view after replay. **Proposed revision of the illustrative history signatures:**
`HistoryPosition { unit UUID, ChangeNumber change }` is the canonical identity
of an event. Last-change and previous-change return an optional position;
property history returns `HistoryEntry { position, ReadVersion view }` values.
The view records the event's originating unit and ancestor cut; reopening it
produces that event view, not a fabricated child-local version. Last-change
prefers the nearest unit's most recent visible touch and falls back to its
ancestors when that unit has none. Listing uses ancestor-first order, then
ascending local change within each unit, deduplicating equal positions. This
is deterministic ancestry order, not global chronological order. A history
iterator can traverse the reverse of this order. A proposed view-taking
operation (`at_view` spelling provisional) reopens a complete token; it verifies
storage identity and reachability rather than accepting a forged foreign view.
Scalar `at(ChangeNumber)` remains explicitly limited to the target unit.

A merge is one parent transaction while the backend holds child and parent
locks in a stable UUID order. It captures both complete read views. Full merge
includes child additions, updates and tombstones; selected merge includes the
named slots and the identity/schema/reference dependencies needed to represent
them. Validate the resolved destination graph before publication. A merge may
create an instance under the same UUID in the parent when only the child could
see it; it must not treat every merge as property sets. **Proposed conflict
policy:** selected child state overwrites the corresponding parent state;
missing/incompatible dependencies fail the whole merge rather than partially
copying. Core's final payload contains the explicit resolved creates/sets/
removes and parent creation order. Replay never rereads a now-changed child to
decide effects. A merge with no effects obeys the no-op commit rule. A closed
child is still readable and may be the source of a merge; the destination
parent must remain writable. The merge does not reopen or write the child.

## Logical records and deterministic bytes

Core serializes logical model records; journal owns framing, checksums, file
identity and durable append. The codec must not depend on journal limits or
carry file offsets, encoded keys, segment locations or allocation choices.

Every record is self-describing: **proposed v1 layout** is one kind byte, one
big-endian 16-bit model format version, then fields in the fixed order below.
Kinds are explicitly numbered 1 through 9 in table order; commit body uses
kind 10. Unknown kinds/versions are refused, never interpreted as the closest
known kind. Freeze this schema with golden vectors before engine integration.

| Kind | Ordered logical fields after kind/version |
| --- | --- |
| root | transaction UUID, root unit UUID, root lookup name, bootstrap-manifest version |
| child | transaction UUID, parent unit UUID, child unit UUID, mode, captured parent read-version |
| close | transaction UUID, unit UUID |
| begin | transaction UUID, unit UUID, complete transaction-start read-version |
| create | transaction UUID, operation ordinal, instance UUID, concept UUID, name |
| set | transaction UUID, operation ordinal, instance UUID, property name, Key, Value |
| remove | transaction UUID, operation ordinal, instance UUID, property name, Key |
| set_store | transaction UUID, operation ordinal, property name, Key, Value |
| merge | transaction UUID, source child UUID, source read-version, destination read-version, all/selection discriminator and ordered selection |
| commit | transaction UUID, target unit UUID, prior/new local change, complete ancestor read-version, record count, effective-operation ordinals, dropped-operation ordinals, ordered newly visible instance UUIDs |

Root/child/close operations have explicit logical completion and atomicity as
their own transactions; bootstrap records are deterministic ordinary operations
associated with root creation. A merge's ordinary resolved effect records follow
its metadata record in the parent transaction. Commit body's lists partition
mutation ordinals exactly; duplicate, missing or out-of-range ordinals are
damaged input. A transaction restored to its starting values records the exact
no-op decision rather than making replay compare values again. No-op ordinary
transactions have no published commit body. Model-level creation order is
explicit and validated against effective create records. A UUID source is
used only while building records; replay consumes recorded identities.

Primitive rules are fixed-width big-endian for integers/float bits, raw 16 UUID
bytes, U64 lengths/counts followed by exact contents, UTF-8 text, and canonical
0/1 for booleans/optional presence. A key/value starts with its own fixed variant
tag. Bigint is sign plus its canonical BIGINT-8 least-significant-first byte
magnitude (zero has empty magnitude and positive sign); the magnitude is an
opaque byte payload, while its numeric length and every fixed-width numeric
field are big-endian. Decode rejects negative zero, redundant magnitude
zeros, invalid key NaN, invalid enums, duplicate logical identities where a
record requires uniqueness, invalid UTF-8 and trailing bytes. NaN Value payloads
must match the canonical representation. Tags do not rely on C++ enum ordinal
layout or compiler object representation.

`DecodeLimits` names the caller's maximum record bytes, string bytes, element
count and nesting depth. Check all lengths, sums and offsets before allocation;
no truncated buffer or hostile count can cause unchecked arithmetic or an
unbounded allocation. Successful decoding returns fully owned values or a
separately named borrowed view tied to its input lifetime—never a hidden span
inside an owning-looking `Record`. Initially implement owned decode only.
All malformed forms raise `base::Damaged` with a specific reason. Allocation
failure remains a resource error, not a false corruption diagnosis.

The adapter below core may split a transaction's payload among journal frames;
that must not change these bytes or imply a second logical commit. Exact journal
frame limits and opaque durable marks are provider contracts, not fields added
to model records.

## Errors and lifetime contracts

Core's three model categories are missing requested entity (`KeyError`),
unacceptable input (`ValueError`) and invalid operation state (`StateError`).
Each carries a stable enum reason and structured identities where useful;
messages are diagnostics, not machine-readable reason codes. WriterBusy and
CommitOutcomeUnknown are named StateError subtypes in the proposed hierarchy,
preserving catchable names without inventing a fourth model category.
Byte corruption is base::Damaged, shared with lower layers. Resource failure
and concrete opening/refusal errors retain their distinct owners and are mapped
by Python to its named contract classes.

Representative reasons include unknown instance/concept/property/change,
missing value, invalid key, type mismatch, inheritance cycle, conflicting
definition, wrong reference target, counter exhausted, no transaction,
transaction already open, fixed handle, closed unit, read-only session,
write-poisoned and writer busy. Pinning, checking and
result state use named enums rather than magic values. Successful absent-value
reads build no exception or error text.

## Validation and requirement coverage

Core unit tests run without any concrete database. They cover variant
normalization/equality/hash, integer boundaries, signed zero/NaN/infinities,
exact mixed numeric comparison, builtin manifest consistency, condition shape,
all record round trips, canonical golden vectors and rejection at every byte
truncation/length boundary. Decoder fuzz inputs use explicit budgets. Compile
checks reject integer-quantity mixups and accidental dependencies on storage.

The reusable conformance suite accepts a factory with construction, fresh
session, fixed view and fault hooks. It defines no implementation. Engine,
memory and shared run the same suite; core-py owns the corresponding Python
suite. A small readable test model is test-only, storing immutable snapshots
and explicit event lists. Random commands include schema creation, values of
all kinds, both child modes, nested views, no-ops, removals, rollback, history,
queries and merges. Check results and named errors after every step and record
seed plus reduced command trace. Independent model code must not call engine
helpers or use the production record application algorithm.

| Requirement | Design coverage | Acceptance check |
| --- | --- | --- |
| CORE-1, CORE-2 | Modules/public form; abstract handles | A client translation unit uses only core/base/bigint; two concrete backends run identical client code. |
| CORE-3 | Values/definitions; logical records | UUID/name addressing across normal calls, bootstrap aliases and replay. |
| CORE-4, CORE-5 | Read identity and consistent pinning | Concurrent parent/child commits cannot create a mixed fixed view; old fixed values survive later commits; live calls advance. |
| CORE-6, CORE-7 | Reads and compound property envelope | Distinguish absent/null/null-reference; raw value/default/required and target schema data use one view; scalar/reference/keyed getters need no follow-up type or definition call. |
| CORE-10 | Writers | Second writer in one unit refuses immediately; independent-unit writers can progress. |
| CORE-11, CORE-12 | Writer state; compound mutations; commit records | No-op returns prior number; rollback and failed compound create/define/attach leave prior staged/published model state unchanged; consumed unpublished UUID draws never leak IDs. |
| CORE-13 | Write-poisoned state | Inject unknown outcome; every later write in the storage session refuses until reopened. |
| CORE-20, CORE-21 | Handles; root/child records | Root lookup, both child modes, child enumeration, identity stability and replay. |
| CORE-22 | Merge | Selected/full merge produces one parent change; includes creations/tombstones; any failure leaves parent unchanged. |
| CORE-23 | Lifecycle | Close blocks all writes but retains fixed and historical reads; storage close is tested separately by wrapper. |
| CORE-30 | History/view coordinates | Earlier state, previous and last touch, and selected-property histories agree with a small model; no cross-unit scalar comparison. |
| CORE-40 | Query candidates | Descendant concepts, deduplication, creation order and pending creations; condition-free Python query uses the same listing. |
| CORE-41, CORE-42 | Query expression semantics | Every leaf/look/boolean operator against a pinned view; exact numeric edge cases and absence/default distinctions; PY-37 through PY-41 lowering/flush/start-view semantics. |
| CORE-50 | Values/keys | Variant distinctions including number integer/real/bigint and positional/boolean keys. |
| CORE-51, CORE-52 | Keys | Small/large representation boundary yields one integer key; both zero signs share one real key; NaN refused. |
| CORE-53 | Errors | Every invalid operation has category+reason; absence path avoids exception construction. |
| CORE-60 | Record schema | Every kind has fixtures and round-trip tests including root/child/close/store/merge. |
| CORE-61 | Commit body, explicit replay inputs | Replay after changed UUID source and unrelated hash seeds preserves identities, order and state; engine additionally compares allocated bytes. |
| CORE-62, CORE-63 | Codec and ownership | Golden bytes independent of host; no stored pointer/encoded-key/file-offset member in record schema. |
| CORE-70, CORE-71 | Reusable suite and model | Same suite runs on engine's test binding, native memory and shared backends; long seeded differential runs. |

Query integration checks explicitly start a run after flushing object edits,
mutate/commit/roll back the source transaction while the cursor is held, and
verify both UUID membership and result-object attributes remain at run start.
Core-py/Python additionally count zero store calls during each invalid condition
construction, prove no object-layer filtering occurs, and compare every PY-37
operator on native memory, shared files and the pure Python reference. These
are planned implementation checks, not results obtained in this design task.

Compound-read checks return references to previously uncached derived concepts,
including recursive schema references and default targets. A counting caller
must construct the correct classes using the one envelope and make no follow-up
type/schema reads; a second read with verified stamps returns no unchanged
descriptors. Inject failure at each compound-mutation staging step and compare
the complete prior transaction state. Native-call counts for a builder with
one versus many assignments remain one compound call, while emitted records
remain ordinary model records.

C++ examples and implementation follow the stated coding standards: braced
control bodies, traits-supplied collaborators, semantic quantities and no
preprocessor conditional sections. The implementation pipeline should run the
workspace's planned syntax-aware source checks over all headers and selected
platform source alternatives, including disabled branches, without pretending
that every target was compiled here.

## Implementation sequence and completion

1. Agree typed scalar/base/bigint seams; implement logical values, keys, errors
   and exact comparison helpers with unit/golden tests.
2. Freeze builtin UUIDs, manifest, version/view and history-position contracts
   with engine/core-py. Export logical fixtures usable by both languages; do
   not make pure Python import C++ to obtain them.
3. Implement handle/storage/cursor abstractions and the conformance factory
   contract. An interface-only package must build independently.
4. Freeze v1 logical record layout, then implement bounded codec, canonical
   vectors and malformed-input tests. Send records to engine/journal adapter
   review before a durable database is written.
5. Implement reusable semantic and differential suites. Concrete repositories
   supply factories and run them; core must not acquire a production dependency
   on those repositories to exercise its tests.
6. Verify API mappings with core-py and Python: no lossy integers, mixed-view
   defaults, untyped key collisions, missing fixed-view operation or plain
   runtime-error escape.

Completion means the public core package has only its two runtime dependencies,
its own unit/codec checks pass, every first-build requirement has a conformance
case, and the concrete repositories execute those suites. Writing this design
does not claim any of those runtime checks have already passed.

## Design rationale, decisions and limits

A merge must journal newly visible creations, including an instance whose
UUID already exists in another layer: property writes alone do not identify
which instances become visible or their creation order. Tombstones preserve
removals. Unchanged writes cannot be decided at mutation time because a
transaction may set a value and later restore it. The final commit therefore
carries the precise effective/dropped operation decision. Last/previous APIs
use a per-instance history index so they need not scan every property history.

Python's ordinary equality treats 1 and 1.0 as equal, while CORE-50 requires
their Value kinds to remain distinct. Canonical tagged equality must cross
the language boundary unchanged. Keys, inheritance inspection, instance
enumeration, condition trees and transaction-state calls must be explicitly
mapped in core-py to support the object layer without private native methods.

Individually consistent reads can combine values from different publications
when several calls form one logical read. Pinning the whole ancestor chain
provides one complete view; a child's local number alone cannot identify
concurrent parent changes. The double-collect algorithm and record format
require the targeted concurrency, codec and differential tests specified above.
See the workspace [design rationale](../../dev-docs/DESIGN_RATIONALE.md) for
related cross-component reasoning.

The remaining design handshakes are exact builtin UUID/manifest fixtures,
view-token and history-reopening spelling, numeric-query
and float-value semantics, bootstrap facade metadata installation, and the
precise merge dependency policy. Owners are core with engine/core-py/Python
as appropriate; root coordination tracks them. They are bounded API/fixture
decisions, not permission to change dependencies. PYC-6's “any size wherever
an integer is” must be reconciled with NUMBER's specified int64 arm: the
proposed lossless route chooses BIGINT for a wide raw Python int and rejects
an explicitly NUMBER-tagged out-of-range integer, never truncates it.

Indexes, query planning, migrations, reclamation, binary compatibility with
other formats and new languages remain outside this first build. No external
dependency defect or infrastructure change has been demonstrated necessary
by this design work.
