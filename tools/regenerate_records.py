"""Regenerate Core's schema output with the pinned external compiler."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT/'include/gyldan/core/generated'
SCHEMA = ROOT/'schema/records.taut.py'
MANIFEST = ROOT/'schema/generated.sha256.json'

def fingerprints():
    paths=[SCHEMA,*sorted(p for p in OUTPUT.rglob('*') if p.is_file() and p.suffix in {'.hpp','.cpp'})]
    return {p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true')
    parser.add_argument('--manifest-only',action='store_true',help='check the frozen hashes without invoking Taut')
    args=parser.parse_args()
    if args.manifest_only:
        assert json.loads(MANIFEST.read_text(encoding='utf-8'))==fingerprints(),'schema/generated source changed without regeneration'
        raise SystemExit(0)
    with tempfile.TemporaryDirectory(prefix='core-taut-') as folder:
        subprocess.run(['uvx','--from','taut-proto==0.12.0','tautc','gen',str(SCHEMA),
            '--lang','cpp','--out',folder,'--runtime','source','--api-only'],check=True,capture_output=True)
        for source in Path(folder).rglob('*'):
            if not source.is_file() or source.suffix not in {'.hpp','.cpp'}:
                continue
            target=OUTPUT/source.relative_to(folder)
            # Runtime resources can carry platform-dependent CRLF; the repository
            # and frozen source hashes use LF on every generation host.
            data=source.read_bytes().replace(b'\r\n',b'\n')
            if source.name == 'api.hpp':
                # Core activation provenance permits omission but rejects null.
                # Taut's MISSING_OK decoder accepts both and its encoder emits null.
                text = data.decode('utf-8')
                start = text.index('struct ActivationEntry {')
                end = text.index('\nstruct MapActivation {', start)
                row = text[start:end]
                replacements = {
                    '__b.map(4);': '__b.map(repeat_recipe.has_value() ? 4 : 3);',
                    '__b.uint(4);\n    if (repeat_recipe.has_value()) { __b.bytes((*repeat_recipe)); } else { __b.null_(); }':
                        'if (repeat_recipe.has_value()) { __b.uint(4); __b.bytes(*repeat_recipe); }',
                    '__field_4.value == nullptr || __field_4.value->is_null()':
                        '__field_4.value == nullptr',
                }
                for before, after in replacements.items():
                    assert row.count(before) == 1, 'activation recipe patch context changed'
                    row = row.replace(before, after)
                text = text[:start] + row + text[end:]
                # A current merge omits its converter-only marker.
                start = text.index('struct Merge {')
                end = text.index('\nstruct Record {', start)
                row = text[start:end]
                for before, after in {
                    '__b.map(5);': '__b.map(legacy_no_source_evidence.has_value() ? 5 : 4);',
                    '__b.uint(5);\n    if (legacy_no_source_evidence.has_value()) { __b.boolean((*legacy_no_source_evidence)); } else { __b.null_(); }':
                        'if (legacy_no_source_evidence.has_value()) { __b.uint(5); __b.boolean(*legacy_no_source_evidence); }',
                    '__field_5.value == nullptr || __field_5.value->is_null()':
                        '__field_5.value == nullptr',
                }.items():
                    assert row.count(before) == 1, 'merge marker patch context changed'
                    row = row.replace(before, after)
                text = text[:start] + row + text[end:]
                # Keep the canonical seven-field encoding for existing kinds.
                start = text.index('struct ModelValue {')
                end = text.index('\nstruct ModelKey {', start)
                row = text[start:end]
                replacements = {
                    '__b.map(8);': '__b.map(bytes.has_value() ? 8 : 7);',
                    '__b.uint(8);\n    if (bytes.has_value()) { __b.bytes((*bytes)); } else { __b.null_(); }':
                        'if (bytes.has_value()) { __b.uint(8); __b.bytes(*bytes); }',
                    '__field_8.value == nullptr || __field_8.value->is_null()':
                        '__field_8.value == nullptr',
                }
                for before, after in replacements.items():
                    assert row.count(before) == 1, 'model bytes patch context changed'
                    row = row.replace(before, after)
                data = (text[:start] + row + text[end:]).encode('utf-8')
            if source.name=='cbor.hpp':
                # Clang 18/libstdc++15 needs the recursive type complete before
                # defaulting its special members. No wire/runtime semantics change.
                text=data.decode('utf-8')
                assert text.count('struct Cbor {\n')==1
                text=text.replace('std::vector<std::pair<long long, Cbor>> map{};',
                                  'std::vector<std::pair<long long, Cbor>> map;')
                text=text.replace('struct Cbor {\n', 'struct Cbor {\n'
                    '    constexpr Cbor();\n    constexpr ~Cbor();\n'
                    '    constexpr Cbor(const Cbor&);\n    constexpr Cbor(Cbor&&) noexcept;\n'
                    '    constexpr Cbor& operator=(const Cbor&);\n'
                    '    constexpr Cbor& operator=(Cbor&&) noexcept;\n')
                text=text.replace('\nnamespace cbor_detail {\n',
                    '\nconstexpr Cbor::Cbor() = default;\nconstexpr Cbor::~Cbor() = default;\n'
                    'constexpr Cbor::Cbor(const Cbor&) = default;\n'
                    'constexpr Cbor::Cbor(Cbor&&) noexcept = default;\n'
                    'constexpr Cbor& Cbor::operator=(const Cbor&) = default;\n'
                    'constexpr Cbor& Cbor::operator=(Cbor&&) noexcept = default;\n'
                    '\nnamespace cbor_detail {\n')
                import difflib
                patch=''.join(difflib.unified_diff(data.decode('utf-8').splitlines(True),
                    text.splitlines(True),fromfile='a/taut/cbor.hpp',tofile='b/taut/cbor.hpp'))
                patch_path=ROOT/'third-party/taut-cbor-recursive-type.patch'
                if args.check:
                    assert patch_path.read_text(encoding='utf-8')==patch,'vendor patch differs'
                else:
                    patch_path.write_text(patch,encoding='utf-8',newline='\n')
                data=text.encode('utf-8')
            if source.name == 'ext.hpp':
                # Preserve CBOR bignums in the vector encoder used by ext_set/ext_clear.
                original = data.decode('utf-8')
                before = '        case Cbor::K::Bytes:\n'
                assert original.count(before) == 1, 'extension bigint patch context changed'
                text = original.replace(before,
                    '        case Cbor::K::BigInt:\n'
                    '            out.push_back(c.i != 0 ? 0xc3 : 0xc2);\n'
                    '            ext_head(out, 2, c.s.size());\n'
                    '            ext_append_bytes(out, c.s);\n'
                    '            break;\n' + before)
                import difflib
                patch = ''.join(difflib.unified_diff(original.splitlines(True),
                    text.splitlines(True), fromfile='a/taut/ext.hpp', tofile='b/taut/ext.hpp'))
                patch_path = ROOT/'third-party/taut-ext-bigint.patch'
                if args.check:
                    assert patch_path.read_text(encoding='utf-8') == patch, 'vendor patch differs'
                else:
                    patch_path.write_text(patch, encoding='utf-8', newline='\n')
                data = text.encode('utf-8')
            if source.name=='descriptors.hpp':
                # GCC 14 UBSan cannot constant-evaluate null comparisons with
                # later-defined callbacks. Copy each pointer to freeze its backing
                # storage; the private seals need only count slots, including null
                # virtual-field slots. Runtime check_binding still validates them.
                text=data.decode('utf-8')
                replacements={
                    'for(auto accessor:message_values)if(accessor)++frozen_;':
                    'for(auto accessor:message_values){static_cast<void>(accessor);++frozen_;}',
                    'for(auto accessor:enum_values)if(accessor)++frozen_;':
                    'for(auto accessor:enum_values){static_cast<void>(accessor);++frozen_;}',
                    'for(const auto& field:accessors)if(field.read)++count_;':
                    'for(const auto& field:accessors){const auto read=field.read;static_cast<void>(read);++count_;}',
                }
                for before,after in replacements.items():
                    assert text.count(before)==1,'descriptor patch context changed'
                    text=text.replace(before,after)
                import difflib
                patch=''.join(difflib.unified_diff(data.decode('utf-8').splitlines(True),
                    text.splitlines(True),fromfile='a/taut/descriptors.hpp',tofile='b/taut/descriptors.hpp'))
                patch_path=ROOT/'third-party/taut-descriptor-constant-storage.patch'
                if args.check:
                    assert patch_path.read_text(encoding='utf-8')==patch,'vendor patch differs'
                else:
                    patch_path.write_text(patch,encoding='utf-8',newline='\n')
                data=text.encode('utf-8')
            if args.check:
                assert target.read_bytes()==data,f'generated output differs: {target.relative_to(ROOT)}'
            else:
                target.parent.mkdir(parents=True,exist_ok=True)
                target.write_bytes(data)
    encoded=json.dumps(fingerprints(),indent=2,sort_keys=True)+'\n'
    if args.check:
        assert MANIFEST.read_text(encoding='utf-8')==encoded,'generated manifest differs'
    else:
        MANIFEST.write_text(encoded,encoding='utf-8',newline='\n')
