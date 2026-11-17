# macOS core probe and query integration review

Historical note: bootstrap numbering was subsequently resolved on 17 November
2026 as ordinary recorded root change 1; see CORE-77 and decision 5 in
[requirements](REQUIREMENTS.md). The inspection findings below retain their
original date and do not reopen that decision.

16 November 2026. Static inspection against the current core requirements and
design, and the current query requirements, design and headers. This is an
implementation-readiness assessment, not a conformance run or a design freeze.

## Evidence and conclusion

Reference location on `macOS`:
`gyldan-core/scratch/probe-src/`.
Inspected the seven `prop8/api/gyld8/` headers, test inventories and selected
cases in `test_store.cpp`, `test_query.cpp` and `test_inheritance.cpp`.
The bundle contains 1,414 API-header lines and 1,601 test-source lines.
It also contains historical design documents. No scratch directory was copied,
no reference files were changed, and no probe tests were compiled or run.
The core bundle itself does not contain all the old engine, UUID, mapped-space
and test-world headers its sources include.
Two small standalone diagnostics were compiled against the current local query
headers in WSL; their findings are below. They are not executions of the remote
probe or a replacement for the full conformance suite.

The probe is useful source material, but **does not satisfy the current core
contract as delivered**. Preserve behavior and test scenarios selectively;
do not install its old storage facade or record codec as the new core API.

## What remains useful

- `condition.h`: the inspectable boolean/leaf algebra, bounds, and all three
  Looks (single value, any keyed entry, one keyed entry). It already rejects
  `Look::entry(Key::none())` as CORE-49 requires.
- `values.h`: owning payloads, explicit null versus typed null reference,
  arbitrary integer keys, small-integer key normalization, key NaN refusal,
  zero-sign normalization for keys, and presence/tombstone separation.
  Replace old UUID/BigInt dependencies with the current packages.
- `well_known.h`: UUID/name/type/shape/target fixtures agree with the current
  CORE-92/93 tables. The file's old comment calling most UUIDs proposed is
  obsolete; the requirements now list them. Its extra migration names are not
  authorization to implement deferred migration behavior.
- Test scenarios cover history, overlay/COW behavior, merge dependency closure,
  inheritance, keyed looks, exact bigint queries, reopening and cursor capture.
  Port scenarios into exported GoogleTest/world conformance rather than moving
  the old mini-test framework or its concrete Heap/Mapped world dependencies.

## Concrete gaps

| Area | Probe evidence | Required treatment |
| --- | --- | --- |
| Abstract boundary | `store.h` includes the old engine, journal sink, mapped allocator/files and transaction implementation; default traits select mapped storage; public inspection exposes snapshots and the engine. | CORE-1/2: core declares an abstract backend boundary; concrete assemblies belong elsewhere. Keep the convenient handle-as-value vocabulary, not those dependencies. |
| Optional reads | `Handle::get` at line 142 returns Value and documents throwing for absence; optional `get_in` is a concrete snapshot inspection helper. | CORE-6/9: provide the ordinary optional read for a visible instance while preserving unknown-instance refusal. |
| Views and history | `Handle::version()` at line 56 returns one ChangeNumber; `at`, last-change and previous-change use scalar changes. | CORE-130–138: full ancestry Version and layer-qualified history, separate from the backend's allocation transaction number. |
| Query results | `test_query.cpp` drains `optional<Uuid>` results. | CORE-122/146: actual concept identity and owned, deduplicated metadata with explicit matching/schema views, without eager property gathering. |
| Float identity | `values.h:99` defaults Value equality through its variant/double. Consequently +0 equals -0, and NaN is unequal to itself. | The current design requires float **bit identity** for stored values. Implement that separately from QRY-10 numeric equality and from normalized real-key identity. |
| Number limits | `identifiers.h:25` increments uint64 without checking and declares noexcept. | Use base's typed-number/access pattern and checked exhaustion; runtime interning belongs in the engine, not core's public identity contract. |
| Named refusals | `errors.h` contains category subclasses with message-only constructors. | CORE-53: named reasons; CORE-69: malformed bytes use base::Damaged's specific reasons. |
| Record bytes | `journal_records.h` explicitly labels itself a stand-in: kind byte plus hand-written big-endian fields; `put_value` writes both a text type name and payload tag. | CORE-75/76 require generated taut choice types and deterministic CBOR, with the choice arm identifying the value type. Retain replay scenarios, replace this codec. |
| Record identities | Records use string handles, a scalar begin cutoff, a child journal-file UUID, and merge source/target strings without both full captured versions. | CORE-2/63/64/67/74: logical handle/unit UUIDs, ancestry versions and replay decisions, no physical journal-file detail. |
| Canonical decoding | Reader accepts arbitrary nonzero boolean/sign/presence bytes, narrows output lengths to uint32, and reports failures as message-only ValueError. | Validate canonical encodings, bounds and resource use through the generated-code adapter; preserve all named damage reasons. This decoder is not a substitute. |
| Bootstrap policy | `bootstrap_is_self_describing` asserts the origin change number. | Core open decision 5 still owns the bootstrap transaction's change number. Do not silently promote the historical test's choice into a settled rule. |

The public probe API also lacks the current outcome/recovery/readiness and
failed-session contracts of CORE-140–145. Their absence here is not evidence
about implementations outside this reference bundle.

## AST/operator alignment with gyldan-query

The symbolic sets already agree:

| Core/probe | Query today |
| --- | --- |
| leaf, all_of, any_of, negation | ConditionKind with the same four names |
| equals, one_of, in_range, exists | TestKind with the same four names |
| inclusive/exclusive bounds | key_encoding::Inclusion, re-exported by query |
| single_value / any_entry / entry(key) | Only single-value leaves implemented; QRY-14 remains outstanding |

Matching declaration order is not an enum ABI. Do not translate by numeric
casts, variant indices, strings, serialized expressions or a whole-tree codec.

**Updated decision, 17 November 2026:** Core now depends directly on Query.
The earlier independent-AST/engine-translation recommendation is superseded.
Core exposes Query-owned condition/operator/test/look/bound types configured
for its full Value/Key interfaces. Query must support supplied value/key traits
or equivalent templates, without depending on Core. Engine evaluates that same
tree and prepares schema/slot access once per run. There is no duplicate AST
or enum translation. Test every operator, empty boolean node, nested negation
and absent/default distinction through the shared API. This contract change
does not claim the current probe's missing value/look support is implemented.

The current query Value is only bool/int64/double/string/Uuid; it cannot replace
core Value. Complete bigint, explicit null, null-reference, real reference and
keyed-entry support before claiming full core integration. Do not translate
unsupported leaves into exists, absent values or an exact match-all plan.
A necessary fallback must preserve whole-tree validation and exact evaluation;
it may scan candidates, but cannot silently change answers.

### Confirmed query integration defects: stored NaN

Core preserves arbitrary floating-point values. Rejecting NaN in a condition
constructor does not prevent an instance's stored value from being NaN.

Two standalone diagnostics on 16 November 2026 establish current failures:

1. With Record `x = quiet_NaN`, evaluating `x in [0,10]` returns true, as does
   an unbounded range. GCC 14 compiled and ran this case. In evaluate.h,
   unordered comparisons satisfy neither `< 0` nor `> 0`, so the range falls
   through to true. This violates QRY-13's explicit exclusion of NaN.
2. With the same record, evaluating `x == int64(5)` under Clang 18
   UndefinedBehaviorSanitizer plus float-cast-overflow reports:
   `value.h:66:54: nan is outside the range of representable values`.
   compare_values calls compare_exact without enforcing its finite-value
   precondition; NaN reaches the floating-to-integer conversion.

Both are integration blockers, not optimizations. Handle a NaN candidate
explicitly before mixed numeric conversion and range acceptance. Keep its
existence distinct from absence; NaN remains a stored value. Add candidate-NaN
fixtures for equality, membership, bounded/unbounded ranges, negation and
indexed-versus-scan agreement. No query implementation was changed in this review.

**Implementation seam:** Query's shared AST must support a Core value/key
binding without a Core include. A captured-view slot reader can also avoid
per-candidate Record copies. Query retains standalone use; this is required
integration work under revised QRY-2, not an implemented probe feature. Any
borrowed state must outlive the compiled plan/cursor.

## Optimizations to prioritize

1. **Prepare once, read only required slots.** Resolve property names and
   schema-dependent validation once per captured view. Evaluation takes a slot
   reader over the few referenced properties/entries, rather than materializing
   query's std::map Record for every instance. Whole-tree validation must happen
   before any candidate read, including leaves in a branch later optimized away.
2. **Make cache identities complete.** A compiled plan's logical reuse depends
   on its condition, index identity/spec, schema view, full handle ancestry and
   any pending revision affecting validation. Never key a schema/view cache only
   by one handle's ChangeNumber or reuse a stale captured transaction view.
3. **Remove avoidable integer comparison copies.** Probe Key::operator< at
   values.h:180 converts both integer arms to owning BigInts even for two small
   integers and copies existing large values. Compare small/small directly and
   use a noncopying mixed/large comparison, retaining canonical key semantics.
4. **Compact immutable conditions when justified.** Both ASTs carry fields
   irrelevant to some node kinds, and singleton equals/negation allocate
   vectors. A variant of node payloads or a flat arena with typed indices can
   reduce allocations. Keep this private and preserve inspectable CORE-120
   accessors. Prefer iterative traversal to imposing an undocumented depth cap.
5. **Expose non-decoding encoded-part traversal.** Query Traversal currently
   allocates a vector of spans and calls KeyReader::next for every leading part;
   text/large-integer decoding can allocate too. Reuse key-encoding's structural
   walk through a public bounded part scanner and reusable cursor workspace.
   Track both temporary-span and decoded-value allocations, not just the latter.
6. **Bound planning work before creating it.** Query's 64-box limit is applied
   after intermediate cross products/unions are built. Apply a typed work/memory
   budget while expanding, using a deterministic safe superset fallback plus
   residual evaluation. Preserve exactness labels and do not lose matches.
7. **Share result metadata and preserve view capture.** Deduplicate descriptors
   by actual concept/schema view. Do not gather all properties just to return an
   instance. Lazy cursors may stop at first(), but only over a genuinely pinned
   committed/pending revision; scanning a later-mutated working root would break
   CORE-48. Materialized membership is a valid initial correctness tradeoff.

Measure condition preparation allocations, slots read per candidate, bigint comparison
copies, planning peak memory, traversal allocations/seeks and metadata reuse.
First establish identical results on the full value/look algebra and retained
views; optimize without turning incomplete query support into changed semantics.

## Readiness

Core's values, keys, condition types, fixed builtins, named errors and reusable
test interfaces can be implemented now using this material and current base/
bigint. The old storage facade and record codec need replacement. The complete
core design cannot be called settled merely because base/store/query exist:
the requirements still list history ordering, merge/schema policy, bootstrap
numbering, concurrency, listing order, version validity and reference-target
policy decisions. Those remain requirement-owner decisions, not probe defaults.
