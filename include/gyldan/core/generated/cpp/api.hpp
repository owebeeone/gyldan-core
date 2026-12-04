// GENERATED native C++ types by taut/src/taut/gen/cpp.py — do not edit.
// generator=cpp-oneof-reference.1; owner=taut.cpp.foundation; descriptor=1; codec=1; adapter=1; capabilities=codec.v1/descriptors.v1/oneof.v1
#pragma once
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>
#include <memory>
#include "taut/cbor.hpp"
#include "taut/descriptors.hpp"

namespace taut {

struct Layer;
struct BigInteger;
struct ModelValue;
struct ModelKey;
struct Root;
struct Child;
struct Close;
struct Begin;
struct Create;
struct PlacementToken;
struct Set;
struct Remove;
struct SetStore;
struct Merge;
struct Record;
struct Decision;
struct BindingSource;
struct ActivationEntry;
struct MapActivation;
struct CommitBody;
namespace taut_meta_90767cbe16adbefd {
const EnumDescriptor& enum_ValueKind() noexcept;
const EnumDescriptor& enum_KeyKind() noexcept;
const EnumDescriptor& enum_RecordKind() noexcept;
}
enum class ValueKind : long long {
  Text = 0,
  Integer = 1,
  Real = 2,
  Bigint = 3,
  Boolean = 4,
  NullValue = 5,
  Reference = 6,
  Bytes = 7,
};
inline constexpr long long wire(ValueKind v) { return static_cast<long long>(v); }
inline constexpr DecodeResult<ValueKind> try_ValueKind_from_wire(long long v) {
  switch (v) {
    case 0: return DecodeResult<ValueKind>::success(ValueKind::Text);
    case 1: return DecodeResult<ValueKind>::success(ValueKind::Integer);
    case 2: return DecodeResult<ValueKind>::success(ValueKind::Real);
    case 3: return DecodeResult<ValueKind>::success(ValueKind::Bigint);
    case 4: return DecodeResult<ValueKind>::success(ValueKind::Boolean);
    case 5: return DecodeResult<ValueKind>::success(ValueKind::NullValue);
    case 6: return DecodeResult<ValueKind>::success(ValueKind::Reference);
    case 7: return DecodeResult<ValueKind>::success(ValueKind::Bytes);
    default: return DecodeResult<ValueKind>::fail(DecodeError::unknown_enum("ValueKind", v));
  }
}

template<> struct EnumTraits<ValueKind> { static const EnumDescriptor& descriptor() noexcept {return taut_meta_90767cbe16adbefd::enum_ValueKind();} };
enum class KeyKind : long long {
  None = 0,
  Boolean = 1,
  Integer = 2,
  Real = 3,
  Text = 4,
};
inline constexpr long long wire(KeyKind v) { return static_cast<long long>(v); }
inline constexpr DecodeResult<KeyKind> try_KeyKind_from_wire(long long v) {
  switch (v) {
    case 0: return DecodeResult<KeyKind>::success(KeyKind::None);
    case 1: return DecodeResult<KeyKind>::success(KeyKind::Boolean);
    case 2: return DecodeResult<KeyKind>::success(KeyKind::Integer);
    case 3: return DecodeResult<KeyKind>::success(KeyKind::Real);
    case 4: return DecodeResult<KeyKind>::success(KeyKind::Text);
    default: return DecodeResult<KeyKind>::fail(DecodeError::unknown_enum("KeyKind", v));
  }
}

template<> struct EnumTraits<KeyKind> { static const EnumDescriptor& descriptor() noexcept {return taut_meta_90767cbe16adbefd::enum_KeyKind();} };
enum class RecordKind : long long {
  Root = 0,
  Child = 1,
  Close = 2,
  Begin = 3,
  Create = 4,
  Set = 5,
  Remove = 6,
  SetStore = 7,
  Merge = 8,
};
inline constexpr long long wire(RecordKind v) { return static_cast<long long>(v); }
inline constexpr DecodeResult<RecordKind> try_RecordKind_from_wire(long long v) {
  switch (v) {
    case 0: return DecodeResult<RecordKind>::success(RecordKind::Root);
    case 1: return DecodeResult<RecordKind>::success(RecordKind::Child);
    case 2: return DecodeResult<RecordKind>::success(RecordKind::Close);
    case 3: return DecodeResult<RecordKind>::success(RecordKind::Begin);
    case 4: return DecodeResult<RecordKind>::success(RecordKind::Create);
    case 5: return DecodeResult<RecordKind>::success(RecordKind::Set);
    case 6: return DecodeResult<RecordKind>::success(RecordKind::Remove);
    case 7: return DecodeResult<RecordKind>::success(RecordKind::SetStore);
    case 8: return DecodeResult<RecordKind>::success(RecordKind::Merge);
    default: return DecodeResult<RecordKind>::fail(DecodeError::unknown_enum("RecordKind", v));
  }
}

template<> struct EnumTraits<RecordKind> { static const EnumDescriptor& descriptor() noexcept {return taut_meta_90767cbe16adbefd::enum_RecordKind();} };
struct Layer {
  std::string_view handle;
  ::taut::BigIntValue change;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(2);
    __b.uint(1);
    __b.bytes(handle);
    __b.uint(2);
    __b.bigint(change);
  }
  static constexpr ::taut::DecodeResult<::taut::Layer> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Layer __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Layer>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Layer>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Layer>::fail(__decoded_1.error); }
    __v.handle = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Layer>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bigint();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::Layer>::fail(__decoded_2.error); }
    __v.change = __decoded_2.value;
    return ::taut::DecodeResult<::taut::Layer>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Layer> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Layer::max_depth, ::taut::Layer::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Layer>::fail(__tree.error); }
    return ::taut::Layer::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct BigInteger {
  bool negative;
  std::string_view magnitude;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(2);
    __b.uint(1);
    __b.boolean(negative);
    __b.uint(2);
    __b.bytes(magnitude);
  }
  static constexpr ::taut::DecodeResult<::taut::BigInteger> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::BigInteger __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::BigInteger>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::BigInteger>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bool();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::BigInteger>::fail(__decoded_1.error); }
    __v.negative = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::BigInteger>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bytes();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::BigInteger>::fail(__decoded_2.error); }
    __v.magnitude = __decoded_2.value;
    return ::taut::DecodeResult<::taut::BigInteger>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::BigInteger> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::BigInteger::max_depth, ::taut::BigInteger::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::BigInteger>::fail(__tree.error); }
    return ::taut::BigInteger::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct ModelValue {
  ::taut::ValueKind kind;
  std::optional<std::string_view> text;
  std::optional<long long> integer;
  std::optional<std::string_view> real;
  std::optional<::taut::BigInteger> bigint;
  std::optional<bool> boolean;
  std::optional<std::string_view> target;
  std::optional<std::string_view> bytes;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(bytes.has_value() ? 8 : 7);
    __b.uint(1);
    __b.integer(static_cast<long long>(kind));
    __b.uint(2);
    if (text.has_value()) { __b.bytes((*text)); } else { __b.null_(); }
    __b.uint(3);
    if (integer.has_value()) { __b.integer((*integer)); } else { __b.null_(); }
    __b.uint(4);
    if (real.has_value()) { __b.bytes((*real)); } else { __b.null_(); }
    __b.uint(5);
    if (bigint.has_value()) { (*bigint).to_cbor(__b); } else { __b.null_(); }
    __b.uint(6);
    if (boolean.has_value()) { __b.boolean((*boolean)); } else { __b.null_(); }
    __b.uint(7);
    if (target.has_value()) { __b.bytes((*target)); } else { __b.null_(); }
    if (bytes.has_value()) { __b.uint(8); __b.bytes(*bytes); }
  }
  static constexpr ::taut::DecodeResult<::taut::ModelValue> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::ModelValue __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__field_1.error); }
    auto __decoded_1_wire = (*__field_1.value).try_int();
    if (!__decoded_1_wire) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__decoded_1_wire.error); }
    auto __decoded_1_enum = ::taut::try_ValueKind_from_wire(__decoded_1_wire.value);
    if (!__decoded_1_enum) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__decoded_1_enum.error); }
    __v.kind = __decoded_1_enum.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__field_2.error); }
    if (__field_2.value->is_null()) {
      __v.text = std::nullopt;
    } else {
      std::string_view __value_2{};
      auto __decoded_2 = (*__field_2.value).try_bytes();
      if (!__decoded_2) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__decoded_2.error); }
      __value_2 = __decoded_2.value;
      __v.text = __value_2;
    }
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__field_3.error); }
    if (__field_3.value->is_null()) {
      __v.integer = std::nullopt;
    } else {
      long long __value_3{};
      auto __decoded_3 = (*__field_3.value).try_int();
      if (!__decoded_3) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__decoded_3.error); }
      __value_3 = __decoded_3.value;
      __v.integer = __value_3;
    }
    auto __field_4 = __c.try_get(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__field_4.error); }
    if (__field_4.value->is_null()) {
      __v.real = std::nullopt;
    } else {
      std::string_view __value_4{};
      auto __decoded_4 = (*__field_4.value).try_bytes();
      if (!__decoded_4) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__decoded_4.error); }
      __value_4 = __decoded_4.value;
      __v.real = __value_4;
    }
    auto __field_5 = __c.try_get(5);
    if (!__field_5) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__field_5.error); }
    if (__field_5.value->is_null()) {
      __v.bigint = std::nullopt;
    } else {
      ::taut::BigInteger __value_5{};
      auto __decoded_5_msg = ::taut::BigInteger::try_from_cbor(*__field_5.value);
      if (!__decoded_5_msg) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__decoded_5_msg.error); }
      __value_5 = __decoded_5_msg.value;
      __v.bigint = __value_5;
    }
    auto __field_6 = __c.try_get(6);
    if (!__field_6) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__field_6.error); }
    if (__field_6.value->is_null()) {
      __v.boolean = std::nullopt;
    } else {
      bool __value_6{};
      auto __decoded_6 = (*__field_6.value).try_bool();
      if (!__decoded_6) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__decoded_6.error); }
      __value_6 = __decoded_6.value;
      __v.boolean = __value_6;
    }
    auto __field_7 = __c.try_get(7);
    if (!__field_7) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__field_7.error); }
    if (__field_7.value->is_null()) {
      __v.target = std::nullopt;
    } else {
      std::string_view __value_7{};
      auto __decoded_7 = (*__field_7.value).try_bytes();
      if (!__decoded_7) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__decoded_7.error); }
      __value_7 = __decoded_7.value;
      __v.target = __value_7;
    }
    auto __field_8 = __c.try_get_opt(8);
    if (!__field_8) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__field_8.error); }
    if (__field_8.value == nullptr) {
      __v.bytes = std::nullopt;
    } else {
      std::string_view __value_8{};
      auto __decoded_8 = (*__field_8.value).try_bytes();
      if (!__decoded_8) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__decoded_8.error); }
      __value_8 = __decoded_8.value;
      __v.bytes = __value_8;
    }
    return ::taut::DecodeResult<::taut::ModelValue>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::ModelValue> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::ModelValue::max_depth, ::taut::ModelValue::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::ModelValue>::fail(__tree.error); }
    return ::taut::ModelValue::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct ModelKey {
  ::taut::KeyKind kind;
  std::optional<bool> boolean;
  std::optional<::taut::BigInteger> integer;
  std::optional<std::string_view> real;
  std::optional<std::string_view> text;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(5);
    __b.uint(1);
    __b.integer(static_cast<long long>(kind));
    __b.uint(2);
    if (boolean.has_value()) { __b.boolean((*boolean)); } else { __b.null_(); }
    __b.uint(3);
    if (integer.has_value()) { (*integer).to_cbor(__b); } else { __b.null_(); }
    __b.uint(4);
    if (real.has_value()) { __b.bytes((*real)); } else { __b.null_(); }
    __b.uint(5);
    if (text.has_value()) { __b.bytes((*text)); } else { __b.null_(); }
  }
  static constexpr ::taut::DecodeResult<::taut::ModelKey> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::ModelKey __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__field_1.error); }
    auto __decoded_1_wire = (*__field_1.value).try_int();
    if (!__decoded_1_wire) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__decoded_1_wire.error); }
    auto __decoded_1_enum = ::taut::try_KeyKind_from_wire(__decoded_1_wire.value);
    if (!__decoded_1_enum) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__decoded_1_enum.error); }
    __v.kind = __decoded_1_enum.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__field_2.error); }
    if (__field_2.value->is_null()) {
      __v.boolean = std::nullopt;
    } else {
      bool __value_2{};
      auto __decoded_2 = (*__field_2.value).try_bool();
      if (!__decoded_2) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__decoded_2.error); }
      __value_2 = __decoded_2.value;
      __v.boolean = __value_2;
    }
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__field_3.error); }
    if (__field_3.value->is_null()) {
      __v.integer = std::nullopt;
    } else {
      ::taut::BigInteger __value_3{};
      auto __decoded_3_msg = ::taut::BigInteger::try_from_cbor(*__field_3.value);
      if (!__decoded_3_msg) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__decoded_3_msg.error); }
      __value_3 = __decoded_3_msg.value;
      __v.integer = __value_3;
    }
    auto __field_4 = __c.try_get(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__field_4.error); }
    if (__field_4.value->is_null()) {
      __v.real = std::nullopt;
    } else {
      std::string_view __value_4{};
      auto __decoded_4 = (*__field_4.value).try_bytes();
      if (!__decoded_4) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__decoded_4.error); }
      __value_4 = __decoded_4.value;
      __v.real = __value_4;
    }
    auto __field_5 = __c.try_get(5);
    if (!__field_5) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__field_5.error); }
    if (__field_5.value->is_null()) {
      __v.text = std::nullopt;
    } else {
      std::string_view __value_5{};
      auto __decoded_5 = (*__field_5.value).try_bytes();
      if (!__decoded_5) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__decoded_5.error); }
      __value_5 = __decoded_5.value;
      __v.text = __value_5;
    }
    return ::taut::DecodeResult<::taut::ModelKey>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::ModelKey> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::ModelKey::max_depth, ::taut::ModelKey::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::ModelKey>::fail(__tree.error); }
    return ::taut::ModelKey::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Root {
  std::string_view handle;
  std::vector<std::string_view> parents;
  std::string_view name;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(3);
    __b.uint(1);
    __b.bytes(handle);
    __b.uint(2);
    __b.array(parents.size());
    for (const auto& __x : parents) { __b.bytes(__x); }
    __b.uint(3);
    __b.bytes(name);
  }
  static constexpr ::taut::DecodeResult<::taut::Root> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Root __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Root>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Root>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Root>::fail(__decoded_1.error); }
    __v.handle = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Root>::fail(__field_2.error); }
    auto __decoded_2_arr = (*__field_2.value).try_array();
    if (!__decoded_2_arr) { return ::taut::DecodeResult<::taut::Root>::fail(__decoded_2_arr.error); }
    __v.parents.clear();
    for (const auto& __x : *__decoded_2_arr.value) {
      std::string_view __decoded_2_item{};
      auto __decoded_2_elem = (__x).try_bytes();
      if (!__decoded_2_elem) { return ::taut::DecodeResult<::taut::Root>::fail(__decoded_2_elem.error); }
      __decoded_2_item = __decoded_2_elem.value;
      __v.parents.push_back(__decoded_2_item);
    }
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::Root>::fail(__field_3.error); }
    auto __decoded_3 = (*__field_3.value).try_bytes();
    if (!__decoded_3) { return ::taut::DecodeResult<::taut::Root>::fail(__decoded_3.error); }
    __v.name = __decoded_3.value;
    return ::taut::DecodeResult<::taut::Root>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Root> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Root::max_depth, ::taut::Root::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Root>::fail(__tree.error); }
    return ::taut::Root::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Child {
  std::string_view handle;
  std::vector<std::string_view> parents;
  long long mode;
  std::vector<::taut::Layer> version;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(4);
    __b.uint(1);
    __b.bytes(handle);
    __b.uint(2);
    __b.array(parents.size());
    for (const auto& __x : parents) { __b.bytes(__x); }
    __b.uint(3);
    __b.integer(mode);
    __b.uint(4);
    __b.array(version.size());
    for (const auto& __x : version) { __x.to_cbor(__b); }
  }
  static constexpr ::taut::DecodeResult<::taut::Child> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Child __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Child>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Child>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Child>::fail(__decoded_1.error); }
    __v.handle = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Child>::fail(__field_2.error); }
    auto __decoded_2_arr = (*__field_2.value).try_array();
    if (!__decoded_2_arr) { return ::taut::DecodeResult<::taut::Child>::fail(__decoded_2_arr.error); }
    __v.parents.clear();
    for (const auto& __x : *__decoded_2_arr.value) {
      std::string_view __decoded_2_item{};
      auto __decoded_2_elem = (__x).try_bytes();
      if (!__decoded_2_elem) { return ::taut::DecodeResult<::taut::Child>::fail(__decoded_2_elem.error); }
      __decoded_2_item = __decoded_2_elem.value;
      __v.parents.push_back(__decoded_2_item);
    }
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::Child>::fail(__field_3.error); }
    auto __decoded_3 = (*__field_3.value).try_int();
    if (!__decoded_3) { return ::taut::DecodeResult<::taut::Child>::fail(__decoded_3.error); }
    __v.mode = __decoded_3.value;
    auto __field_4 = __c.try_get(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::Child>::fail(__field_4.error); }
    auto __decoded_4_arr = (*__field_4.value).try_array();
    if (!__decoded_4_arr) { return ::taut::DecodeResult<::taut::Child>::fail(__decoded_4_arr.error); }
    __v.version.clear();
    for (const auto& __x : *__decoded_4_arr.value) {
      ::taut::Layer __decoded_4_item{};
      auto __decoded_4_elem_msg = ::taut::Layer::try_from_cbor(__x);
      if (!__decoded_4_elem_msg) { return ::taut::DecodeResult<::taut::Child>::fail(__decoded_4_elem_msg.error); }
      __decoded_4_item = __decoded_4_elem_msg.value;
      __v.version.push_back(__decoded_4_item);
    }
    return ::taut::DecodeResult<::taut::Child>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Child> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Child::max_depth, ::taut::Child::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Child>::fail(__tree.error); }
    return ::taut::Child::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Close {
  std::string_view handle;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(1);
    __b.uint(1);
    __b.bytes(handle);
  }
  static constexpr ::taut::DecodeResult<::taut::Close> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Close __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Close>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Close>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Close>::fail(__decoded_1.error); }
    __v.handle = __decoded_1.value;
    return ::taut::DecodeResult<::taut::Close>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Close> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Close::max_depth, ::taut::Close::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Close>::fail(__tree.error); }
    return ::taut::Close::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Begin {
  std::string_view handle;
  std::vector<::taut::Layer> version;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(2);
    __b.uint(1);
    __b.bytes(handle);
    __b.uint(2);
    __b.array(version.size());
    for (const auto& __x : version) { __x.to_cbor(__b); }
  }
  static constexpr ::taut::DecodeResult<::taut::Begin> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Begin __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Begin>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Begin>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Begin>::fail(__decoded_1.error); }
    __v.handle = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Begin>::fail(__field_2.error); }
    auto __decoded_2_arr = (*__field_2.value).try_array();
    if (!__decoded_2_arr) { return ::taut::DecodeResult<::taut::Begin>::fail(__decoded_2_arr.error); }
    __v.version.clear();
    for (const auto& __x : *__decoded_2_arr.value) {
      ::taut::Layer __decoded_2_item{};
      auto __decoded_2_elem_msg = ::taut::Layer::try_from_cbor(__x);
      if (!__decoded_2_elem_msg) { return ::taut::DecodeResult<::taut::Begin>::fail(__decoded_2_elem_msg.error); }
      __decoded_2_item = __decoded_2_elem_msg.value;
      __v.version.push_back(__decoded_2_item);
    }
    return ::taut::DecodeResult<::taut::Begin>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Begin> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Begin::max_depth, ::taut::Begin::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Begin>::fail(__tree.error); }
    return ::taut::Begin::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Create {
  std::string_view instance;
  std::string_view concept_id;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(2);
    __b.uint(1);
    __b.bytes(instance);
    __b.uint(2);
    __b.bytes(concept_id);
  }
  static constexpr ::taut::DecodeResult<::taut::Create> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Create __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Create>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Create>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Create>::fail(__decoded_1.error); }
    __v.instance = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Create>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bytes();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::Create>::fail(__decoded_2.error); }
    __v.concept_id = __decoded_2.value;
    return ::taut::DecodeResult<::taut::Create>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Create> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Create::max_depth, ::taut::Create::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Create>::fail(__tree.error); }
    return ::taut::Create::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct PlacementToken {
  ::taut::BigIntValue rank;
  std::string_view origin;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(2);
    __b.uint(1);
    __b.bigint(rank);
    __b.uint(2);
    __b.bytes(origin);
  }
  static constexpr ::taut::DecodeResult<::taut::PlacementToken> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::PlacementToken __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::PlacementToken>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::PlacementToken>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bigint();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::PlacementToken>::fail(__decoded_1.error); }
    __v.rank = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::PlacementToken>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bytes();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::PlacementToken>::fail(__decoded_2.error); }
    __v.origin = __decoded_2.value;
    return ::taut::DecodeResult<::taut::PlacementToken>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::PlacementToken> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::PlacementToken::max_depth, ::taut::PlacementToken::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::PlacementToken>::fail(__tree.error); }
    return ::taut::PlacementToken::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Set {
  std::string_view instance;
  std::string_view property;
  ::taut::ModelKey key;
  ::taut::ModelValue value;
  std::optional<::taut::PlacementToken> incarnation;
  std::optional<::taut::PlacementToken> placement;
  std::optional<std::string_view> repeat_recipe;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(7);
    __b.uint(1);
    __b.bytes(instance);
    __b.uint(2);
    __b.bytes(property);
    __b.uint(3);
    key.to_cbor(__b);
    __b.uint(4);
    value.to_cbor(__b);
    __b.uint(5);
    if (incarnation.has_value()) { (*incarnation).to_cbor(__b); } else { __b.null_(); }
    __b.uint(6);
    if (placement.has_value()) { (*placement).to_cbor(__b); } else { __b.null_(); }
    __b.uint(7);
    if (repeat_recipe.has_value()) { __b.bytes((*repeat_recipe)); } else { __b.null_(); }
  }
  static constexpr ::taut::DecodeResult<::taut::Set> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Set __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Set>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Set>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Set>::fail(__decoded_1.error); }
    __v.instance = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Set>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bytes();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::Set>::fail(__decoded_2.error); }
    __v.property = __decoded_2.value;
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::Set>::fail(__field_3.error); }
    auto __decoded_3_msg = ::taut::ModelKey::try_from_cbor(*__field_3.value);
    if (!__decoded_3_msg) { return ::taut::DecodeResult<::taut::Set>::fail(__decoded_3_msg.error); }
    __v.key = __decoded_3_msg.value;
    auto __field_4 = __c.try_get(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::Set>::fail(__field_4.error); }
    auto __decoded_4_msg = ::taut::ModelValue::try_from_cbor(*__field_4.value);
    if (!__decoded_4_msg) { return ::taut::DecodeResult<::taut::Set>::fail(__decoded_4_msg.error); }
    __v.value = __decoded_4_msg.value;
    auto __field_5 = __c.try_get_opt(5);
    if (!__field_5) { return ::taut::DecodeResult<::taut::Set>::fail(__field_5.error); }
    if (__field_5.value == nullptr || __field_5.value->is_null()) {
      __v.incarnation = std::nullopt;
    } else {
      ::taut::PlacementToken __value_5{};
      auto __decoded_5_msg = ::taut::PlacementToken::try_from_cbor(*__field_5.value);
      if (!__decoded_5_msg) { return ::taut::DecodeResult<::taut::Set>::fail(__decoded_5_msg.error); }
      __value_5 = __decoded_5_msg.value;
      __v.incarnation = __value_5;
    }
    auto __field_6 = __c.try_get_opt(6);
    if (!__field_6) { return ::taut::DecodeResult<::taut::Set>::fail(__field_6.error); }
    if (__field_6.value == nullptr || __field_6.value->is_null()) {
      __v.placement = std::nullopt;
    } else {
      ::taut::PlacementToken __value_6{};
      auto __decoded_6_msg = ::taut::PlacementToken::try_from_cbor(*__field_6.value);
      if (!__decoded_6_msg) { return ::taut::DecodeResult<::taut::Set>::fail(__decoded_6_msg.error); }
      __value_6 = __decoded_6_msg.value;
      __v.placement = __value_6;
    }
    auto __field_7 = __c.try_get_opt(7);
    if (!__field_7) { return ::taut::DecodeResult<::taut::Set>::fail(__field_7.error); }
    if (__field_7.value == nullptr || __field_7.value->is_null()) {
      __v.repeat_recipe = std::nullopt;
    } else {
      std::string_view __value_7{};
      auto __decoded_7 = (*__field_7.value).try_bytes();
      if (!__decoded_7) { return ::taut::DecodeResult<::taut::Set>::fail(__decoded_7.error); }
      __value_7 = __decoded_7.value;
      __v.repeat_recipe = __value_7;
    }
    return ::taut::DecodeResult<::taut::Set>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Set> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Set::max_depth, ::taut::Set::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Set>::fail(__tree.error); }
    return ::taut::Set::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Remove {
  std::string_view instance;
  std::string_view property;
  ::taut::ModelKey key;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(3);
    __b.uint(1);
    __b.bytes(instance);
    __b.uint(2);
    __b.bytes(property);
    __b.uint(3);
    key.to_cbor(__b);
  }
  static constexpr ::taut::DecodeResult<::taut::Remove> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Remove __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Remove>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Remove>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Remove>::fail(__decoded_1.error); }
    __v.instance = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Remove>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bytes();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::Remove>::fail(__decoded_2.error); }
    __v.property = __decoded_2.value;
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::Remove>::fail(__field_3.error); }
    auto __decoded_3_msg = ::taut::ModelKey::try_from_cbor(*__field_3.value);
    if (!__decoded_3_msg) { return ::taut::DecodeResult<::taut::Remove>::fail(__decoded_3_msg.error); }
    __v.key = __decoded_3_msg.value;
    return ::taut::DecodeResult<::taut::Remove>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Remove> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Remove::max_depth, ::taut::Remove::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Remove>::fail(__tree.error); }
    return ::taut::Remove::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct SetStore {
  std::string_view property;
  ::taut::ModelKey key;
  ::taut::ModelValue value;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(3);
    __b.uint(1);
    __b.bytes(property);
    __b.uint(2);
    key.to_cbor(__b);
    __b.uint(3);
    value.to_cbor(__b);
  }
  static constexpr ::taut::DecodeResult<::taut::SetStore> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::SetStore __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::SetStore>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::SetStore>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::SetStore>::fail(__decoded_1.error); }
    __v.property = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::SetStore>::fail(__field_2.error); }
    auto __decoded_2_msg = ::taut::ModelKey::try_from_cbor(*__field_2.value);
    if (!__decoded_2_msg) { return ::taut::DecodeResult<::taut::SetStore>::fail(__decoded_2_msg.error); }
    __v.key = __decoded_2_msg.value;
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::SetStore>::fail(__field_3.error); }
    auto __decoded_3_msg = ::taut::ModelValue::try_from_cbor(*__field_3.value);
    if (!__decoded_3_msg) { return ::taut::DecodeResult<::taut::SetStore>::fail(__decoded_3_msg.error); }
    __v.value = __decoded_3_msg.value;
    return ::taut::DecodeResult<::taut::SetStore>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::SetStore> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::SetStore::max_depth, ::taut::SetStore::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::SetStore>::fail(__tree.error); }
    return ::taut::SetStore::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Merge {
  std::string_view source;
  std::string_view destination;
  std::vector<::taut::Layer> source_version;
  std::vector<::taut::Layer> destination_version;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(4);
    __b.uint(1);
    __b.bytes(source);
    __b.uint(2);
    __b.bytes(destination);
    __b.uint(3);
    __b.array(source_version.size());
    for (const auto& __x : source_version) { __x.to_cbor(__b); }
    __b.uint(4);
    __b.array(destination_version.size());
    for (const auto& __x : destination_version) { __x.to_cbor(__b); }
  }
  static constexpr ::taut::DecodeResult<::taut::Merge> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Merge __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Merge>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Merge>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Merge>::fail(__decoded_1.error); }
    __v.source = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Merge>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bytes();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::Merge>::fail(__decoded_2.error); }
    __v.destination = __decoded_2.value;
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::Merge>::fail(__field_3.error); }
    auto __decoded_3_arr = (*__field_3.value).try_array();
    if (!__decoded_3_arr) { return ::taut::DecodeResult<::taut::Merge>::fail(__decoded_3_arr.error); }
    __v.source_version.clear();
    for (const auto& __x : *__decoded_3_arr.value) {
      ::taut::Layer __decoded_3_item{};
      auto __decoded_3_elem_msg = ::taut::Layer::try_from_cbor(__x);
      if (!__decoded_3_elem_msg) { return ::taut::DecodeResult<::taut::Merge>::fail(__decoded_3_elem_msg.error); }
      __decoded_3_item = __decoded_3_elem_msg.value;
      __v.source_version.push_back(__decoded_3_item);
    }
    auto __field_4 = __c.try_get(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::Merge>::fail(__field_4.error); }
    auto __decoded_4_arr = (*__field_4.value).try_array();
    if (!__decoded_4_arr) { return ::taut::DecodeResult<::taut::Merge>::fail(__decoded_4_arr.error); }
    __v.destination_version.clear();
    for (const auto& __x : *__decoded_4_arr.value) {
      ::taut::Layer __decoded_4_item{};
      auto __decoded_4_elem_msg = ::taut::Layer::try_from_cbor(__x);
      if (!__decoded_4_elem_msg) { return ::taut::DecodeResult<::taut::Merge>::fail(__decoded_4_elem_msg.error); }
      __decoded_4_item = __decoded_4_elem_msg.value;
      __v.destination_version.push_back(__decoded_4_item);
    }
    return ::taut::DecodeResult<::taut::Merge>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Merge> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Merge::max_depth, ::taut::Merge::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Merge>::fail(__tree.error); }
    return ::taut::Merge::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Record {
  ::taut::RecordKind kind;
  std::optional<::taut::Root> root;
  std::optional<::taut::Child> child;
  std::optional<::taut::Close> close;
  std::optional<::taut::Begin> begin;
  std::optional<::taut::Create> create;
  std::optional<::taut::Set> set;
  std::optional<::taut::Remove> remove;
  std::optional<::taut::SetStore> set_store;
  std::optional<::taut::Merge> merge;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(10);
    __b.uint(1);
    __b.integer(static_cast<long long>(kind));
    __b.uint(2);
    if (root.has_value()) { (*root).to_cbor(__b); } else { __b.null_(); }
    __b.uint(3);
    if (child.has_value()) { (*child).to_cbor(__b); } else { __b.null_(); }
    __b.uint(4);
    if (close.has_value()) { (*close).to_cbor(__b); } else { __b.null_(); }
    __b.uint(5);
    if (begin.has_value()) { (*begin).to_cbor(__b); } else { __b.null_(); }
    __b.uint(6);
    if (create.has_value()) { (*create).to_cbor(__b); } else { __b.null_(); }
    __b.uint(7);
    if (set.has_value()) { (*set).to_cbor(__b); } else { __b.null_(); }
    __b.uint(8);
    if (remove.has_value()) { (*remove).to_cbor(__b); } else { __b.null_(); }
    __b.uint(9);
    if (set_store.has_value()) { (*set_store).to_cbor(__b); } else { __b.null_(); }
    __b.uint(10);
    if (merge.has_value()) { (*merge).to_cbor(__b); } else { __b.null_(); }
  }
  static constexpr ::taut::DecodeResult<::taut::Record> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Record __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Record>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Record>::fail(__field_1.error); }
    auto __decoded_1_wire = (*__field_1.value).try_int();
    if (!__decoded_1_wire) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_1_wire.error); }
    auto __decoded_1_enum = ::taut::try_RecordKind_from_wire(__decoded_1_wire.value);
    if (!__decoded_1_enum) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_1_enum.error); }
    __v.kind = __decoded_1_enum.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Record>::fail(__field_2.error); }
    if (__field_2.value->is_null()) {
      __v.root = std::nullopt;
    } else {
      ::taut::Root __value_2{};
      auto __decoded_2_msg = ::taut::Root::try_from_cbor(*__field_2.value);
      if (!__decoded_2_msg) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_2_msg.error); }
      __value_2 = __decoded_2_msg.value;
      __v.root = __value_2;
    }
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::Record>::fail(__field_3.error); }
    if (__field_3.value->is_null()) {
      __v.child = std::nullopt;
    } else {
      ::taut::Child __value_3{};
      auto __decoded_3_msg = ::taut::Child::try_from_cbor(*__field_3.value);
      if (!__decoded_3_msg) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_3_msg.error); }
      __value_3 = __decoded_3_msg.value;
      __v.child = __value_3;
    }
    auto __field_4 = __c.try_get(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::Record>::fail(__field_4.error); }
    if (__field_4.value->is_null()) {
      __v.close = std::nullopt;
    } else {
      ::taut::Close __value_4{};
      auto __decoded_4_msg = ::taut::Close::try_from_cbor(*__field_4.value);
      if (!__decoded_4_msg) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_4_msg.error); }
      __value_4 = __decoded_4_msg.value;
      __v.close = __value_4;
    }
    auto __field_5 = __c.try_get(5);
    if (!__field_5) { return ::taut::DecodeResult<::taut::Record>::fail(__field_5.error); }
    if (__field_5.value->is_null()) {
      __v.begin = std::nullopt;
    } else {
      ::taut::Begin __value_5{};
      auto __decoded_5_msg = ::taut::Begin::try_from_cbor(*__field_5.value);
      if (!__decoded_5_msg) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_5_msg.error); }
      __value_5 = __decoded_5_msg.value;
      __v.begin = __value_5;
    }
    auto __field_6 = __c.try_get(6);
    if (!__field_6) { return ::taut::DecodeResult<::taut::Record>::fail(__field_6.error); }
    if (__field_6.value->is_null()) {
      __v.create = std::nullopt;
    } else {
      ::taut::Create __value_6{};
      auto __decoded_6_msg = ::taut::Create::try_from_cbor(*__field_6.value);
      if (!__decoded_6_msg) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_6_msg.error); }
      __value_6 = __decoded_6_msg.value;
      __v.create = __value_6;
    }
    auto __field_7 = __c.try_get(7);
    if (!__field_7) { return ::taut::DecodeResult<::taut::Record>::fail(__field_7.error); }
    if (__field_7.value->is_null()) {
      __v.set = std::nullopt;
    } else {
      ::taut::Set __value_7{};
      auto __decoded_7_msg = ::taut::Set::try_from_cbor(*__field_7.value);
      if (!__decoded_7_msg) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_7_msg.error); }
      __value_7 = __decoded_7_msg.value;
      __v.set = __value_7;
    }
    auto __field_8 = __c.try_get(8);
    if (!__field_8) { return ::taut::DecodeResult<::taut::Record>::fail(__field_8.error); }
    if (__field_8.value->is_null()) {
      __v.remove = std::nullopt;
    } else {
      ::taut::Remove __value_8{};
      auto __decoded_8_msg = ::taut::Remove::try_from_cbor(*__field_8.value);
      if (!__decoded_8_msg) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_8_msg.error); }
      __value_8 = __decoded_8_msg.value;
      __v.remove = __value_8;
    }
    auto __field_9 = __c.try_get(9);
    if (!__field_9) { return ::taut::DecodeResult<::taut::Record>::fail(__field_9.error); }
    if (__field_9.value->is_null()) {
      __v.set_store = std::nullopt;
    } else {
      ::taut::SetStore __value_9{};
      auto __decoded_9_msg = ::taut::SetStore::try_from_cbor(*__field_9.value);
      if (!__decoded_9_msg) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_9_msg.error); }
      __value_9 = __decoded_9_msg.value;
      __v.set_store = __value_9;
    }
    auto __field_10 = __c.try_get(10);
    if (!__field_10) { return ::taut::DecodeResult<::taut::Record>::fail(__field_10.error); }
    if (__field_10.value->is_null()) {
      __v.merge = std::nullopt;
    } else {
      ::taut::Merge __value_10{};
      auto __decoded_10_msg = ::taut::Merge::try_from_cbor(*__field_10.value);
      if (!__decoded_10_msg) { return ::taut::DecodeResult<::taut::Record>::fail(__decoded_10_msg.error); }
      __value_10 = __decoded_10_msg.value;
      __v.merge = __value_10;
    }
    return ::taut::DecodeResult<::taut::Record>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Record> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Record::max_depth, ::taut::Record::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Record>::fail(__tree.error); }
    return ::taut::Record::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct Decision {
  ::taut::BigIntValue operation;
  bool effective;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(2);
    __b.uint(1);
    __b.bigint(operation);
    __b.uint(2);
    __b.boolean(effective);
  }
  static constexpr ::taut::DecodeResult<::taut::Decision> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::Decision __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::Decision>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::Decision>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bigint();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::Decision>::fail(__decoded_1.error); }
    __v.operation = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::Decision>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bool();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::Decision>::fail(__decoded_2.error); }
    __v.effective = __decoded_2.value;
    return ::taut::DecodeResult<::taut::Decision>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::Decision> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::Decision::max_depth, ::taut::Decision::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::Decision>::fail(__tree.error); }
    return ::taut::Decision::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct BindingSource {
  std::string_view instance;
  std::string_view property;
  ::taut::ModelKey key;
  ::taut::Layer supplied_by;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(4);
    __b.uint(1);
    __b.bytes(instance);
    __b.uint(2);
    __b.bytes(property);
    __b.uint(3);
    key.to_cbor(__b);
    __b.uint(4);
    supplied_by.to_cbor(__b);
  }
  static constexpr ::taut::DecodeResult<::taut::BindingSource> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::BindingSource __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__field_1.error); }
    auto __decoded_1 = (*__field_1.value).try_bytes();
    if (!__decoded_1) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__decoded_1.error); }
    __v.instance = __decoded_1.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bytes();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__decoded_2.error); }
    __v.property = __decoded_2.value;
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__field_3.error); }
    auto __decoded_3_msg = ::taut::ModelKey::try_from_cbor(*__field_3.value);
    if (!__decoded_3_msg) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__decoded_3_msg.error); }
    __v.key = __decoded_3_msg.value;
    auto __field_4 = __c.try_get(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__field_4.error); }
    auto __decoded_4_msg = ::taut::Layer::try_from_cbor(*__field_4.value);
    if (!__decoded_4_msg) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__decoded_4_msg.error); }
    __v.supplied_by = __decoded_4_msg.value;
    return ::taut::DecodeResult<::taut::BindingSource>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::BindingSource> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::BindingSource::max_depth, ::taut::BindingSource::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::BindingSource>::fail(__tree.error); }
    return ::taut::BindingSource::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct ActivationEntry {
  ::taut::ModelKey key;
  ::taut::PlacementToken incarnation;
  ::taut::PlacementToken placement;
  std::optional<std::string_view> repeat_recipe;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(repeat_recipe.has_value() ? 4 : 3);
    __b.uint(1);
    key.to_cbor(__b);
    __b.uint(2);
    incarnation.to_cbor(__b);
    __b.uint(3);
    placement.to_cbor(__b);
    if (repeat_recipe.has_value()) { __b.uint(4); __b.bytes(*repeat_recipe); }
  }
  static constexpr ::taut::DecodeResult<::taut::ActivationEntry> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::ActivationEntry __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__field_1.error); }
    auto __decoded_1_msg = ::taut::ModelKey::try_from_cbor(*__field_1.value);
    if (!__decoded_1_msg) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__decoded_1_msg.error); }
    __v.key = __decoded_1_msg.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__field_2.error); }
    auto __decoded_2_msg = ::taut::PlacementToken::try_from_cbor(*__field_2.value);
    if (!__decoded_2_msg) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__decoded_2_msg.error); }
    __v.incarnation = __decoded_2_msg.value;
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__field_3.error); }
    auto __decoded_3_msg = ::taut::PlacementToken::try_from_cbor(*__field_3.value);
    if (!__decoded_3_msg) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__decoded_3_msg.error); }
    __v.placement = __decoded_3_msg.value;
    auto __field_4 = __c.try_get_opt(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__field_4.error); }
    if (__field_4.value == nullptr) {
      __v.repeat_recipe = std::nullopt;
    } else {
      std::string_view __value_4{};
      auto __decoded_4 = (*__field_4.value).try_bytes();
      if (!__decoded_4) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__decoded_4.error); }
      __value_4 = __decoded_4.value;
      __v.repeat_recipe = __value_4;
    }
    return ::taut::DecodeResult<::taut::ActivationEntry>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::ActivationEntry> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::ActivationEntry::max_depth, ::taut::ActivationEntry::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::ActivationEntry>::fail(__tree.error); }
    return ::taut::ActivationEntry::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct MapActivation {
  ::taut::Layer owner;
  std::string_view scope;
  std::vector<::taut::Layer> before;
  std::string_view instance;
  std::string_view concept_id;
  std::string_view definition;
  std::string_view property;
  std::vector<::taut::BindingSource> binding_sources;
  std::vector<::taut::ActivationEntry> entries;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(9);
    __b.uint(1);
    owner.to_cbor(__b);
    __b.uint(2);
    __b.bytes(scope);
    __b.uint(3);
    __b.array(before.size());
    for (const auto& __x : before) { __x.to_cbor(__b); }
    __b.uint(4);
    __b.bytes(instance);
    __b.uint(5);
    __b.bytes(concept_id);
    __b.uint(6);
    __b.bytes(definition);
    __b.uint(7);
    __b.bytes(property);
    __b.uint(8);
    __b.array(binding_sources.size());
    for (const auto& __x : binding_sources) { __x.to_cbor(__b); }
    __b.uint(9);
    __b.array(entries.size());
    for (const auto& __x : entries) { __x.to_cbor(__b); }
  }
  static constexpr ::taut::DecodeResult<::taut::MapActivation> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::MapActivation __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__field_1.error); }
    auto __decoded_1_msg = ::taut::Layer::try_from_cbor(*__field_1.value);
    if (!__decoded_1_msg) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_1_msg.error); }
    __v.owner = __decoded_1_msg.value;
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bytes();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_2.error); }
    __v.scope = __decoded_2.value;
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__field_3.error); }
    auto __decoded_3_arr = (*__field_3.value).try_array();
    if (!__decoded_3_arr) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_3_arr.error); }
    __v.before.clear();
    for (const auto& __x : *__decoded_3_arr.value) {
      ::taut::Layer __decoded_3_item{};
      auto __decoded_3_elem_msg = ::taut::Layer::try_from_cbor(__x);
      if (!__decoded_3_elem_msg) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_3_elem_msg.error); }
      __decoded_3_item = __decoded_3_elem_msg.value;
      __v.before.push_back(__decoded_3_item);
    }
    auto __field_4 = __c.try_get(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__field_4.error); }
    auto __decoded_4 = (*__field_4.value).try_bytes();
    if (!__decoded_4) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_4.error); }
    __v.instance = __decoded_4.value;
    auto __field_5 = __c.try_get(5);
    if (!__field_5) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__field_5.error); }
    auto __decoded_5 = (*__field_5.value).try_bytes();
    if (!__decoded_5) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_5.error); }
    __v.concept_id = __decoded_5.value;
    auto __field_6 = __c.try_get(6);
    if (!__field_6) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__field_6.error); }
    auto __decoded_6 = (*__field_6.value).try_bytes();
    if (!__decoded_6) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_6.error); }
    __v.definition = __decoded_6.value;
    auto __field_7 = __c.try_get(7);
    if (!__field_7) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__field_7.error); }
    auto __decoded_7 = (*__field_7.value).try_bytes();
    if (!__decoded_7) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_7.error); }
    __v.property = __decoded_7.value;
    auto __field_8 = __c.try_get(8);
    if (!__field_8) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__field_8.error); }
    auto __decoded_8_arr = (*__field_8.value).try_array();
    if (!__decoded_8_arr) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_8_arr.error); }
    __v.binding_sources.clear();
    for (const auto& __x : *__decoded_8_arr.value) {
      ::taut::BindingSource __decoded_8_item{};
      auto __decoded_8_elem_msg = ::taut::BindingSource::try_from_cbor(__x);
      if (!__decoded_8_elem_msg) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_8_elem_msg.error); }
      __decoded_8_item = __decoded_8_elem_msg.value;
      __v.binding_sources.push_back(__decoded_8_item);
    }
    auto __field_9 = __c.try_get(9);
    if (!__field_9) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__field_9.error); }
    auto __decoded_9_arr = (*__field_9.value).try_array();
    if (!__decoded_9_arr) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_9_arr.error); }
    __v.entries.clear();
    for (const auto& __x : *__decoded_9_arr.value) {
      ::taut::ActivationEntry __decoded_9_item{};
      auto __decoded_9_elem_msg = ::taut::ActivationEntry::try_from_cbor(__x);
      if (!__decoded_9_elem_msg) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__decoded_9_elem_msg.error); }
      __decoded_9_item = __decoded_9_elem_msg.value;
      __v.entries.push_back(__decoded_9_item);
    }
    return ::taut::DecodeResult<::taut::MapActivation>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::MapActivation> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::MapActivation::max_depth, ::taut::MapActivation::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::MapActivation>::fail(__tree.error); }
    return ::taut::MapActivation::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

struct CommitBody {
  std::optional<::taut::BigIntValue> change;
  ::taut::BigIntValue after_change;
  std::vector<::taut::Decision> decisions;
  std::vector<std::string_view> creations;
  std::vector<::taut::MapActivation> map_activations;
  static constexpr std::size_t max_depth = 32;
  static constexpr std::optional<std::size_t> max_encoded_len = std::nullopt;
  constexpr void to_cbor(::taut::Buf& __b) const {
    __b.map(5);
    __b.uint(1);
    if (change.has_value()) { __b.bigint((*change)); } else { __b.null_(); }
    __b.uint(2);
    __b.bigint(after_change);
    __b.uint(3);
    __b.array(decisions.size());
    for (const auto& __x : decisions) { __x.to_cbor(__b); }
    __b.uint(4);
    __b.array(creations.size());
    for (const auto& __x : creations) { __b.bytes(__x); }
    __b.uint(5);
    __b.array(map_activations.size());
    for (const auto& __x : map_activations) { __x.to_cbor(__b); }
  }
  static constexpr ::taut::DecodeResult<::taut::CommitBody> try_from_cbor(const ::taut::Cbor& __c) {
    ::taut::CommitBody __v{};
    auto __map = __c.try_map();  // a message is a map, even one with no fields
    if (!__map) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__map.error); }
    auto __field_1 = __c.try_get(1);
    if (!__field_1) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__field_1.error); }
    if (__field_1.value->is_null()) {
      __v.change = std::nullopt;
    } else {
      ::taut::BigIntValue __value_1{};
      auto __decoded_1 = (*__field_1.value).try_bigint();
      if (!__decoded_1) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__decoded_1.error); }
      __value_1 = __decoded_1.value;
      __v.change = __value_1;
    }
    auto __field_2 = __c.try_get(2);
    if (!__field_2) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__field_2.error); }
    auto __decoded_2 = (*__field_2.value).try_bigint();
    if (!__decoded_2) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__decoded_2.error); }
    __v.after_change = __decoded_2.value;
    auto __field_3 = __c.try_get(3);
    if (!__field_3) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__field_3.error); }
    auto __decoded_3_arr = (*__field_3.value).try_array();
    if (!__decoded_3_arr) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__decoded_3_arr.error); }
    __v.decisions.clear();
    for (const auto& __x : *__decoded_3_arr.value) {
      ::taut::Decision __decoded_3_item{};
      auto __decoded_3_elem_msg = ::taut::Decision::try_from_cbor(__x);
      if (!__decoded_3_elem_msg) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__decoded_3_elem_msg.error); }
      __decoded_3_item = __decoded_3_elem_msg.value;
      __v.decisions.push_back(__decoded_3_item);
    }
    auto __field_4 = __c.try_get(4);
    if (!__field_4) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__field_4.error); }
    auto __decoded_4_arr = (*__field_4.value).try_array();
    if (!__decoded_4_arr) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__decoded_4_arr.error); }
    __v.creations.clear();
    for (const auto& __x : *__decoded_4_arr.value) {
      std::string_view __decoded_4_item{};
      auto __decoded_4_elem = (__x).try_bytes();
      if (!__decoded_4_elem) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__decoded_4_elem.error); }
      __decoded_4_item = __decoded_4_elem.value;
      __v.creations.push_back(__decoded_4_item);
    }
    auto __field_5 = __c.try_get(5);
    if (!__field_5) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__field_5.error); }
    auto __decoded_5_arr = (*__field_5.value).try_array();
    if (!__decoded_5_arr) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__decoded_5_arr.error); }
    __v.map_activations.clear();
    for (const auto& __x : *__decoded_5_arr.value) {
      ::taut::MapActivation __decoded_5_item{};
      auto __decoded_5_elem_msg = ::taut::MapActivation::try_from_cbor(__x);
      if (!__decoded_5_elem_msg) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__decoded_5_elem_msg.error); }
      __decoded_5_item = __decoded_5_elem_msg.value;
      __v.map_activations.push_back(__decoded_5_item);
    }
    return ::taut::DecodeResult<::taut::CommitBody>::success(__v);
  }
  static constexpr ::taut::DecodeResult<::taut::CommitBody> try_decode(std::string_view __data) {
    auto __tree = ::taut::try_decode(__data, ::taut::CommitBody::max_depth, ::taut::CommitBody::max_encoded_len);
    if (!__tree) { return ::taut::DecodeResult<::taut::CommitBody>::fail(__tree.error); }
    return ::taut::CommitBody::try_from_cbor(__tree.value);
  }
  static const ::taut::MessageDescriptor& descriptor() noexcept;
  static const ::taut::SchemaBinding& taut_binding() noexcept;
};

namespace taut_meta_90767cbe16adbefd {
const EnumDescriptor& enum_ValueKind() noexcept;
const EnumDescriptor& enum_KeyKind() noexcept;
const EnumDescriptor& enum_RecordKind() noexcept;
const MessageDescriptor& message_Layer() noexcept;
const SchemaBinding& binding_Layer() noexcept;
const MessageDescriptor& message_BigInteger() noexcept;
const SchemaBinding& binding_BigInteger() noexcept;
const MessageDescriptor& message_ModelValue() noexcept;
const SchemaBinding& binding_ModelValue() noexcept;
const MessageDescriptor& message_ModelKey() noexcept;
const SchemaBinding& binding_ModelKey() noexcept;
const MessageDescriptor& message_Root() noexcept;
const SchemaBinding& binding_Root() noexcept;
const MessageDescriptor& message_Child() noexcept;
const SchemaBinding& binding_Child() noexcept;
const MessageDescriptor& message_Close() noexcept;
const SchemaBinding& binding_Close() noexcept;
const MessageDescriptor& message_Begin() noexcept;
const SchemaBinding& binding_Begin() noexcept;
const MessageDescriptor& message_Create() noexcept;
const SchemaBinding& binding_Create() noexcept;
const MessageDescriptor& message_PlacementToken() noexcept;
const SchemaBinding& binding_PlacementToken() noexcept;
const MessageDescriptor& message_Set() noexcept;
const SchemaBinding& binding_Set() noexcept;
const MessageDescriptor& message_Remove() noexcept;
const SchemaBinding& binding_Remove() noexcept;
const MessageDescriptor& message_SetStore() noexcept;
const SchemaBinding& binding_SetStore() noexcept;
const MessageDescriptor& message_Merge() noexcept;
const SchemaBinding& binding_Merge() noexcept;
const MessageDescriptor& message_Record() noexcept;
const SchemaBinding& binding_Record() noexcept;
const MessageDescriptor& message_Decision() noexcept;
const SchemaBinding& binding_Decision() noexcept;
const MessageDescriptor& message_BindingSource() noexcept;
const SchemaBinding& binding_BindingSource() noexcept;
const MessageDescriptor& message_ActivationEntry() noexcept;
const SchemaBinding& binding_ActivationEntry() noexcept;
const MessageDescriptor& message_MapActivation() noexcept;
const SchemaBinding& binding_MapActivation() noexcept;
const MessageDescriptor& message_CommitBody() noexcept;
const SchemaBinding& binding_CommitBody() noexcept;
const SchemaDescriptor& schema() noexcept;
inline constexpr EnumMemberDescriptor table_1[] = {{std::string_view("bigint", 6),3LL,{}}, {std::string_view("boolean", 7),4LL,{}}, {std::string_view("bytes", 5),7LL,{}}, {std::string_view("integer", 7),1LL,{}}, {std::string_view("null_value", 10),5LL,{}}, {std::string_view("real", 4),2LL,{}}, {std::string_view("reference", 9),6LL,{}}, {std::string_view("text", 4),0LL,{}}};
inline const EnumDescriptor& enum_ValueKind() noexcept { static constexpr EnumDescriptor value{std::string_view("ValueKind", 9),std::string_view("schema_002a9b145f908626.ValueKind", 33),table_1,{},std::string_view("b6cc918dc84a2c359f9f8f03ef2cf6bdb9a7d8239ea87a5c90ce5bede93ea7d4", 64)};return value;}
inline constexpr EnumMemberDescriptor table_2[] = {{std::string_view("boolean", 7),1LL,{}}, {std::string_view("integer", 7),2LL,{}}, {std::string_view("none", 4),0LL,{}}, {std::string_view("real", 4),3LL,{}}, {std::string_view("text", 4),4LL,{}}};
inline const EnumDescriptor& enum_KeyKind() noexcept { static constexpr EnumDescriptor value{std::string_view("KeyKind", 7),std::string_view("schema_002a9b145f908626.KeyKind", 31),table_2,{},std::string_view("c4264efff6ec3ffe77e78705b1b864779dda0aea3d7c3179328b9f2c1dd58f45", 64)};return value;}
inline constexpr EnumMemberDescriptor table_3[] = {{std::string_view("begin", 5),3LL,{}}, {std::string_view("child", 5),1LL,{}}, {std::string_view("close", 5),2LL,{}}, {std::string_view("create", 6),4LL,{}}, {std::string_view("merge", 5),8LL,{}}, {std::string_view("remove", 6),6LL,{}}, {std::string_view("root", 4),0LL,{}}, {std::string_view("set", 3),5LL,{}}, {std::string_view("set_store", 9),7LL,{}}};
inline const EnumDescriptor& enum_RecordKind() noexcept { static constexpr EnumDescriptor value{std::string_view("RecordKind", 10),std::string_view("schema_002a9b145f908626.RecordKind", 34),table_3,{},std::string_view("c6f3eac5c268bed2149ad478673024e6e876700f46a93f8cc168fcfc8aa1d27b", 64)};return value;}
inline constexpr TypeDescriptor type_4{TypeKind::Bytes};
inline constexpr TypeDescriptor type_5{TypeKind::BigInt};
inline constexpr FieldDescriptor table_6[] = {FieldDescriptor{std::string_view("handle", 6),std::string_view("handle", 6),1LL,type_4,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("change", 6),std::string_view("change", 6),2LL,type_5,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_7[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Layer() noexcept { static constexpr MessageDescriptor value{std::string_view("Layer", 5),std::string_view("schema_002a9b145f908626.Layer", 29),table_6,{},{},{},{},std::nullopt,{},table_7,std::string_view("953d09c1a12cf54e19100e1bad05d0b9ab55a1a7eae516e72212e201a744d9d3", 64)};return value;}
inline constexpr FieldBinding table_8[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Layer*>(p)->handle);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Layer*>(p)->change);}}};
inline const SchemaBinding& binding_Layer() noexcept {static constexpr SchemaBinding value{::taut::Layer::descriptor,table_8,schema};return value;}
inline constexpr TypeDescriptor type_9{TypeKind::Bool};
inline constexpr TypeDescriptor type_10{TypeKind::Bytes};
inline constexpr FieldDescriptor table_11[] = {FieldDescriptor{std::string_view("negative", 8),std::string_view("negative", 8),1LL,type_9,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("magnitude", 9),std::string_view("magnitude", 9),2LL,type_10,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_12[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_BigInteger() noexcept { static constexpr MessageDescriptor value{std::string_view("BigInteger", 10),std::string_view("schema_002a9b145f908626.BigInteger", 34),table_11,{},{},{},{},std::nullopt,{},table_12,std::string_view("746a4d20d298cd1c05556363ddbc7e779d8071607aab5abbd4c7e065691b4f1b", 64)};return value;}
inline constexpr FieldBinding table_13[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::BigInteger*>(p)->negative);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::BigInteger*>(p)->magnitude);}}};
inline const SchemaBinding& binding_BigInteger() noexcept {static constexpr SchemaBinding value{::taut::BigInteger::descriptor,table_13,schema};return value;}
inline constexpr TypeDescriptor type_14{TypeKind::Enum,nullptr,nullptr,nullptr,nullptr,EnumTraits<::taut::ValueKind>::descriptor};
inline constexpr TypeDescriptor type_15{TypeKind::Bytes};
inline constexpr TypeDescriptor type_16{TypeKind::Int};
inline constexpr TypeDescriptor type_17{TypeKind::Bytes};
inline constexpr TypeDescriptor type_18{TypeKind::Message,nullptr,nullptr,nullptr,::taut::BigInteger::descriptor};
inline constexpr TypeDescriptor type_19{TypeKind::Bool};
inline constexpr TypeDescriptor type_20{TypeKind::Bytes};
inline constexpr TypeDescriptor type_21{TypeKind::Bytes};
inline constexpr FieldDescriptor table_22[] = {FieldDescriptor{std::string_view("kind", 4),std::string_view("kind", 4),1LL,type_14,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("text", 4),std::string_view("text", 4),2LL,type_15,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("integer", 7),std::string_view("integer", 7),3LL,type_16,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("real", 4),std::string_view("real", 4),4LL,type_17,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("bigint", 6),std::string_view("bigint", 6),5LL,type_18,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("boolean", 7),std::string_view("boolean", 7),6LL,type_19,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("target", 6),std::string_view("target", 6),7LL,type_20,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("bytes", 5),std::string_view("bytes", 5),8LL,type_21,std::string_view("missing_ok", 10),false,false,{}}};
inline constexpr OneOfMemberDescriptor table_23[] = {{std::string_view("bigint", 6),std::string_view("bigint", 6)}, {std::string_view("boolean", 7),std::string_view("boolean", 7)}, {std::string_view("bytes", 5),std::string_view("", 0)}, {std::string_view("integer", 7),std::string_view("integer", 7)}, {std::string_view("null_value", 10),std::string_view("", 0)}, {std::string_view("real", 4),std::string_view("real", 4)}, {std::string_view("reference", 9),std::string_view("target", 6)}, {std::string_view("text", 4),std::string_view("text", 4)}};
inline constexpr FactEntry table_24[] = {{std::string_view("controlling_field", 17),Fact{Fact::Tag::String,false,0,0,std::string_view("kind", 4)}}};
inline constexpr OneOfDescriptor table_25[] = {OneOfDescriptor{std::string_view("kind", 4),EnumTraits<::taut::ValueKind>::descriptor,false,false,table_23}};
inline constexpr ConstraintDescriptor table_26[] = {{std::string_view("taut.oneof.v1", 13),table_24}};
inline constexpr FactEntry table_27[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_ModelValue() noexcept { static constexpr MessageDescriptor value{std::string_view("ModelValue", 10),std::string_view("schema_002a9b145f908626.ModelValue", 34),table_22,table_25,table_26,{},{},std::nullopt,{},table_27,std::string_view("8d450446d287474034c8454a8b09b6908f4fbe0c6e0ca91e702e3aaa5e63579b", 64)};return value;}
inline constexpr FieldBinding table_28[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelValue*>(p)->kind);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelValue*>(p)->text);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelValue*>(p)->integer);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelValue*>(p)->real);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelValue*>(p)->bigint);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelValue*>(p)->boolean);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelValue*>(p)->target);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelValue*>(p)->bytes);}}};
inline const SchemaBinding& binding_ModelValue() noexcept {static constexpr SchemaBinding value{::taut::ModelValue::descriptor,table_28,schema};return value;}
inline constexpr TypeDescriptor type_29{TypeKind::Enum,nullptr,nullptr,nullptr,nullptr,EnumTraits<::taut::KeyKind>::descriptor};
inline constexpr TypeDescriptor type_30{TypeKind::Bool};
inline constexpr TypeDescriptor type_31{TypeKind::Message,nullptr,nullptr,nullptr,::taut::BigInteger::descriptor};
inline constexpr TypeDescriptor type_32{TypeKind::Bytes};
inline constexpr TypeDescriptor type_33{TypeKind::Bytes};
inline constexpr FieldDescriptor table_34[] = {FieldDescriptor{std::string_view("kind", 4),std::string_view("kind", 4),1LL,type_29,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("boolean", 7),std::string_view("boolean", 7),2LL,type_30,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("integer", 7),std::string_view("integer", 7),3LL,type_31,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("real", 4),std::string_view("real", 4),4LL,type_32,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("text", 4),std::string_view("text", 4),5LL,type_33,std::string_view("nullable", 8),false,false,{}}};
inline constexpr OneOfMemberDescriptor table_35[] = {{std::string_view("boolean", 7),std::string_view("boolean", 7)}, {std::string_view("integer", 7),std::string_view("integer", 7)}, {std::string_view("none", 4),std::string_view("", 0)}, {std::string_view("real", 4),std::string_view("real", 4)}, {std::string_view("text", 4),std::string_view("text", 4)}};
inline constexpr FactEntry table_36[] = {{std::string_view("controlling_field", 17),Fact{Fact::Tag::String,false,0,0,std::string_view("kind", 4)}}};
inline constexpr OneOfDescriptor table_37[] = {OneOfDescriptor{std::string_view("kind", 4),EnumTraits<::taut::KeyKind>::descriptor,false,false,table_35}};
inline constexpr ConstraintDescriptor table_38[] = {{std::string_view("taut.oneof.v1", 13),table_36}};
inline constexpr FactEntry table_39[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_ModelKey() noexcept { static constexpr MessageDescriptor value{std::string_view("ModelKey", 8),std::string_view("schema_002a9b145f908626.ModelKey", 32),table_34,table_37,table_38,{},{},std::nullopt,{},table_39,std::string_view("a9f9c0bd7f94b819b74c69bedd2c90bc5035a1ced9c7357fc82e9437198fa621", 64)};return value;}
inline constexpr FieldBinding table_40[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelKey*>(p)->kind);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelKey*>(p)->boolean);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelKey*>(p)->integer);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelKey*>(p)->real);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ModelKey*>(p)->text);}}};
inline const SchemaBinding& binding_ModelKey() noexcept {static constexpr SchemaBinding value{::taut::ModelKey::descriptor,table_40,schema};return value;}
inline constexpr TypeDescriptor type_41{TypeKind::Bytes};
inline constexpr TypeDescriptor type_42{TypeKind::Bytes};
inline constexpr TypeDescriptor type_43{TypeKind::List,&type_42};
inline constexpr TypeDescriptor type_44{TypeKind::Bytes};
inline constexpr FieldDescriptor table_45[] = {FieldDescriptor{std::string_view("handle", 6),std::string_view("handle", 6),1LL,type_41,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("parents", 7),std::string_view("parents", 7),2LL,type_43,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("name", 4),std::string_view("name", 4),3LL,type_44,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_46[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Root() noexcept { static constexpr MessageDescriptor value{std::string_view("Root", 4),std::string_view("schema_002a9b145f908626.Root", 28),table_45,{},{},{},{},std::nullopt,{},table_46,std::string_view("d2dc3cacb8ee6248e471df336f16f97a60ca6e858dd9cb53cc78593b10861481", 64)};return value;}
inline constexpr FieldBinding table_47[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Root*>(p)->handle);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Root*>(p)->parents);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Root*>(p)->name);}}};
inline const SchemaBinding& binding_Root() noexcept {static constexpr SchemaBinding value{::taut::Root::descriptor,table_47,schema};return value;}
inline constexpr TypeDescriptor type_48{TypeKind::Bytes};
inline constexpr TypeDescriptor type_49{TypeKind::Bytes};
inline constexpr TypeDescriptor type_50{TypeKind::List,&type_49};
inline constexpr TypeDescriptor type_51{TypeKind::Int};
inline constexpr TypeDescriptor type_52{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Layer::descriptor};
inline constexpr TypeDescriptor type_53{TypeKind::List,&type_52};
inline constexpr FieldDescriptor table_54[] = {FieldDescriptor{std::string_view("handle", 6),std::string_view("handle", 6),1LL,type_48,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("parents", 7),std::string_view("parents", 7),2LL,type_50,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("mode", 4),std::string_view("mode", 4),3LL,type_51,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("version", 7),std::string_view("version", 7),4LL,type_53,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_55[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Child() noexcept { static constexpr MessageDescriptor value{std::string_view("Child", 5),std::string_view("schema_002a9b145f908626.Child", 29),table_54,{},{},{},{},std::nullopt,{},table_55,std::string_view("5677bc00c6cb285807b7521ad5442555dbacfd483e523eba3e3112f1ab936937", 64)};return value;}
inline constexpr FieldBinding table_56[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Child*>(p)->handle);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Child*>(p)->parents);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Child*>(p)->mode);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Child*>(p)->version);}}};
inline const SchemaBinding& binding_Child() noexcept {static constexpr SchemaBinding value{::taut::Child::descriptor,table_56,schema};return value;}
inline constexpr TypeDescriptor type_57{TypeKind::Bytes};
inline constexpr FieldDescriptor table_58[] = {FieldDescriptor{std::string_view("handle", 6),std::string_view("handle", 6),1LL,type_57,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_59[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Close() noexcept { static constexpr MessageDescriptor value{std::string_view("Close", 5),std::string_view("schema_002a9b145f908626.Close", 29),table_58,{},{},{},{},std::nullopt,{},table_59,std::string_view("e35cb708dfea2a979db48f8e56f8fccf3dcce399106673f37bed8daebb85b8cf", 64)};return value;}
inline constexpr FieldBinding table_60[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Close*>(p)->handle);}}};
inline const SchemaBinding& binding_Close() noexcept {static constexpr SchemaBinding value{::taut::Close::descriptor,table_60,schema};return value;}
inline constexpr TypeDescriptor type_61{TypeKind::Bytes};
inline constexpr TypeDescriptor type_62{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Layer::descriptor};
inline constexpr TypeDescriptor type_63{TypeKind::List,&type_62};
inline constexpr FieldDescriptor table_64[] = {FieldDescriptor{std::string_view("handle", 6),std::string_view("handle", 6),1LL,type_61,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("version", 7),std::string_view("version", 7),2LL,type_63,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_65[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Begin() noexcept { static constexpr MessageDescriptor value{std::string_view("Begin", 5),std::string_view("schema_002a9b145f908626.Begin", 29),table_64,{},{},{},{},std::nullopt,{},table_65,std::string_view("ab6988a062f30fbfbe7182ee12566bc342e8c1450c2f537881b4cc4c34fd7ea4", 64)};return value;}
inline constexpr FieldBinding table_66[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Begin*>(p)->handle);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Begin*>(p)->version);}}};
inline const SchemaBinding& binding_Begin() noexcept {static constexpr SchemaBinding value{::taut::Begin::descriptor,table_66,schema};return value;}
inline constexpr TypeDescriptor type_67{TypeKind::Bytes};
inline constexpr TypeDescriptor type_68{TypeKind::Bytes};
inline constexpr FieldDescriptor table_69[] = {FieldDescriptor{std::string_view("instance", 8),std::string_view("instance", 8),1LL,type_67,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("concept_id", 10),std::string_view("concept_id", 10),2LL,type_68,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_70[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Create() noexcept { static constexpr MessageDescriptor value{std::string_view("Create", 6),std::string_view("schema_002a9b145f908626.Create", 30),table_69,{},{},{},{},std::nullopt,{},table_70,std::string_view("f3c1b1a720ab5197b816742c0680859f4c4c8413e9d3d0c1db6451d7159040df", 64)};return value;}
inline constexpr FieldBinding table_71[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Create*>(p)->instance);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Create*>(p)->concept_id);}}};
inline const SchemaBinding& binding_Create() noexcept {static constexpr SchemaBinding value{::taut::Create::descriptor,table_71,schema};return value;}
inline constexpr TypeDescriptor type_72{TypeKind::BigInt};
inline constexpr TypeDescriptor type_73{TypeKind::Bytes};
inline constexpr FieldDescriptor table_74[] = {FieldDescriptor{std::string_view("rank", 4),std::string_view("rank", 4),1LL,type_72,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("origin", 6),std::string_view("origin", 6),2LL,type_73,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_75[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_PlacementToken() noexcept { static constexpr MessageDescriptor value{std::string_view("PlacementToken", 14),std::string_view("schema_002a9b145f908626.PlacementToken", 38),table_74,{},{},{},{},std::nullopt,{},table_75,std::string_view("40ac236a7c28c40222de5c0641b056fb29a4f7bae2782a9f34fcb455796f7c18", 64)};return value;}
inline constexpr FieldBinding table_76[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::PlacementToken*>(p)->rank);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::PlacementToken*>(p)->origin);}}};
inline const SchemaBinding& binding_PlacementToken() noexcept {static constexpr SchemaBinding value{::taut::PlacementToken::descriptor,table_76,schema};return value;}
inline constexpr TypeDescriptor type_77{TypeKind::Bytes};
inline constexpr TypeDescriptor type_78{TypeKind::Bytes};
inline constexpr TypeDescriptor type_79{TypeKind::Message,nullptr,nullptr,nullptr,::taut::ModelKey::descriptor};
inline constexpr TypeDescriptor type_80{TypeKind::Message,nullptr,nullptr,nullptr,::taut::ModelValue::descriptor};
inline constexpr TypeDescriptor type_81{TypeKind::Message,nullptr,nullptr,nullptr,::taut::PlacementToken::descriptor};
inline constexpr TypeDescriptor type_82{TypeKind::Message,nullptr,nullptr,nullptr,::taut::PlacementToken::descriptor};
inline constexpr TypeDescriptor type_83{TypeKind::Bytes};
inline constexpr FieldDescriptor table_84[] = {FieldDescriptor{std::string_view("instance", 8),std::string_view("instance", 8),1LL,type_77,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("property", 8),std::string_view("property", 8),2LL,type_78,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("key", 3),std::string_view("key", 3),3LL,type_79,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("value", 5),std::string_view("value", 5),4LL,type_80,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("incarnation", 11),std::string_view("incarnation", 11),5LL,type_81,std::string_view("missing_ok", 10),false,false,{}}, FieldDescriptor{std::string_view("placement", 9),std::string_view("placement", 9),6LL,type_82,std::string_view("missing_ok", 10),false,false,{}}, FieldDescriptor{std::string_view("repeat_recipe", 13),std::string_view("repeat_recipe", 13),7LL,type_83,std::string_view("missing_ok", 10),false,false,{}}};
inline constexpr FactEntry table_85[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Set() noexcept { static constexpr MessageDescriptor value{std::string_view("Set", 3),std::string_view("schema_002a9b145f908626.Set", 27),table_84,{},{},{},{},std::nullopt,{},table_85,std::string_view("8762f69e1f4003c803af57c1bf25737e3849f0f29dc82007191135e94c0e3cac", 64)};return value;}
inline constexpr FieldBinding table_86[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Set*>(p)->instance);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Set*>(p)->property);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Set*>(p)->key);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Set*>(p)->value);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Set*>(p)->incarnation);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Set*>(p)->placement);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Set*>(p)->repeat_recipe);}}};
inline const SchemaBinding& binding_Set() noexcept {static constexpr SchemaBinding value{::taut::Set::descriptor,table_86,schema};return value;}
inline constexpr TypeDescriptor type_87{TypeKind::Bytes};
inline constexpr TypeDescriptor type_88{TypeKind::Bytes};
inline constexpr TypeDescriptor type_89{TypeKind::Message,nullptr,nullptr,nullptr,::taut::ModelKey::descriptor};
inline constexpr FieldDescriptor table_90[] = {FieldDescriptor{std::string_view("instance", 8),std::string_view("instance", 8),1LL,type_87,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("property", 8),std::string_view("property", 8),2LL,type_88,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("key", 3),std::string_view("key", 3),3LL,type_89,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_91[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Remove() noexcept { static constexpr MessageDescriptor value{std::string_view("Remove", 6),std::string_view("schema_002a9b145f908626.Remove", 30),table_90,{},{},{},{},std::nullopt,{},table_91,std::string_view("beaae0dc9d38ca5d94a184db92179357ea1f243980c348c523a17a47a6e44bb6", 64)};return value;}
inline constexpr FieldBinding table_92[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Remove*>(p)->instance);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Remove*>(p)->property);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Remove*>(p)->key);}}};
inline const SchemaBinding& binding_Remove() noexcept {static constexpr SchemaBinding value{::taut::Remove::descriptor,table_92,schema};return value;}
inline constexpr TypeDescriptor type_93{TypeKind::Bytes};
inline constexpr TypeDescriptor type_94{TypeKind::Message,nullptr,nullptr,nullptr,::taut::ModelKey::descriptor};
inline constexpr TypeDescriptor type_95{TypeKind::Message,nullptr,nullptr,nullptr,::taut::ModelValue::descriptor};
inline constexpr FieldDescriptor table_96[] = {FieldDescriptor{std::string_view("property", 8),std::string_view("property", 8),1LL,type_93,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("key", 3),std::string_view("key", 3),2LL,type_94,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("value", 5),std::string_view("value", 5),3LL,type_95,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_97[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_SetStore() noexcept { static constexpr MessageDescriptor value{std::string_view("SetStore", 8),std::string_view("schema_002a9b145f908626.SetStore", 32),table_96,{},{},{},{},std::nullopt,{},table_97,std::string_view("8b61918adf989a5a65c6bc6f43d207efce2a0a2d7496ea8ae34ef88db9ed6b1e", 64)};return value;}
inline constexpr FieldBinding table_98[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::SetStore*>(p)->property);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::SetStore*>(p)->key);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::SetStore*>(p)->value);}}};
inline const SchemaBinding& binding_SetStore() noexcept {static constexpr SchemaBinding value{::taut::SetStore::descriptor,table_98,schema};return value;}
inline constexpr TypeDescriptor type_99{TypeKind::Bytes};
inline constexpr TypeDescriptor type_100{TypeKind::Bytes};
inline constexpr TypeDescriptor type_101{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Layer::descriptor};
inline constexpr TypeDescriptor type_102{TypeKind::List,&type_101};
inline constexpr TypeDescriptor type_103{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Layer::descriptor};
inline constexpr TypeDescriptor type_104{TypeKind::List,&type_103};
inline constexpr FieldDescriptor table_105[] = {FieldDescriptor{std::string_view("source", 6),std::string_view("source", 6),1LL,type_99,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("destination", 11),std::string_view("destination", 11),2LL,type_100,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("source_version", 14),std::string_view("source_version", 14),3LL,type_102,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("destination_version", 19),std::string_view("destination_version", 19),4LL,type_104,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_106[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Merge() noexcept { static constexpr MessageDescriptor value{std::string_view("Merge", 5),std::string_view("schema_002a9b145f908626.Merge", 29),table_105,{},{},{},{},std::nullopt,{},table_106,std::string_view("9dfc6616902a9f0ceacf4af361b9d2e5a6b27cbffd0b3a051e230b799ef0bd9d", 64)};return value;}
inline constexpr FieldBinding table_107[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Merge*>(p)->source);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Merge*>(p)->destination);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Merge*>(p)->source_version);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Merge*>(p)->destination_version);}}};
inline const SchemaBinding& binding_Merge() noexcept {static constexpr SchemaBinding value{::taut::Merge::descriptor,table_107,schema};return value;}
inline constexpr TypeDescriptor type_108{TypeKind::Enum,nullptr,nullptr,nullptr,nullptr,EnumTraits<::taut::RecordKind>::descriptor};
inline constexpr TypeDescriptor type_109{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Root::descriptor};
inline constexpr TypeDescriptor type_110{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Child::descriptor};
inline constexpr TypeDescriptor type_111{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Close::descriptor};
inline constexpr TypeDescriptor type_112{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Begin::descriptor};
inline constexpr TypeDescriptor type_113{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Create::descriptor};
inline constexpr TypeDescriptor type_114{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Set::descriptor};
inline constexpr TypeDescriptor type_115{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Remove::descriptor};
inline constexpr TypeDescriptor type_116{TypeKind::Message,nullptr,nullptr,nullptr,::taut::SetStore::descriptor};
inline constexpr TypeDescriptor type_117{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Merge::descriptor};
inline constexpr FieldDescriptor table_118[] = {FieldDescriptor{std::string_view("kind", 4),std::string_view("kind", 4),1LL,type_108,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("root", 4),std::string_view("root", 4),2LL,type_109,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("child", 5),std::string_view("child", 5),3LL,type_110,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("close", 5),std::string_view("close", 5),4LL,type_111,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("begin", 5),std::string_view("begin", 5),5LL,type_112,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("create", 6),std::string_view("create", 6),6LL,type_113,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("set", 3),std::string_view("set", 3),7LL,type_114,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("remove", 6),std::string_view("remove", 6),8LL,type_115,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("set_store", 9),std::string_view("set_store", 9),9LL,type_116,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("merge", 5),std::string_view("merge", 5),10LL,type_117,std::string_view("nullable", 8),false,false,{}}};
inline constexpr OneOfMemberDescriptor table_119[] = {{std::string_view("begin", 5),std::string_view("begin", 5)}, {std::string_view("child", 5),std::string_view("child", 5)}, {std::string_view("close", 5),std::string_view("close", 5)}, {std::string_view("create", 6),std::string_view("create", 6)}, {std::string_view("merge", 5),std::string_view("merge", 5)}, {std::string_view("remove", 6),std::string_view("remove", 6)}, {std::string_view("root", 4),std::string_view("root", 4)}, {std::string_view("set", 3),std::string_view("set", 3)}, {std::string_view("set_store", 9),std::string_view("set_store", 9)}};
inline constexpr FactEntry table_120[] = {{std::string_view("controlling_field", 17),Fact{Fact::Tag::String,false,0,0,std::string_view("kind", 4)}}};
inline constexpr OneOfDescriptor table_121[] = {OneOfDescriptor{std::string_view("kind", 4),EnumTraits<::taut::RecordKind>::descriptor,false,false,table_119}};
inline constexpr ConstraintDescriptor table_122[] = {{std::string_view("taut.oneof.v1", 13),table_120}};
inline constexpr FactEntry table_123[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Record() noexcept { static constexpr MessageDescriptor value{std::string_view("Record", 6),std::string_view("schema_002a9b145f908626.Record", 30),table_118,table_121,table_122,{},{},std::nullopt,{},table_123,std::string_view("1f50f80517564a1a47d5151ad8608a270c6de2d2d40f9dd45c2acef97d373c0b", 64)};return value;}
inline constexpr FieldBinding table_124[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->kind);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->root);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->child);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->close);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->begin);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->create);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->set);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->remove);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->set_store);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Record*>(p)->merge);}}};
inline const SchemaBinding& binding_Record() noexcept {static constexpr SchemaBinding value{::taut::Record::descriptor,table_124,schema};return value;}
inline constexpr TypeDescriptor type_125{TypeKind::BigInt};
inline constexpr TypeDescriptor type_126{TypeKind::Bool};
inline constexpr FieldDescriptor table_127[] = {FieldDescriptor{std::string_view("operation", 9),std::string_view("operation", 9),1LL,type_125,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("effective", 9),std::string_view("effective", 9),2LL,type_126,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_128[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_Decision() noexcept { static constexpr MessageDescriptor value{std::string_view("Decision", 8),std::string_view("schema_002a9b145f908626.Decision", 32),table_127,{},{},{},{},std::nullopt,{},table_128,std::string_view("bb13220768996ec14d2463b3bab00dbbc9167b87cf741720b8e939b047fd8b12", 64)};return value;}
inline constexpr FieldBinding table_129[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Decision*>(p)->operation);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::Decision*>(p)->effective);}}};
inline const SchemaBinding& binding_Decision() noexcept {static constexpr SchemaBinding value{::taut::Decision::descriptor,table_129,schema};return value;}
inline constexpr TypeDescriptor type_130{TypeKind::Bytes};
inline constexpr TypeDescriptor type_131{TypeKind::Bytes};
inline constexpr TypeDescriptor type_132{TypeKind::Message,nullptr,nullptr,nullptr,::taut::ModelKey::descriptor};
inline constexpr TypeDescriptor type_133{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Layer::descriptor};
inline constexpr FieldDescriptor table_134[] = {FieldDescriptor{std::string_view("instance", 8),std::string_view("instance", 8),1LL,type_130,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("property", 8),std::string_view("property", 8),2LL,type_131,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("key", 3),std::string_view("key", 3),3LL,type_132,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("supplied_by", 11),std::string_view("supplied_by", 11),4LL,type_133,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_135[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_BindingSource() noexcept { static constexpr MessageDescriptor value{std::string_view("BindingSource", 13),std::string_view("schema_002a9b145f908626.BindingSource", 37),table_134,{},{},{},{},std::nullopt,{},table_135,std::string_view("5e8f108f70cf7d679543ddcfd2a32d1d76d37b19a8b8067ded6a0181e1ffa7e7", 64)};return value;}
inline constexpr FieldBinding table_136[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::BindingSource*>(p)->instance);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::BindingSource*>(p)->property);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::BindingSource*>(p)->key);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::BindingSource*>(p)->supplied_by);}}};
inline const SchemaBinding& binding_BindingSource() noexcept {static constexpr SchemaBinding value{::taut::BindingSource::descriptor,table_136,schema};return value;}
inline constexpr TypeDescriptor type_137{TypeKind::Message,nullptr,nullptr,nullptr,::taut::ModelKey::descriptor};
inline constexpr TypeDescriptor type_138{TypeKind::Message,nullptr,nullptr,nullptr,::taut::PlacementToken::descriptor};
inline constexpr TypeDescriptor type_139{TypeKind::Message,nullptr,nullptr,nullptr,::taut::PlacementToken::descriptor};
inline constexpr TypeDescriptor type_140{TypeKind::Bytes};
inline constexpr FieldDescriptor table_141[] = {FieldDescriptor{std::string_view("key", 3),std::string_view("key", 3),1LL,type_137,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("incarnation", 11),std::string_view("incarnation", 11),2LL,type_138,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("placement", 9),std::string_view("placement", 9),3LL,type_139,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("repeat_recipe", 13),std::string_view("repeat_recipe", 13),4LL,type_140,std::string_view("missing_ok", 10),false,false,{}}};
inline constexpr FactEntry table_142[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_ActivationEntry() noexcept { static constexpr MessageDescriptor value{std::string_view("ActivationEntry", 15),std::string_view("schema_002a9b145f908626.ActivationEntry", 39),table_141,{},{},{},{},std::nullopt,{},table_142,std::string_view("4ff37ec177ae2ef9200a7f1b18461348ae7682e6559ed0cbdf7e8dcbf19ac6d3", 64)};return value;}
inline constexpr FieldBinding table_143[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ActivationEntry*>(p)->key);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ActivationEntry*>(p)->incarnation);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ActivationEntry*>(p)->placement);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::ActivationEntry*>(p)->repeat_recipe);}}};
inline const SchemaBinding& binding_ActivationEntry() noexcept {static constexpr SchemaBinding value{::taut::ActivationEntry::descriptor,table_143,schema};return value;}
inline constexpr TypeDescriptor type_144{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Layer::descriptor};
inline constexpr TypeDescriptor type_145{TypeKind::Bytes};
inline constexpr TypeDescriptor type_146{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Layer::descriptor};
inline constexpr TypeDescriptor type_147{TypeKind::List,&type_146};
inline constexpr TypeDescriptor type_148{TypeKind::Bytes};
inline constexpr TypeDescriptor type_149{TypeKind::Bytes};
inline constexpr TypeDescriptor type_150{TypeKind::Bytes};
inline constexpr TypeDescriptor type_151{TypeKind::Bytes};
inline constexpr TypeDescriptor type_152{TypeKind::Message,nullptr,nullptr,nullptr,::taut::BindingSource::descriptor};
inline constexpr TypeDescriptor type_153{TypeKind::List,&type_152};
inline constexpr TypeDescriptor type_154{TypeKind::Message,nullptr,nullptr,nullptr,::taut::ActivationEntry::descriptor};
inline constexpr TypeDescriptor type_155{TypeKind::List,&type_154};
inline constexpr FieldDescriptor table_156[] = {FieldDescriptor{std::string_view("owner", 5),std::string_view("owner", 5),1LL,type_144,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("scope", 5),std::string_view("scope", 5),2LL,type_145,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("before", 6),std::string_view("before", 6),3LL,type_147,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("instance", 8),std::string_view("instance", 8),4LL,type_148,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("concept_id", 10),std::string_view("concept_id", 10),5LL,type_149,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("definition", 10),std::string_view("definition", 10),6LL,type_150,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("property", 8),std::string_view("property", 8),7LL,type_151,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("binding_sources", 15),std::string_view("binding_sources", 15),8LL,type_153,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("entries", 7),std::string_view("entries", 7),9LL,type_155,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_157[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_MapActivation() noexcept { static constexpr MessageDescriptor value{std::string_view("MapActivation", 13),std::string_view("schema_002a9b145f908626.MapActivation", 37),table_156,{},{},{},{},std::nullopt,{},table_157,std::string_view("d247c1154e492e5030d7a2ac83a1f0a43efcea4ff53df1c431820a5ec0a59282", 64)};return value;}
inline constexpr FieldBinding table_158[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::MapActivation*>(p)->owner);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::MapActivation*>(p)->scope);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::MapActivation*>(p)->before);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::MapActivation*>(p)->instance);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::MapActivation*>(p)->concept_id);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::MapActivation*>(p)->definition);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::MapActivation*>(p)->property);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::MapActivation*>(p)->binding_sources);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::MapActivation*>(p)->entries);}}};
inline const SchemaBinding& binding_MapActivation() noexcept {static constexpr SchemaBinding value{::taut::MapActivation::descriptor,table_158,schema};return value;}
inline constexpr TypeDescriptor type_159{TypeKind::BigInt};
inline constexpr TypeDescriptor type_160{TypeKind::BigInt};
inline constexpr TypeDescriptor type_161{TypeKind::Message,nullptr,nullptr,nullptr,::taut::Decision::descriptor};
inline constexpr TypeDescriptor type_162{TypeKind::List,&type_161};
inline constexpr TypeDescriptor type_163{TypeKind::Bytes};
inline constexpr TypeDescriptor type_164{TypeKind::List,&type_163};
inline constexpr TypeDescriptor type_165{TypeKind::Message,nullptr,nullptr,nullptr,::taut::MapActivation::descriptor};
inline constexpr TypeDescriptor type_166{TypeKind::List,&type_165};
inline constexpr FieldDescriptor table_167[] = {FieldDescriptor{std::string_view("change", 6),std::string_view("change", 6),1LL,type_159,std::string_view("nullable", 8),false,false,{}}, FieldDescriptor{std::string_view("after_change", 12),std::string_view("after_change", 12),2LL,type_160,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("decisions", 9),std::string_view("decisions", 9),3LL,type_162,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("creations", 9),std::string_view("creations", 9),4LL,type_164,std::string_view("required", 8),false,false,{}}, FieldDescriptor{std::string_view("map_activations", 15),std::string_view("map_activations", 15),5LL,type_166,std::string_view("required", 8),false,false,{}}};
inline constexpr FactEntry table_168[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const MessageDescriptor& message_CommitBody() noexcept { static constexpr MessageDescriptor value{std::string_view("CommitBody", 10),std::string_view("schema_002a9b145f908626.CommitBody", 34),table_167,{},{},{},{},std::nullopt,{},table_168,std::string_view("b9f46171fc79384eb7783ca5c7a05d39f30668dd78939c6cd7992ea4f02906f9", 64)};return value;}
inline constexpr FieldBinding table_169[] = {{+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::CommitBody*>(p)->change);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::CommitBody*>(p)->after_change);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::CommitBody*>(p)->decisions);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::CommitBody*>(p)->creations);}}, {+[](const void* p) noexcept -> const ValueRef {return ValueRef::borrow(static_cast<const ::taut::CommitBody*>(p)->map_activations);}}};
inline const SchemaBinding& binding_CommitBody() noexcept {static constexpr SchemaBinding value{::taut::CommitBody::descriptor,table_169,schema};return value;}
using MessageAccessor=const MessageDescriptor& (*)() noexcept;using EnumAccessor=const EnumDescriptor& (*)() noexcept;
inline constexpr MessageAccessor table_170[] = {::taut::ActivationEntry::descriptor, ::taut::Begin::descriptor, ::taut::BigInteger::descriptor, ::taut::BindingSource::descriptor, ::taut::Child::descriptor, ::taut::Close::descriptor, ::taut::CommitBody::descriptor, ::taut::Create::descriptor, ::taut::Decision::descriptor, ::taut::Layer::descriptor, ::taut::MapActivation::descriptor, ::taut::Merge::descriptor, ::taut::ModelKey::descriptor, ::taut::ModelValue::descriptor, ::taut::PlacementToken::descriptor, ::taut::Record::descriptor, ::taut::Remove::descriptor, ::taut::Root::descriptor, ::taut::Set::descriptor, ::taut::SetStore::descriptor};
inline constexpr EnumAccessor table_171[] = {EnumTraits<::taut::KeyKind>::descriptor, EnumTraits<::taut::RecordKind>::descriptor, EnumTraits<::taut::ValueKind>::descriptor};
inline constexpr FactEntry table_172[] = {{std::string_view("max_depth", 9),Fact{Fact::Tag::Int,false,32LL}}, {std::string_view("max_encoded_len", 15),Fact{Fact::Tag::Null}}};
inline const SchemaDescriptor& schema() noexcept {static constexpr SchemaDescriptor value{1,4,std::string_view("schema_002a9b145f908626", 23),table_170,table_171,{},table_172};return value;}
inline const bool checked = [] { try {const auto& contract=::taut::foundation_contract();
if(contract.owner!="taut.cpp.foundation" || contract.descriptor!=1 || contract.codec!=1 || contract.adapter!=1 || (contract.capabilities&7)!=7 || contract.guard!=0x5441555443505031ULL) throw std::logic_error("incompatible actual C++ foundation export: require owner taut.cpp.foundation descriptor=1 codec=1 adapter=1 capabilities=7 guard=v1; regenerate/rebind");
descriptor_detail::check_binding(::taut::Layer::taut_binding());
descriptor_detail::check_binding(::taut::BigInteger::taut_binding());
descriptor_detail::check_binding(::taut::ModelValue::taut_binding());
descriptor_detail::check_binding(::taut::ModelKey::taut_binding());
descriptor_detail::check_binding(::taut::Root::taut_binding());
descriptor_detail::check_binding(::taut::Child::taut_binding());
descriptor_detail::check_binding(::taut::Close::taut_binding());
descriptor_detail::check_binding(::taut::Begin::taut_binding());
descriptor_detail::check_binding(::taut::Create::taut_binding());
descriptor_detail::check_binding(::taut::PlacementToken::taut_binding());
descriptor_detail::check_binding(::taut::Set::taut_binding());
descriptor_detail::check_binding(::taut::Remove::taut_binding());
descriptor_detail::check_binding(::taut::SetStore::taut_binding());
descriptor_detail::check_binding(::taut::Merge::taut_binding());
descriptor_detail::check_binding(::taut::Record::taut_binding());
descriptor_detail::check_binding(::taut::Decision::taut_binding());
descriptor_detail::check_binding(::taut::BindingSource::taut_binding());
descriptor_detail::check_binding(::taut::ActivationEntry::taut_binding());
descriptor_detail::check_binding(::taut::MapActivation::taut_binding());
descriptor_detail::check_binding(::taut::CommitBody::taut_binding());
return true;}catch(const std::exception& error){std::fputs("taut C++ configuration: ",stderr);std::fputs(error.what(),stderr);std::fputc('\n',stderr);std::abort();}}();
}
inline const MessageDescriptor& Layer::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Layer();}
inline const SchemaBinding& Layer::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Layer();}
inline const MessageDescriptor& BigInteger::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_BigInteger();}
inline const SchemaBinding& BigInteger::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_BigInteger();}
inline const MessageDescriptor& ModelValue::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_ModelValue();}
inline const SchemaBinding& ModelValue::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_ModelValue();}
inline const MessageDescriptor& ModelKey::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_ModelKey();}
inline const SchemaBinding& ModelKey::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_ModelKey();}
inline const MessageDescriptor& Root::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Root();}
inline const SchemaBinding& Root::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Root();}
inline const MessageDescriptor& Child::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Child();}
inline const SchemaBinding& Child::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Child();}
inline const MessageDescriptor& Close::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Close();}
inline const SchemaBinding& Close::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Close();}
inline const MessageDescriptor& Begin::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Begin();}
inline const SchemaBinding& Begin::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Begin();}
inline const MessageDescriptor& Create::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Create();}
inline const SchemaBinding& Create::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Create();}
inline const MessageDescriptor& PlacementToken::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_PlacementToken();}
inline const SchemaBinding& PlacementToken::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_PlacementToken();}
inline const MessageDescriptor& Set::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Set();}
inline const SchemaBinding& Set::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Set();}
inline const MessageDescriptor& Remove::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Remove();}
inline const SchemaBinding& Remove::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Remove();}
inline const MessageDescriptor& SetStore::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_SetStore();}
inline const SchemaBinding& SetStore::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_SetStore();}
inline const MessageDescriptor& Merge::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Merge();}
inline const SchemaBinding& Merge::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Merge();}
inline const MessageDescriptor& Record::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Record();}
inline const SchemaBinding& Record::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Record();}
inline const MessageDescriptor& Decision::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_Decision();}
inline const SchemaBinding& Decision::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_Decision();}
inline const MessageDescriptor& BindingSource::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_BindingSource();}
inline const SchemaBinding& BindingSource::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_BindingSource();}
inline const MessageDescriptor& ActivationEntry::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_ActivationEntry();}
inline const SchemaBinding& ActivationEntry::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_ActivationEntry();}
inline const MessageDescriptor& MapActivation::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_MapActivation();}
inline const SchemaBinding& MapActivation::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_MapActivation();}
inline const MessageDescriptor& CommitBody::descriptor() noexcept {return taut_meta_90767cbe16adbefd::message_CommitBody();}
inline const SchemaBinding& CommitBody::taut_binding() noexcept {return taut_meta_90767cbe16adbefd::binding_CommitBody();}
} // namespace taut
