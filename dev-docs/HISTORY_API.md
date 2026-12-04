# Captured item history and transaction navigation

Core exposes the history API agreed for Engine under CORE-147/148 and resolved
decision 1. Include `<gyldan/core/history.h>` or the Core umbrella. There is no
Engine, allocator or filesystem dependency in these types.

## Two different scopes

`Handle::previous_transaction(ChangeNumber before)` and
`next_transaction(ChangeNumber after)` return an optional `LayerChange` from
the receiver's own committed transactions. The boundary is exclusive and the
captured view supplies the upper cutoff. A parent's transaction number does
not become a transaction of the child. Unnumbered lifecycle operations,
rollback attempts and no-change attempts are not numbered commits.

`instance_history(Uuid)` and `property_history(PropertyRef)` return a
`HistoryCursor` capturing committed item history once. The latter selects one
property/key slot; `Key::none()` selects the single-valued slot. Item history
follows the handle's effective recorded visibility, rather than sorting raw
numbers from different handles. Later commits and pending mutations do not
change cursor membership or its readable snapshots.

A mixed capture can admit several revisions of one source. Visit each relevant
source change once and apply its effects only to occurrences inside their bounds.
An entry records a visible transition of the selected property or item. Its
snapshot belongs to the receiver and retains other properties visible at that
point. An ancestor path selects the exact captured subview for local history.
An ambiguous ID reports candidate paths and local changes.

For the agreed example, an overlay's newest-first history is:

`B:20 title → A:11 author → B:15 title → A:5 creation`.

At A:11, the returned snapshot includes B:15's title. A COW child created before
A:11 omits that parent update. Reconstruction uses intervening transaction views,
including transactions that did not touch the selected item. Pending edits,
rollbacks, ineffective writes and parent writes hidden by a local override do
not become effective history entries. This is captured visibility chronology;
there is no global timestamp or cross-handle scalar ordering.

## Owned entries and readable state

```cpp
auto history = handle.instance_history(book);
auto entry = history.current();       // newest initially; optional when empty
if (entry) {
    const auto source = entry->source; // origin handle UUID and its local change
    const auto title = entry->state.try_get("title");
}
const bool moved_older = history.previous();
const bool moved_newer = history.next();
```

`HistoryEntry` contains `LayerChange source` and `HistorySnapshot state`.
An entry is returned by value and retains its snapshot independently of the
cursor. A snapshot supports `instance_uuid`, `concept_uuid`, `try_get`, `get`,
`keys` and `reading`. Values/keys/metadata are owned results. Reads name one
property, never a gathered instance. Missing values remain absence; `get`
raises `KeyError(missing_value)`. `reading` reports definition/default metadata
without applying that default as a stored value.

The snapshot can project an ancestor-sourced state from before the receiver's
child handle existed. No child `Handle.at(source.change)`, fabricated child
Version or reopenable historical handle is involved. Its read resources and
mixed-state reconstruction remain behind the provider.

A cursor starts at the newest entry. `previous` moves toward creation, `next`
toward the captured present. A boundary returns false and preserves position;
an empty committed history has no current entry. `HistoryCursor` is move-only,
while `HistorySnapshot` and retained entries can be copied. Accessing a moved-
from facade is refused with `StateError(no_provider)`.

## Provider and lifetime contract

Implement the pure-virtual `HistorySnapshotProvider`:

```cpp
Uuid instance_uuid() const;
Uuid concept_uuid() const;
std::optional<Value> try_get(std::string_view property, const Key&) const;
std::vector<Key> keys(std::string_view property) const;
PropertyReading reading(std::string_view property) const;
```

`HistorySnapshot` takes `shared_ptr<const HistorySnapshotProvider>` and
`shared_ptr<const ViewGuard>`. Both are required. The provider captures immutable
state and the guard retains/checks the permitted session/read lifetime. The
facade invokes the guard before every operation, including identity reads and
failed missing-value reads. Session close/fork refusals and permitted retained
stale reads use the same backend lifecycle contract as other captured views.

`HistoryCursorProvider` supplies `current() const -> optional<HistoryEntry>`,
`previous() -> bool` and `next() -> bool`. `HistoryCursor` takes its unique
provider plus an owning shared ViewGuard. It checks that guard on every call,
including empty/boundary calls. The provider implements stable capture, entry
order and boundary behavior; Core does not duplicate the reconstruction
algorithm. Returned snapshots own their guards separately so retaining an entry
never depends on retaining the cursor object.

Generic forms are `BasicHistorySnapshotProvider`, `BasicHistorySnapshot`,
`BasicHistoryEntry`, `BasicHistoryCursorProvider` and `BasicHistoryCursor`,
parameterized by `HistoryTraits`. Traits supply UUID, value, key, reading and
qualified-change types. `ModelTraits::history_cursor_type` selects the facade
used by the four new HandleProvider methods. A substituted model domain must
supply compatible history traits and DTOs, just like its Query/value binding.

Existing `last_change`/`change_before` remain effective instance-history
convenience projections; `changes_touching` remains unique and oldest-first.
The separate question of arbitrary caller-provided Version validity remains
open; this API does not invent an arbitrary-version policy.

## Verification boundary

Core seam tests exercise retained ownership after cursor destruction, guard
checks for every operation (including empty cursors), missing/default metadata,
null and null-reference values, keyed reads, qualified source retention,
move-only cursor behavior and non-null collaborator requirements. Every public
header compiles independently. Engine/Memory must additionally exercise the
actual recorded-visibility reconstruction, COW/overlay cutoffs, receiver-local
navigation and captured historical schema through these public methods.
