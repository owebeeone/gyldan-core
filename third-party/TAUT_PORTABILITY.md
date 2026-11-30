# Pinned Taut C++ patches

Core vendors output from `taut-proto==0.12.0`. Run
`python tools/regenerate_records.py --check` to reproduce and compare the output,
the patches and `schema/generated.sha256.json`. Regeneration normalizes bundled
runtime source resources to LF before patching and hashing. No change to the
external compiler installation or its checkout is required.

## Recursive CBOR type

`taut-cbor-recursive-type.patch` defaults `Cbor`'s special members after its
recursive type is complete. This permits Clang 18 with libstdc++ 15 to instantiate
the map of `pair<long long, Cbor>`. It changes no wire representation or runtime
operation.

## BigInt values in extension rewrites

`taut-ext-bigint.patch` adds the missing BigInt case to the vector encoder used
by `ext_set` and `ext_clear`. It writes the sign tag and CBOR byte string in the
same form as the generated buffer encoder so that rewrites preserve BigInt values.

## Constant callback storage under GCC UBSan

GNU C++ 14.3 rejects a constant-evaluated null comparison with a later-defined
function under UndefinedBehaviorSanitizer. The generated descriptor and field
callback tables encounter that compiler limitation. Normal compilation and
AddressSanitizer alone accept the same code. Adding `no_sanitize("undefined")`
to the immediate counting helper does not resolve it.

A standalone reproducer is:

```cpp
int later() noexcept;
using Callback = int (*)() noexcept;
consteval unsigned count(Callback const* values, unsigned size) {
    unsigned result = 0;
    for (unsigned i = 0; i < size; ++i) {
        if (values[i]) { ++result; }
    }
    return result;
}
constexpr Callback callbacks[]{later};
static_assert(count(callbacks, 1) == 1);
int later() noexcept { return 1; }
```

Compile with `g++-14 -std=c++23 -fsanitize=undefined -c repro.cpp` to reproduce
the refused `(later != 0)` constant expression.

`taut-descriptor-constant-storage.patch` removes the null comparisons from the
private publication seals. Every callback pointer is still copied during
constant evaluation, so mutable backing tables remain refused. The private,
unread counters count slots, including null virtual-field slots. Public tables,
callbacks, object layout, runtime `check_binding` validation and encoded bytes
are unchanged. In particular, null virtual accessors stay null; they are not
replaced by dummy callbacks. No sanitizer is suppressed or disabled.

`Records.ConstantMetadataStorage` compiles a constant-table fixture with
callbacks defined after publication and null slots. It also requires compilation
to fail for mutable field, message and enum callback backing arrays. These
checks inherit the active compiler, target architecture and sanitizer flags.
The standard record corpus, factory, decoding and consumer tests exercise the
generated API and codecs at runtime.

Focused validation on 17 November 2026 passed all 56 Core checks with GNU C++
14.3.0, C++23 Debug and
`-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`.
This includes source and installed-package consumers. The constant-storage
acceptance/refusal probes also passed Clang 18.1.8 with those sanitizer flags
and MSVC 19.44.35228.0. Pinned regeneration and frozen-source checks passed.
This is Core validation; Engine/Memory's complete GCI acceptance is separate.
