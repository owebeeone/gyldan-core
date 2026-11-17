# Core package validation

17 November 2026. All configurations below passed the same source snapshot,
with explicit Base, BigInt, Query, KeyEncoding and Testing dependency bundles.
These are GCI results, not GitHub Actions results.

| Environment | Compiler | Configurations | Result |
| --- | --- | --- | --- |
| Linux x86-64 (WSL), GCC | GNU 14.3.0 | Debug + Release | 50/50 each |
| Linux x86-64 (WSL), Clang | Clang 18.1.8 | Debug + Release | 50/50 each |
| ARM64 Linux (Raspberry Pi) | GNU 14.2.0 | Debug + Release | 50/50 each |
| macOS arm64 | AppleClang 21.0.0.21000099 | Debug + Release | 50/50 each |
| macOS x86-64 (Rosetta on Apple Silicon) | AppleClang 21.0.0.21000099 | Debug + Release | 50/50 each |
| Windows 11 x64 | MSVC 19.44.35228.0 | Debug + Release | 50/50 each |
| Windows 10 x64 | MSVC 19.33.31630.0 | Debug + Release | 50/50 each |
| Linux x86-64, ASan + UBSan | Clang 18.1.8 | Sanitize | 50/50 each |

**15 passing configurations; 750 successful top-level CTest executions.**
The macOS x86-64 result uses Rosetta, not a native Intel Mac.

Each configuration runs 44 semantic/API cases and six support checks: source
rules, separate source/installed two-translation-unit consumers, builtin fixture
comparison, numeric-oracle consistency and frozen generated-source consistency.
Every public Core header compiles independently. Consumers exercise Query and
logical record round trips with Core tests disabled, using the exported compiled
Taut foundation and without a GoogleTest dependency.

Coverage includes the original foundation and Query binding, all record/value/key
kinds, 23 independent Python/Taut golden vectors, 2,304 independent numeric
relations, raw bytes and float payload bits, document ownership across copies/
moves/input mutation, compile-time rejection of temporary wire borrowing, every
truncation of a representative record, canonicality, named damage, hostile
length/depth/element limits, 2,000 seeded byte mutations, commit/unit replay
decisions, runtime database identity, shared handle state and guarded metadata.
Numbered commits with no effective operation are refused.

The pinned Taut regeneration check and independent wire-corpus generation
check also passed. The vendored recursive-CBOR-type portability patch is applied
by the reproducible generator script and recorded in third-party notices.

Tested snapshot SHA-256:
`62b41f4ce840d446ef6763db02d9d48a8755d0bd37558c411b060e53e670c664`.
All 66 bundled Core files were compared byte-for-byte with the archived tested
snapshot before adding this report and documentation links. Private host/login
identifiers and log/cache paths remain outside repository documentation.

## Provider acceptance remains separate

The 14 exported backend conformance cases are compiled, including their
1,000-step differential run body. They have **not** been executed against a
concrete database: Engine and Memory have no executable Core provider yet.
No mock is counted as a conforming database. Read-only, contention, fork,
stale-snapshot, rebuilding and recovery/fault acceptance require provider worlds.
See [implementation status](IMPLEMENTATION_STATUS.md) and
[provider API](PROVIDER_API.md).
