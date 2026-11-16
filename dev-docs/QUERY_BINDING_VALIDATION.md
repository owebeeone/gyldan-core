# Core–Query binding validation

17 November 2026. GCI ran the same working-source snapshot on every target,
with explicit Base, BigInt, Query, KeyEncoding and Testing source bundles.

| Environment | Verified compiler | Configurations | Result |
| --- | --- | --- | --- |
| Linux x86-64 (WSL), GCC | GNU 14.3.0 | Debug + Release | 40/40 each |
| Linux x86-64 (WSL), Clang | Clang 18.1.8 | Debug + Release | 40/40 each |
| ARM64 Linux (Raspberry Pi) | GNU 14.2.0 | Debug + Release | 40/40 each |
| macOS arm64 | AppleClang 21.0.0.21000099 | Debug + Release | 40/40 each |
| macOS x86-64 (Rosetta on Apple Silicon) | AppleClang 21.0.0.21000099 | Debug + Release | 40/40 each |
| Windows 11 x64 | MSVC 19.44.35228.0 | Debug + Release | 40/40 each |
| Windows 10 x64 | MSVC 19.33.31630.0 | Debug + Release | 40/40 each |

A separate Clang 18.1.8 profile passed all 40 checks with AddressSanitizer and
UndefinedBehaviorSanitizer. Total: **15 passing configurations, 600 top-level
CTest executions**. macOS x86-64 validation used Rosetta, not a native Intel Mac.
These are actual GCI results; no GitHub Actions run is claimed.

Each configuration includes the 26 foundation cases, nine binding cases,
source rules, source and installed two-translation-unit consumers, the portable
builtin manifest and a Python numeric-oracle consistency check. Every public
header compiles independently. Installed consumers evaluate the shared Query
tree through Core and its exported dependency closure with library tests off.

Binding coverage includes shared type identity, owned literals, all node kinds
and looks, canonical keyed entry access, distinct absence/null/null-reference/
nil-target states, exact cross-kind numeric equality, stored identity, NaN
handling, named error translation, preserved unrelated errors/reference returns,
substitute bigint traits without comparison copies, and complete-index residual
filtering/deduplication agreeing with explicit scan. Sparse index plans refuse
index traversal and require a complete owner scan.

The committed numeric fixture contains **2,304 ordered pairs**, generated with
Python's independent arbitrary-integer/float comparison. It covers both operand
orders, int64 limits, binary64 precision boundaries, integers beyond int64,
large signed magnitudes, fractions, subnormals, signed zero and infinities.
C++ tests check direct comparisons, equality and inclusive/exclusive ranges
against those relations. NaN behavior is tested separately.

Tested snapshot SHA-256:
`38ed18f579f388f822b08b2768d769bc9d3f6318046a32e2e26caa7807ca16f7`.
All 37 bundled Core files, including production headers, tests, fixtures and
build metadata, were compared byte-for-byte with the archived tested snapshot.
This report and documentation links were added afterward. Machine-private
credentials, hostnames and cache/log paths are excluded from published docs.

## Scope

The [binding API](QUERY_BINDING_API.md) is implemented. Query's own source was
unchanged. Core uses its configured AST and evaluator directly. The generic
planner currently returns safe supersets and requires residual evaluation;
Core-specific optimized interval lowering is future work. No new null-reference
wire encoding, database view pinning, schema validation, transaction engine or
cursor implementation is claimed.
