# Implementation status

17 November 2026. The Core package now implements its foundation, shared Query
binding, model-only provider API, owned query metadata/cursors, generated logical
record/commit codec and reusable conformance suite. The [package validation](PACKAGE_VALIDATION.md) records 50 checks across all
15 GCI configurations (750 CTest executions). The concrete database is
implemented by Engine and the Memory/Shared assemblies, not by Core.

| Area | Delivered | Acceptance boundary |
| --- | --- | --- |
| Values, keys, quantities, errors, logical identities, builtins | Owning C++ types and portable fixtures | Foundation and Query platform reports remain applicable to those slices. |
| Query binding | Query-owned AST configured with Core types; error boundary | Optimized physical interval lowering is an Engine/Query optimization. |
| Storage and handles | Shared value facades, substitutable pure-virtual provider seams | Provider implements reads/writes/transactions, pinning, guards and recovery. |
| Cursors and metadata | Owned matching/schema view identities, descriptors, guarded results, unique stable-view cursor contract | Provider captures membership, pending edits and complete schema closure. |
| Logical records | Single Taut schema, generated C++ types, owning adapters, bounded canonical decoding, all record kinds and commit decisions | Provider validates database topology and applies recorded effects without fresh decisions. |
| Conformance | 15 registered reusable backend cases; every test body compiled, including a 1,000-step oracle run | Must execute against concrete worlds; Core has no conforming backend to register. |
| External tooling | Pinned Taut regeneration, independent Python wire vectors, MIT runtime notices | One compiled foundation owner is required; Core adapters remain header-only. |

The distinction matters: package implementation is delivered, but the complete
CORE-70/71/72 behavioral acceptance gate has **not** passed without a provider.
Engine and Memory currently contain design documents rather than an executable
Core provider. A Core seam test double is not a substitute for that acceptance.

Next owners should implement the Engine/Memory adapter and instantiate
`conformance::CoreConformance` with its World, then add fault-capability worlds
for read-only sessions, writer contention, fork rejection, stale retained reads,
rebuild gating and recovery/outcome lookup. Those are required provider tests,
not capabilities implemented by this model package.

Bootstrap numbering is settled by CORE-77: root creation is unnumbered,
ordinary recorded bootstrap is root change 1, and the first changing user
commit is change 2. Engine/Memory must apply this rule to initialization,
capture/replay and their backend conformance runs.

Other requirements decisions (cross-layer history ordering, merge/schema policy,
listing order and threading beyond the fixed-view minimum) remain explicit. This implementation exports seams without resolving those
policies by accident. See [provider API](PROVIDER_API.md),
[record encoding](RECORD_ENCODING.md), and the authoritative
[requirements](REQUIREMENTS.md).
