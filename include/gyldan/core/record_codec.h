// Core validation around the generated deterministic CBOR types.
#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <limits>
#include <memory>
#include <set>
#include <string>
#include "gyldan/base/bytes.h"
#include "gyldan/base/byte_quantity.h"
#include "gyldan/core/condition.h"
#include "gyldan/core/identities.h"
#include <cpp/api.hpp>

namespace gyldan::core {
using RecordBytes = base::Bytes;
struct RecordEncodingTag;
using RecordEncodingVersion = Ordinal<RecordEncodingTag>;
inline constexpr auto record_encoding_version = RecordEncodingVersion::first();
struct ElementLimitTag;
struct DepthLimitTag;
using ElementLimit = Ordinal<ElementLimitTag>;
using DepthLimit = Ordinal<DepthLimitTag>;

struct DecodeLimits {
    base::ByteCount record_bytes = base::ByteCount::mebibytes(16);
    base::ByteCount string_bytes = base::ByteCount::mebibytes(8);
    ElementLimit elements = NumericCodec::from_external<ElementLimit>(100000);
    DepthLimit depth = NumericCodec::from_external<DepthLimit>(32);
};

namespace record_detail {
[[noreturn]] inline void damage(base::Damage reason) {
    throw base::Damaged(reason);
}

// Allocation-free structural pass, before the external decoder allocates a tree.
class Preflight {
  public:
    Preflight(base::ByteView bytes, const DecodeLimits &limits) : bytes_(bytes), limits_(limits) {}

    void run() {
        if (NumericCodec::to_external(limits_.depth) == 0 ||
            bytes_.size() > base::NumberAccess::raw(limits_.record_bytes)) {
            damage(base::Damage::invalid_value);
        }
        item(0);
        if (offset_ != bytes_.size()) {
            damage(base::Damage::trailing_bytes);
        }
    }

  private:
    std::uint8_t byte() {
        if (offset_ == bytes_.size()) {
            damage(base::Damage::cut_short);
        }
        return bytes_[offset_++];
    }

    std::uint64_t argument(std::uint8_t info) {
        if (info < 24) {
            return info;
        }
        if (info > 27) {
            damage(base::Damage::not_canonical);
        }
        const unsigned count = 1U << (info - 24U);
        std::uint64_t value{};
        for (unsigned i = 0; i < count; ++i) {
            value = (value << 8U) | byte();
        }
        const std::uint64_t minimum = count == 1 ? 24U : std::uint64_t{1} << ((count / 2U) * 8U);
        if (value < minimum) {
            damage(base::Damage::not_canonical);
        }
        return value;
    }

    void item(std::uint64_t depth) {
        if (++elements_ > NumericCodec::to_external(limits_.elements)) {
            damage(base::Damage::invalid_value);
        }
        const auto initial = byte();
        const auto major = initial >> 5U;
        const auto info = static_cast<std::uint8_t>(initial & 31U);
        if (major == 7) {
            if (info != 20 && info != 21 && info != 22) {
                damage(base::Damage::invalid_value);
            }
            return;
        }
        const auto count = argument(info);
        if (major == 0 || major == 1) {
            return;
        }
        if (major == 2) {
            if (count > base::NumberAccess::raw(limits_.string_bytes)) {
                damage(base::Damage::invalid_value);
            }
            if (count > bytes_.size() - offset_) {
                damage(base::Damage::cut_short);
            }
            offset_ += static_cast<std::size_t>(count);
            return;
        }
        if (major == 6) {
            if (count != 2 && count != 3) {
                damage(base::Damage::unknown_kind);
            }
            if (depth >= std::min<std::uint64_t>(32, NumericCodec::to_external(limits_.depth))) {
                damage(base::Damage::invalid_value);
            }
            item(depth + 1);
            return;
        }
        if (major != 4 && major != 5) {
            damage(base::Damage::unknown_kind);
        }
        if (depth >= std::min<std::uint64_t>(32, NumericCodec::to_external(limits_.depth))) {
            damage(base::Damage::invalid_value);
        }
        // Every child needs at least one byte; division avoids overflow for maps.
        if (major == 5 && count > 10) {
            damage(base::Damage::invalid_value);
        }
        const auto per_entry = major == 5 ? 2U : 1U;
        if (count > (bytes_.size() - offset_) / per_entry) {
            damage(base::Damage::cut_short);
        }
        if (count > (NumericCodec::to_external(limits_.elements) - elements_) / per_entry) {
            damage(base::Damage::invalid_value);
        }
        for (std::uint64_t i = 0; i < count; ++i) {
            item(depth + 1);
            if (major == 5) {
                item(depth + 1);
            }
        }
    }

    base::ByteView bytes_;
    const DecodeLimits &limits_;
    std::size_t offset_{};
    std::uint64_t elements_{};
};

[[noreturn]] inline void fail(const taut::DecodeError &error) {
    switch (error.tag) {
    case taut::DecodeErrorTag::Truncated: {
        damage(base::Damage::cut_short);
    }
    case taut::DecodeErrorTag::TrailingBytes: {
        damage(base::Damage::trailing_bytes);
    }
    case taut::DecodeErrorTag::UnknownEnum:
    case taut::DecodeErrorTag::UnsupportedMajor:
    case taut::DecodeErrorTag::UnsupportedInfo: {
        damage(base::Damage::unknown_kind);
    }
    case taut::DecodeErrorTag::MissingKey: {
        damage(base::Damage::missing);
    }
    case taut::DecodeErrorTag::DuplicateMapKey:
    case taut::DecodeErrorTag::NonCanonicalInt:
    case taut::DecodeErrorTag::NonCanonicalBigInt: {
        damage(base::Damage::not_canonical);
    }
    default: {
        damage(base::Damage::invalid_value);
    }
    }
}

inline Uuid uuid(std::string_view bytes) {
    if (bytes.size() != 16) {
        damage(base::Damage::invalid_value);
    }
    Uuid::Bytes result{};
    std::transform(bytes.begin(), bytes.end(), result.begin(),
                   [](char b) { return static_cast<std::uint8_t>(static_cast<unsigned char>(b)); });
    return Uuid::from_bytes(result);
}

inline void magnitude(const taut::BigInteger &value) {
    if ((!value.magnitude.empty() && value.magnitude.front() == 0) ||
        (value.negative && value.magnitude.empty())) {
        damage(base::Damage::not_canonical);
    }
}

inline std::uint64_t counter(const taut::BigIntValue &value) {
    if (value.is_negative() || value.argument().size() > 8) {
        damage(base::Damage::invalid_value);
    }
    std::uint64_t result{};
    for (auto b : value.argument()) {
        result = (result << 8U) | b;
    }
    return result;
}

inline Version version(const std::vector<taut::Layer> &layers) {
    if (layers.empty()) {
        damage(base::Damage::invalid_value);
    }
    std::vector<LayerChange> result;
    std::set<Uuid> seen;
    for (const auto &layer : layers) {
        const auto id = uuid(layer.handle);
        if (!seen.insert(id).second) {
            damage(base::Damage::invalid_value);
        }
        result.push_back({id, ChangeNumberCodec::from_external(counter(layer.change))});
    }
    return Version(std::move(result));
}

inline double real(std::string_view bytes) {
    if (bytes.size() != 8) {
        damage(base::Damage::invalid_value);
    }
    std::uint64_t bits{};
    for (char b : bytes) {
        bits = (bits << 8U) | static_cast<unsigned char>(b);
    }
    return std::bit_cast<double>(bits);
}

inline Value value(const taut::ModelValue &v) {
    const auto arms =
        static_cast<unsigned>(v.text.has_value()) + static_cast<unsigned>(v.integer.has_value()) +
        static_cast<unsigned>(v.real.has_value()) + static_cast<unsigned>(v.bigint.has_value()) +
        static_cast<unsigned>(v.boolean.has_value()) + static_cast<unsigned>(v.target.has_value());
    const bool empty_arm =
        v.kind == taut::ValueKind::NullValue || (v.kind == taut::ValueKind::Reference && !v.target);
    if (arms != (empty_arm ? 0U : 1U)) {
        damage(base::Damage::invalid_value);
    }
    switch (v.kind) {
    case taut::ValueKind::Text: {
        if (v.text) {
            return Value::string(std::string(*v.text));
        }
        break;
    }
    case taut::ValueKind::Integer: {
        if (v.integer) {
            return Value::integer(NumericCodec::integer(*v.integer));
        }
        break;
    }
    case taut::ValueKind::Real: {
        if (v.real) {
            return Value::real(real(*v.real));
        }
        break;
    }
    case taut::ValueKind::Bigint: {
        if (v.bigint) {
            magnitude(*v.bigint);
            return Value::bigint(BigInt::from_stored_magnitude(
                v.bigint->negative ? bigint::Sign::negative : bigint::Sign::non_negative,
                base::view_of(v.bigint->magnitude)));
        }
        break;
    }
    case taut::ValueKind::Boolean: {
        if (v.boolean) {
            return Value::boolean(*v.boolean);
        }
        break;
    }
    case taut::ValueKind::NullValue: {
        return Value::null();
    }
    case taut::ValueKind::Reference: {
        return v.target ? Value::reference(uuid(*v.target)) : Value::null_reference();
    }
    }
    damage(base::Damage::missing);
}

inline Key key(const taut::ModelKey &k) {
    const auto arms = static_cast<unsigned>(k.boolean.has_value()) +
                      static_cast<unsigned>(k.integer.has_value()) +
                      static_cast<unsigned>(k.real.has_value()) +
                      static_cast<unsigned>(k.text.has_value());
    if (arms != (k.kind == taut::KeyKind::None ? 0U : 1U)) {
        damage(base::Damage::invalid_value);
    }
    switch (k.kind) {
    case taut::KeyKind::None: {
        return Key::none();
    }
    case taut::KeyKind::Boolean: {
        if (k.boolean) {
            return Key::flag(*k.boolean);
        }
        break;
    }
    case taut::KeyKind::Integer: {
        if (k.integer) {
            magnitude(*k.integer);
            return Key::integer(BigInt::from_stored_magnitude(
                k.integer->negative ? bigint::Sign::negative : bigint::Sign::non_negative,
                base::view_of(k.integer->magnitude)));
        }
        break;
    }
    case taut::KeyKind::Real: {
        if (k.real) {
            const auto d = real(*k.real);
            if (std::isnan(d)) {
                damage(base::Damage::invalid_value);
            }
            if (d == 0 && std::signbit(d)) {
                damage(base::Damage::not_canonical);
            }
            return Key::real(d);
        }
        break;
    }
    case taut::KeyKind::Text: {
        if (k.text) {
            return Key::text(std::string(*k.text));
        }
        break;
    }
    }
    damage(base::Damage::missing);
}

inline void property(std::string_view name) {
    if (name.empty()) {
        damage(base::Damage::invalid_value);
    }
}

inline void validate(const taut::Record &r) {
    const auto arms =
        static_cast<unsigned>(r.root.has_value()) + static_cast<unsigned>(r.child.has_value()) +
        static_cast<unsigned>(r.close.has_value()) + static_cast<unsigned>(r.begin.has_value()) +
        static_cast<unsigned>(r.create.has_value()) + static_cast<unsigned>(r.set.has_value()) +
        static_cast<unsigned>(r.remove.has_value()) +
        static_cast<unsigned>(r.set_store.has_value()) + static_cast<unsigned>(r.merge.has_value());
    if (arms != 1) {
        damage(base::Damage::invalid_value);
    }
    switch (r.kind) {
    case taut::RecordKind::Root: {
        if (!r.root) {
            damage(base::Damage::missing);
        }
        (void)uuid(r.root->handle);
        property(r.root->name);
        if (!r.root->parents.empty()) {
            damage(base::Damage::invalid_value);
        }
        break;
    }
    case taut::RecordKind::Child: {
        if (!r.child) {
            damage(base::Damage::missing);
        }
        const auto id = uuid(r.child->handle);
        if (r.child->parents.size() != 1 || r.child->mode < 0 || r.child->mode > 1) {
            damage(base::Damage::invalid_value);
        }
        const auto parent = uuid(r.child->parents.front());
        const auto ancestry = version(r.child->version);
        if (parent != ancestry.layers().front().handle) {
            damage(base::Damage::invalid_value);
        }
        for (const auto &layer : ancestry.layers()) {
            if (layer.handle == id) {
                damage(base::Damage::invalid_value);
            }
        }
        break;
    }
    case taut::RecordKind::Close: {
        if (!r.close) {
            damage(base::Damage::missing);
        }
        (void)uuid(r.close->handle);
        break;
    }
    case taut::RecordKind::Begin: {
        if (!r.begin) {
            damage(base::Damage::missing);
        }
        if (version(r.begin->version).layers().front().handle != uuid(r.begin->handle)) {
            damage(base::Damage::invalid_value);
        }
        break;
    }
    case taut::RecordKind::Create: {
        if (!r.create) {
            damage(base::Damage::missing);
        }
        (void)uuid(r.create->instance);
        (void)uuid(r.create->concept_id);
        break;
    }
    case taut::RecordKind::Set: {
        if (!r.set) {
            damage(base::Damage::missing);
        }
        (void)uuid(r.set->instance);
        property(r.set->property);
        (void)key(r.set->key);
        (void)value(r.set->value);
        break;
    }
    case taut::RecordKind::Remove: {
        if (!r.remove) {
            damage(base::Damage::missing);
        }
        (void)uuid(r.remove->instance);
        property(r.remove->property);
        (void)key(r.remove->key);
        break;
    }
    case taut::RecordKind::SetStore: {
        if (!r.set_store) {
            damage(base::Damage::missing);
        }
        property(r.set_store->property);
        (void)key(r.set_store->key);
        (void)value(r.set_store->value);
        break;
    }
    case taut::RecordKind::Merge: {
        if (!r.merge) {
            damage(base::Damage::missing);
        }
        const auto source = uuid(r.merge->source), destination = uuid(r.merge->destination);
        if (source == destination ||
            version(r.merge->source_version).layers().front().handle != source ||
            version(r.merge->destination_version).layers().front().handle != destination) {
            damage(base::Damage::invalid_value);
        }
        break;
    }
    }
}

inline void validate(const taut::CommitBody &body) {
    const auto after = counter(body.after_change);
    if (body.change) {
        const auto change = counter(*body.change);
        if (after == std::numeric_limits<std::uint64_t>::max() || change != after + 1) {
            damage(base::Damage::invalid_value);
        }
    }
    if (body.change) {
        if (std::none_of(body.decisions.begin(), body.decisions.end(),
                         [](const auto &decision) { return decision.effective; })) {
            damage(base::Damage::invalid_value); // No-change transactions are rollbacks, never
                                                 // numbered commits.
        }
    } else {
        if (!body.decisions.empty() || !body.creations.empty()) {
            damage(base::Damage::invalid_value);
        }
    }
    std::uint64_t previous{};
    for (const auto &decision : body.decisions) {
        const auto operation = counter(decision.operation);
        if (previous == std::numeric_limits<std::uint64_t>::max() || operation != previous + 1) {
            damage(base::Damage::invalid_value);
        }
        previous = operation;
    }
    std::set<Uuid> ids;
    for (const auto &creation : body.creations) {
        if (!ids.insert(uuid(creation)).second) {
            damage(base::Damage::invalid_value);
        }
    }
}

template <class Wire> RecordBytes bytes(const Wire &wire) {
    taut::Buf buffer;
    wire.to_cbor(buffer);
    return buffer.encoded_bytes();
}
} // namespace record_detail

// Generated byte-string fields borrow. The immutable document pins their backing
// bytes across copies/moves; decode never returns an owning-looking borrowed Record.
template <class Wire> class RecordDocument {
  public:
    static RecordDocument decode(base::ByteView bytes, const DecodeLimits &limits = {}) {
        record_detail::Preflight(bytes, limits).run();
        auto state = std::make_shared<State>();
        state->bytes.assign(bytes.begin(), bytes.end());
        const auto text = std::string_view(reinterpret_cast<const char *>(state->bytes.data()),
                                           state->bytes.size());
        auto tree = taut::try_decode(text, static_cast<std::size_t>(std::min<std::uint64_t>(
                                               32, NumericCodec::to_external(limits.depth))));
        if (!tree) {
            record_detail::fail(tree.error);
        }
        auto result = Wire::try_from_cbor(tree.value);
        if (!result) {
            record_detail::fail(result.error);
        }
        record_detail::validate(result.value);
        if (record_detail::bytes(result.value) != state->bytes) {
            record_detail::damage(base::Damage::not_canonical);
        }
        state->wire = std::move(result.value);
        return RecordDocument(std::move(state));
    }

    // Trusted construction has already materialized its fields. Derive traversal
    // budgets from the actual owned encoding instead of imposing untrusted-input
    // defaults as model value/transaction caps. Every CBOR item needs a byte.
    static RecordDocument from_wire(const Wire &wire) {
        auto bytes = record_detail::bytes(wire);
        static_assert(sizeof(std::size_t) <= sizeof(std::uint64_t));
        const auto count = static_cast<std::uint64_t>(bytes.size());
        DecodeLimits structural;
        structural.record_bytes = base::ByteCount::bytes(count);
        structural.string_bytes = base::ByteCount::bytes(count);
        structural.elements = NumericCodec::from_external<ElementLimit>(count);
        return decode(bytes, structural);
    }

    // An explicitly supplied budget still applies to trusted construction.
    static RecordDocument from_wire(const Wire &wire, const DecodeLimits &limits) {
        return decode(record_detail::bytes(wire), limits);
    }

    const Wire &wire() const & {
        return state().wire;
    }

    const RecordBytes &encoded() const & {
        return state().bytes;
    }

    const Wire &wire() const && = delete;
    const RecordBytes &encoded() const && = delete;

  private:
    struct State {
        RecordBytes bytes;
        Wire wire{};
    };

    explicit RecordDocument(std::shared_ptr<const State> state) : state_(std::move(state)) {}

    const State &state() const {
        if (!state_) {
            throw StateError(StateFault::no_provider);
        }
        return *state_;
    }

    std::shared_ptr<const State> state_;
};

using Record = RecordDocument<taut::Record>;
using CommitBody = RecordDocument<taut::CommitBody>;

inline RecordBytes encode(const Record &r) {
    return r.encoded();
}

inline RecordBytes encode(const CommitBody &r) {
    return r.encoded();
}

inline Record decode_record(base::ByteView bytes, const DecodeLimits &limits = {}) {
    return Record::decode(bytes, limits);
}

inline CommitBody decode_commit(base::ByteView bytes, const DecodeLimits &limits = {}) {
    return CommitBody::decode(bytes, limits);
}
} // namespace gyldan::core
