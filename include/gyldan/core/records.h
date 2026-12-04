// Owning record factories; generated builders are kept inside the call.
#pragma once
#include <deque>
#include "gyldan/core/record_codec.h"
#include "gyldan/core/definition.h"

namespace gyldan::core {
using RecordKind = taut::RecordKind;

// Explicit generated-field boundary used by replay adapters.
struct RecordFields {
    static Value value(const taut::ModelValue &wire) {
        return record_detail::value(wire);
    }

    static Key key(const taut::ModelKey &wire) {
        return record_detail::key(wire);
    }

    static Version version(const std::vector<taut::Layer> &wire) {
        return record_detail::version(wire);
    }

    static Uuid uuid(std::string_view wire) {
        return record_detail::uuid(wire);
    }

    static ChangeNumber change(const taut::BigIntValue &wire) {
        return ChangeNumberCodec::from_external(record_detail::counter(wire));
    }

    static std::optional<KeyedPlacement> keyed_placement(const taut::Set &wire) {
        return record_detail::keyed_placement(wire);
    }

    static MapActivation activation(const taut::MapActivation &wire) {
        return record_detail::activation(wire);
    }
};
enum class ReplayEffect { effective, dropped };

struct ReplayDecision {
    OperationNumber operation;
    ReplayEffect effect;
};

namespace record_detail {
class Arena {
  public:
    std::string_view text(std::string_view value) {
        strings_.emplace_back(value);
        return strings_.back();
    }

    std::string_view id(const Uuid &value) {
        return text(std::string_view(reinterpret_cast<const char *>(value.bytes().data()),
                                     value.bytes().size()));
    }

    taut::BigIntValue counter(ChangeNumber n) {
        return count(ChangeNumberCodec::to_external(n));
    }

    taut::BigIntValue operation(OperationNumber n) {
        return count(NumericCodec::to_external(n));
    }

    std::vector<taut::Layer> version(const Version &value) {
        std::vector<taut::Layer> result;
        for (const auto &layer : value.layers()) {
            result.push_back({id(layer.handle), counter(layer.change)});
        }
        return result;
    }

    taut::PlacementToken token(PlacementToken value) {
        return {count(value.rank), id(value.origin)};
    }

    std::optional<std::string_view> recipe(const std::optional<PlacementRecipe> &value) {
        if (!value) {
            return std::nullopt;
        }
        return text(std::string_view(reinterpret_cast<const char *>(value->data()), value->size()));
    }

    taut::MapActivation activation(const MapActivation &value) {
        taut::MapActivation result{{id(value.owner.handle), counter(value.owner.change)},
                                   id(value.scope), version(value.before), id(value.instance),
                                   id(value.binding.concept_id), id(value.binding.definition),
                                   text(value.property), {}, {}};
        for (const auto &source : value.binding.sources) {
            result.binding_sources.push_back(
                {id(source.slot.instance), text(source.slot.property), key(source.slot.key),
                 {id(source.supplied_by.handle), counter(source.supplied_by.change)}});
        }
        for (const auto &entry : value.entries) {
            result.entries.push_back({key(entry.key), token(entry.incarnation),
                                      token(entry.placement.token), recipe(entry.placement.recipe)});
        }
        return result;
    }

    taut::ModelValue value(const Value &value) {
        taut::ModelValue out{};
        out.kind = static_cast<taut::ValueKind>(value.kind());
        switch (value.kind()) {
        case ValueKind::text: {
            out.text = text(value.as_string());
            break;
        }
        case ValueKind::integer: {
            out.integer = NumericCodec::to_external(value.as_integer());
            break;
        }
        case ValueKind::real: {
            out.real = floating(value.as_real());
            break;
        }
        case ValueKind::bigint: {
            out.bigint = big(value.as_bigint());
            break;
        }
        case ValueKind::boolean: {
            out.boolean = value.as_boolean();
            break;
        }
        case ValueKind::null: {
            break;
        }
        case ValueKind::reference: {
            if (value.as_reference()) {
                out.target = id(*value.as_reference());
            }
            break;
        }
        case ValueKind::bytes: {
            const auto &bytes = value.as_bytes();
            out.bytes = bytes.empty()
                            ? std::string_view{}
                            : std::string_view(reinterpret_cast<const char *>(bytes.data()),
                                               bytes.size());
            break;
        }
        }
        return out;
    }

    taut::ModelKey key(const Key &key) {
        taut::ModelKey out{};
        out.kind = static_cast<taut::KeyKind>(key.kind());
        switch (key.kind()) {
        case KeyKind::none: {
            break;
        }
        case KeyKind::boolean: {
            out.boolean = key.as_flag();
            break;
        }
        case KeyKind::integer: {
            out.integer = big(key.as_integer());
            break;
        }
        case KeyKind::real: {
            out.real = floating(key.as_real());
            break;
        }
        case KeyKind::text: {
            out.text = text(key.as_text());
            break;
        }
        }
        return out;
    }

  private:
    static taut::BigIntValue count(std::uint64_t value) {
        base::Bytes bytes;
        while (value != 0) {
            bytes.push_back(static_cast<std::uint8_t>(value & 255U));
            value >>= 8U;
        }
        std::reverse(bytes.begin(), bytes.end());
        return taut::BigIntValue::from_magnitude(false, std::move(bytes));
    }

    std::string_view floating(double value) {
        const auto bits = std::bit_cast<std::uint64_t>(value);
        std::string bytes;
        for (unsigned i = 8; i != 0; --i) {
            bytes.push_back(static_cast<char>((bits >> ((i - 1U) * 8U)) & 255U));
        }
        return text(bytes);
    }

    taut::BigInteger big(const BigInt &value) {
        const auto bytes = value.stored_magnitude();
        return {value.sign() == bigint::Sign::negative,
                text(std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size()))};
    }

    std::deque<std::string> strings_;
};
} // namespace record_detail

struct Records {
    static Record root(Uuid handle, std::string_view name) {
        record_detail::Arena a;
        taut::Record r{};
        r.kind = RecordKind::Root;
        r.root = taut::Root{a.id(handle), {}, a.text(name)};
        return Record::from_wire(r);
    }

    static Record child(Uuid child, Uuid parent, HandleMode mode, const Version &parent_view) {
        record_detail::Arena a;
        taut::Record r{};
        r.kind = RecordKind::Child;
        r.child = taut::Child{a.id(child),
                              {a.id(parent)},
                              mode == HandleMode::overlay ? 0 : 1,
                              a.version(parent_view)};
        return Record::from_wire(r);
    }

    static Record close(Uuid handle) {
        record_detail::Arena a;
        taut::Record r{};
        r.kind = RecordKind::Close;
        r.close = taut::Close{a.id(handle)};
        return Record::from_wire(r);
    }

    static Record begin(Uuid handle, const Version &view) {
        record_detail::Arena a;
        taut::Record r{};
        r.kind = RecordKind::Begin;
        r.begin = taut::Begin{a.id(handle), a.version(view)};
        return Record::from_wire(r);
    }

    static Record create(Uuid instance, Uuid concept_id) {
        record_detail::Arena a;
        taut::Record r{};
        r.kind = RecordKind::Create;
        r.create = taut::Create{a.id(instance), a.id(concept_id)};
        return Record::from_wire(r);
    }

    static Record set(const PropertyRef &property, const Value &value,
                      const std::optional<KeyedPlacement> &placement = std::nullopt) {
        require_property_name(property.property);
        record_detail::Arena a;
        taut::Record r{};
        r.kind = RecordKind::Set;
        r.set = taut::Set{a.id(property.instance), a.text(property.property), a.key(property.key),
                          a.value(value), {}, {}, {}};
        if (placement) {
            r.set->incarnation = a.token(placement->incarnation);
            if (placement->authored) {
                r.set->placement = a.token(placement->authored->token);
                r.set->repeat_recipe = a.recipe(placement->authored->recipe);
            }
        }
        return Record::from_wire(r);
    }

    static Record remove(const PropertyRef &property) {
        require_property_name(property.property);
        record_detail::Arena a;
        taut::Record r{};
        r.kind = RecordKind::Remove;
        r.remove =
            taut::Remove{a.id(property.instance), a.text(property.property), a.key(property.key)};
        return Record::from_wire(r);
    }

    static Record set_store(std::string_view property, const Key &key, const Value &value) {
        require_property_name(property);
        record_detail::Arena a;
        taut::Record r{};
        r.kind = RecordKind::SetStore;
        r.set_store = taut::SetStore{a.text(property), a.key(key), a.value(value)};
        return Record::from_wire(r);
    }

    static Record merge(Uuid source, Uuid destination, const Version &source_view,
                        const Version &destination_view) {
        record_detail::Arena a;
        taut::Record r{};
        r.kind = RecordKind::Merge;
        r.merge = taut::Merge{a.id(source), a.id(destination), a.version(source_view),
                              a.version(destination_view)};
        return Record::from_wire(r);
    }
};

struct Commits {
    static CommitBody with_activations(const CommitBody &current,
                                       const std::vector<MapActivation> &activations) {
        record_detail::Arena a;
        auto body = current.wire();
        for (const auto &activation : activations) {
            body.map_activations.push_back(a.activation(activation));
        }
        return CommitBody::from_wire(body);
    }

    static CommitBody make(std::optional<ChangeNumber> change, ChangeNumber after,
                           const std::vector<ReplayDecision> &decisions,
                           const std::vector<Uuid> &creations,
                           const std::vector<MapActivation> &activations = {}) {
        record_detail::Arena a;
        taut::CommitBody body{};
        if (change) {
            body.change = a.counter(*change);
        }
        body.after_change = a.counter(after);
        for (const auto &decision : decisions) {
            body.decisions.push_back(
                {a.operation(decision.operation), decision.effect == ReplayEffect::effective});
        }
        for (const auto &creation : creations) {
            body.creations.push_back(a.id(creation));
        }
        for (const auto &activation : activations) {
            body.map_activations.push_back(a.activation(activation));
        }
        return CommitBody::from_wire(body);
    }
};
} // namespace gyldan::core
