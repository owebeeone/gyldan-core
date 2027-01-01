// Core validation around the generated deterministic CBOR types.
#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <limits>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <type_traits>
#include "gyldan/base/bytes.h"
#include "gyldan/base/byte_quantity.h"
#include "gyldan/core/condition.h"
#include "gyldan/core/identities.h"
#include "gyldan/core/map_order.h"
#include <cpp/api.hpp>

namespace gyldan::core {
using RecordBytes = base::Bytes;
struct RecordEncodingTag;
using RecordEncodingVersion = Ordinal<RecordEncodingTag>;
inline constexpr auto record_encoding_version = RecordEncodingVersion::first().next().next().next().next();
struct ElementLimitTag;
struct DepthLimitTag;
using ElementLimit = Ordinal<ElementLimitTag>;
using DepthLimit = Ordinal<DepthLimitTag>;
inline constexpr std::uint64_t default_decode_items = 500'000;

enum class DecodeBudget { items, record_bytes, string_bytes, depth };

class DecodeBudgetExceeded : public base::Damaged {
    DecodeBudget budget_;
    std::uint64_t limit_;

  public:
    DecodeBudgetExceeded(DecodeBudget budget, std::uint64_t limit)
        : base::Damaged(base::Damage::invalid_value, "record decode budget"),
          budget_(budget), limit_(limit) {}

    DecodeBudget budget() const noexcept {
        return budget_;
    }

    std::uint64_t limit() const noexcept {
        return limit_;
    }
};

struct DecodeLimits {
    base::ByteCount record_bytes = base::ByteCount::mebibytes(16);
    base::ByteCount string_bytes = base::ByteCount::mebibytes(8);
    ElementLimit elements = NumericCodec::from_external<ElementLimit>(default_decode_items);
    DepthLimit depth = NumericCodec::from_external<DepthLimit>(32);
};

namespace record_detail {
[[noreturn]] inline void damage(base::Damage reason) {
    throw base::Damaged(reason);
}

struct DecodeUsage {
    std::uint64_t elements{};
    std::uint64_t string_bytes{};
    std::uint64_t depth{};
};

inline void require_budget(DecodeBudget budget, std::uint64_t used, std::uint64_t limit) {
    if (used > limit) {
        throw DecodeBudgetExceeded(budget, limit);
    }
}

// Encoding 5 has a fixed, consecutive decision table at commit field 3.
// Keep its byte range outside the general CBOR tree. The canonical document
// and the generated wire type remain unchanged.
struct DecisionSpan {
    std::size_t first{};
    std::size_t end{};
    std::size_t count{};
};

// Allocation-free structural pass, before the external decoder allocates a tree.
class Preflight {
  public:
    Preflight(base::ByteView bytes, const DecodeLimits &limits) : bytes_(bytes), limits_(limits) {}

    DecodeUsage run(DecisionSpan *table = nullptr) {
        table_ = table;
        require_budget(DecodeBudget::record_bytes, bytes_.size(),
                       base::NumberAccess::raw(limits_.record_bytes));
        item(0);
        if (offset_ != bytes_.size()) {
            damage(base::Damage::trailing_bytes);
        }
        return usage_;
    }

    // Only called after the entire input has passed preflight. No reserve
    // based on an unverified declared count. Each row costs at least 7 bytes.
    void materialize(const DecisionSpan &table, std::vector<taut::Decision> &rows) {
        offset_ = table.first;
        rows.reserve(table.count);
        decisions(&rows);
        if (offset_ != table.end || rows.size() != table.count) {
            damage(base::Damage::inconsistent);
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

    std::size_t decisions(std::vector<taut::Decision> *rows) {
        const auto initial = byte();
        if ((initial >> 5U) != 4) {
            damage(base::Damage::invalid_value);
        }
        const auto count = argument(static_cast<std::uint8_t>(initial & 31U));
        if (count > (bytes_.size() - offset_) / 7) {
            damage(base::Damage::cut_short);
        }
        nest(1); // array in the commit map
        if (count) {
            nest(2); // decision map
            nest(3); // nonnegative bignum tag
        }
        for (std::uint64_t index = 0; index < count; ++index) {
            if (byte() != 0xa2 || byte() != 1 || byte() != 0xc2) {
                damage(base::Damage::invalid_value);
            }
            const auto head = byte();
            if (head < 0x41 || head > 0x48) {
                damage(base::Damage::invalid_value);
            }
            const auto width = static_cast<std::size_t>(head - 0x40);
            require_budget(DecodeBudget::string_bytes, width,
                           base::NumberAccess::raw(limits_.string_bytes));
            usage_.string_bytes = std::max<std::uint64_t>(usage_.string_bytes, width);
            const auto start = offset_;
            std::uint64_t ordinal = 0;
            for (std::size_t i = 0; i < width; ++i) {
                ordinal = (ordinal << 8U) | byte();
            }
            if (bytes_[start] == 0 || ordinal != index + 1 || byte() != 2) {
                damage(base::Damage::invalid_value);
            }
            const auto effect = byte();
            if (effect != 0xf4 && effect != 0xf5) {
                damage(base::Damage::invalid_value);
            }
            if (rows) {
                rows->push_back({taut::BigIntValue::from_argument(false, bytes_.subspan(start, width)),
                                 effect == 0xf5});
            }
        }
        return static_cast<std::size_t>(count);
    }

    void item(std::uint64_t depth) {
        const auto item_limit = NumericCodec::to_external(limits_.elements);
        require_budget(DecodeBudget::items, ++usage_.elements, item_limit);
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
            if (count > bytes_.size() - offset_) {
                damage(base::Damage::cut_short);
            }
            require_budget(DecodeBudget::string_bytes, count,
                           base::NumberAccess::raw(limits_.string_bytes));
            usage_.string_bytes = std::max(usage_.string_bytes, count);
            offset_ += static_cast<std::size_t>(count);
            return;
        }
        if (major == 6) {
            if (count != 2 && count != 3) {
                damage(base::Damage::unknown_kind);
            }
            nest(depth);
            item(depth + 1);
            return;
        }
        if (major != 4 && major != 5) {
            damage(base::Damage::unknown_kind);
        }
        nest(depth);
        // Every child needs at least one byte; division avoids overflow for maps.
        if (major == 5 && count > 10) {
            damage(base::Damage::invalid_value);
        }
        const auto per_entry = major == 5 ? 2U : 1U;
        if (count > (bytes_.size() - offset_) / per_entry) {
            damage(base::Damage::cut_short);
        }
        if (count > (item_limit - usage_.elements) / per_entry) {
            throw DecodeBudgetExceeded(DecodeBudget::items, item_limit);
        }
        for (std::uint64_t i = 0; i < count; ++i) {
            const auto key = offset_;
            item(depth + 1);
            if (major == 5) {
                if (table_ && depth == 0 && count == 5 && i == 2 && bytes_[key] == 3) {
                    // Charge the array node. Its children never enter the tree.
                    require_budget(DecodeBudget::items, ++usage_.elements, item_limit);
                    table_->first = offset_;
                    table_->count = decisions(nullptr);
                    table_->end = offset_;
                } else {
                    item(depth + 1);
                }
            }
        }
    }

    void nest(std::uint64_t depth) {
        const auto limit = std::min<std::uint64_t>(32, NumericCodec::to_external(limits_.depth));
        const auto nested = depth + 1;
        require_budget(DecodeBudget::depth, nested, limit);
        usage_.depth = std::max(usage_.depth, nested);
    }

    base::ByteView bytes_;
    const DecodeLimits &limits_;
    std::size_t offset_{};
    DecodeUsage usage_;
    DecisionSpan *table_ = nullptr;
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

inline Version version(const taut::CaptureGraph &graph) {
    try {
        return Version(graph);
    } catch (const ValueError &) {
        damage(base::Damage::invalid_value);
    }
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
        static_cast<unsigned>(v.boolean.has_value()) + static_cast<unsigned>(v.target.has_value()) +
        static_cast<unsigned>(v.bytes.has_value());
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
    case taut::ValueKind::Bytes: {
        if (v.bytes) {
            const auto bytes = base::view_of(*v.bytes);
            return Value::bytes(base::Bytes(bytes.begin(), bytes.end()));
        }
        break;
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

inline LayerChange coordinate(const taut::Layer &layer) {
    return {uuid(layer.handle), ChangeNumberCodec::from_external(counter(layer.change))};
}

inline PlacementToken token(const taut::PlacementToken &wire) {
    const auto rank = counter(wire.rank);
    if (rank == 0) {
        damage(base::Damage::invalid_value);
    }
    return {rank, uuid(wire.origin)};
}

inline std::optional<PlacementRecipe> recipe(std::optional<std::string_view> bytes) {
    if (!bytes) {
        return std::nullopt;
    }
    PlacementRecipe result{};
    if (bytes->size() != result.size()) {
        damage(base::Damage::invalid_value);
    }
    std::ranges::copy(base::view_of(*bytes), result.begin());
    return result;
}

inline std::optional<KeyedPlacement> keyed_placement(const taut::Set &wire) {
    if (!wire.incarnation) {
        if (wire.key.kind != taut::KeyKind::None || wire.placement || wire.repeat_recipe) {
            damage(base::Damage::invalid_value);
        }
        return std::nullopt;
    }
    if (wire.key.kind == taut::KeyKind::None || (!wire.placement && wire.repeat_recipe)) {
        damage(base::Damage::invalid_value);
    }
    return KeyedPlacement{
        token(*wire.incarnation),
        wire.placement ? std::optional(MapPlacement{token(*wire.placement), recipe(wire.repeat_recipe)})
                       : std::nullopt};
}

inline MapActivation activation(const taut::MapActivation &wire) {
    auto result = MapActivation{coordinate(wire.owner),
                                uuid(wire.scope),
                                version(wire.before),
                                uuid(wire.instance),
                                {uuid(wire.concept_id), uuid(wire.definition), {}},
                                std::string(wire.property),
                                {}};
    property(result.property);
    if (result.before.layers().front().handle != result.scope || wire.binding_sources.empty()) {
        damage(base::Damage::invalid_value);
    }
    const auto &before = result.before.layers();
    const auto owner = std::ranges::find(before, result.owner.handle, &LayerChange::handle);
    if (std::ranges::count(before, result.owner.handle, &LayerChange::handle) != 1 ||
        owner->change ==
            ChangeNumberCodec::from_external(std::numeric_limits<std::uint64_t>::max()) ||
        owner->change.next() != result.owner.change) {
        damage(base::Damage::invalid_value);
    }
    std::set<std::tuple<Uuid, std::string, Key>> proof_slots;
    for (const auto &source : wire.binding_sources) {
        property(source.property);
        PropertyRef slot{uuid(source.instance), std::string(source.property), key(source.key)};
        const auto supplied = coordinate(source.supplied_by);
        auto limit = ChangeNumber::before_first();
        for (const auto &coordinate : before) {
            if (coordinate.handle == supplied.handle) {
                limit = std::max(limit, coordinate.change);
            }
        }
        if (supplied.handle == result.owner.handle) {
            limit = result.owner.change;
        }
        if (supplied.change == ChangeNumber::before_first() || supplied.change > limit ||
            !proof_slots.emplace(slot.instance, slot.property, slot.key).second) {
            damage(base::Damage::invalid_value);
        }
        result.binding.sources.push_back({std::move(slot), supplied});
    }
    const auto &proof = result.binding.sources;
    if (proof.size() < 2) {
        damage(base::Damage::missing);
    }
    auto concept_id = result.binding.concept_id;
    for (std::size_t index = 0; index + 2 < proof.size(); ++index) {
        const auto &edge = proof[index].slot;
        if (edge.instance != concept_id || edge.property != "extends" || edge.key.kind() != KeyKind::text) {
            damage(base::Damage::invalid_value);
        }
        try {
            concept_id = Uuid::parse(edge.key.as_text());
        } catch (const base::InvalidArgument &) {
            damage(base::Damage::invalid_value);
        }
        if (concept_id.text() != edge.key.as_text()) {
            damage(base::Damage::not_canonical);
        }
    }
    const auto &attachment = proof[proof.size() - 2].slot;
    const auto &shape = proof.back().slot;
    if (attachment != PropertyRef{concept_id, "properties", Key::text(result.property)} ||
        shape != PropertyRef{result.binding.definition, "shape", Key::none()}) {
        damage(base::Damage::invalid_value);
    }
    std::set<Key> keys;
    std::set<PlacementToken> incarnations;
    for (const auto &wire_entry : wire.entries) {
        MapActivationEntry row{key(wire_entry.key), token(wire_entry.incarnation),
                               {token(wire_entry.placement), recipe(wire_entry.repeat_recipe)}};
        if (row.key.kind() == KeyKind::none || !keys.insert(row.key).second ||
            !incarnations.insert(row.incarnation).second ||
            (!result.entries.empty() && result.entries.back().placement.token >= row.placement.token)) {
            damage(base::Damage::invalid_value);
        }
        result.entries.push_back(std::move(row));
    }
    return result;
}

inline void validate(const taut::MapActivation &wire) {
    (void)activation(wire);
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
        if (r.child->links.empty()) {
            damage(base::Damage::invalid_value);
        }
        std::set<Uuid> parents;
        for (const auto &link : r.child->links) {
            const auto parent = uuid(link.parent);
            const auto ancestry = version(link.capture);
            if (!parents.insert(parent).second || link.mode < 0 || link.mode > 1 ||
                parent != ancestry.layers().front().handle ||
                std::ranges::find(ancestry.layers(), id, &LayerChange::handle) !=
                    ancestry.layers().end()) {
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
        (void)keyed_placement(*r.set);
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
        if (!body.decisions.empty() || !body.creations.empty() || !body.map_activations.empty()) {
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
    std::optional<std::tuple<Uuid, Uuid, Uuid, std::string>> previous_activation;
    std::set<std::tuple<Uuid, Uuid, std::string>> collections;
    for (const auto &wire : body.map_activations) {
        const auto row = activation(wire);
        const auto current = std::tuple(row.scope, row.instance, row.binding.definition, row.property);
        if (!body.change || row.owner.change != ChangeNumberCodec::from_external(counter(*body.change)) ||
            (previous_activation && *previous_activation >= current) ||
            !collections.emplace(row.scope, row.instance, row.property).second) {
            damage(base::Damage::invalid_value);
        }
        previous_activation = current;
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
        record_detail::DecisionSpan table;
        constexpr bool commit = std::is_same_v<Wire, taut::CommitBody>;
        const auto usage = record_detail::Preflight(bytes, limits).run(commit ? &table : nullptr);
        auto state = std::make_shared<State>();
        state->usage = usage;
        state->bytes.assign(bytes.begin(), bytes.end());
        const auto &input = state->bytes;
        base::ByteView encoded = input;
        if constexpr (commit) {
          if (table.count) {
            // Generated string views borrow from this compact backing for
            // the lifetime of the document, including creation UUIDs.
            auto &metadata = state->metadata;
            metadata.reserve(input.size() - (table.end - table.first) + 1);
            metadata.insert(metadata.end(), input.data(), input.data() + table.first);
            metadata.push_back(0x80);
            metadata.insert(metadata.end(), input.data() + table.end, input.data() + input.size());
            encoded = metadata;
          }
        }
        const auto text = std::string_view(reinterpret_cast<const char *>(encoded.data()),
                                           encoded.size());
        auto tree = taut::try_decode(text, static_cast<std::size_t>(std::min<std::uint64_t>(
                                               32, NumericCodec::to_external(limits.depth))));
        if (!tree) {
            record_detail::fail(tree.error);
        }
        auto result = Wire::try_from_cbor(tree.value);
        if (!result) {
            record_detail::fail(result.error);
        }
        if constexpr (commit) {
            if (table.count) {
                record_detail::Preflight(input, limits).materialize(table, result.value.decisions);
            }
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

    // Recheck an immutable document's structural budget without decoding it again.
    void require_decode_limits(const DecodeLimits &limits = {}) const {
        const auto &document = state();
        using record_detail::require_budget;
        require_budget(DecodeBudget::record_bytes, document.bytes.size(),
                       base::NumberAccess::raw(limits.record_bytes));
        require_budget(DecodeBudget::string_bytes, document.usage.string_bytes,
                       base::NumberAccess::raw(limits.string_bytes));
        require_budget(DecodeBudget::items, document.usage.elements,
                       NumericCodec::to_external(limits.elements));
        require_budget(DecodeBudget::depth, document.usage.depth,
                       std::min<std::uint64_t>(32, NumericCodec::to_external(limits.depth)));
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
    struct CommitBacking {
        RecordBytes metadata;
    };
    struct EmptyBacking {};
    struct State : std::conditional_t<std::is_same_v<Wire, taut::CommitBody>,
                                      CommitBacking, EmptyBacking> {
        RecordBytes bytes;
        Wire wire{};
        record_detail::DecodeUsage usage;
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
