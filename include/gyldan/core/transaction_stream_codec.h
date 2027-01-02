// Candidate logical metadata only. Physical chunk admission, opening/operation
// matching and indexed uniqueness checks belong to Journal and replay.
#pragma once
#include <utility>
#include <gyldan/core/transaction_stream.h>

namespace gyldan::core::stream {
namespace metadata_detail {
using Count = std::uint64_t;
inline constexpr Count decision_page = 32768, creation_page = 4096;

enum Kind : std::uint8_t { decisions = 1, creations, activation, source, entry, terminal };

inline void check(bool ok) {
    if (!ok) {
        record_detail::damage(base::Damage::invalid_value);
    }
}

inline void put(base::Bytes &out, Count n) {
    for (int shift = 56; shift >= 0; shift -= 8) {
        out.push_back(static_cast<std::uint8_t>(n >> shift));
    }
}

struct Input {
    base::ByteView bytes;

    base::ByteView take(std::size_t n) {
        check(n <= bytes.size());
        auto value = bytes.first(n);
        bytes = bytes.subspan(n);
        return value;
    }

    Count number() {
        Count n{};
        for (auto byte : take(8)) {
            n = (n << 8) | byte;
        }
        return n;
    }

    Uuid id() {
        Uuid::Bytes data;
        std::ranges::copy(take(data.size()), data.begin());
        return Uuid::from_bytes(data);
    }
};

inline Count pages(Count n, Count size) {
    return n / size + (n % size != 0);
}

// Canonical full pages except for each final remainder. Activation headers,
// sources and entries each consume one document, even for a single hot map.
inline base::Bytes seal(const Commit &c) {
    const auto &t = c.totals;
    auto after = ChangeNumberCodec::to_external(c.after_change);
    if (c.change) {
        check(after != UINT64_MAX && *c.change == c.after_change.next() && t.operations > 0);
    } else {
        check(!t.operations && !t.creations && !t.activations && !t.sources && !t.entries);
    }
    check(t.creations <= t.operations && t.activations <= t.sources / 2 &&
          (t.activations || (!t.sources && !t.entries)));
    base::Bytes out{terminal};
    base::append(out, c.journal_owner.bytes());
    base::append(out, c.attempt.bytes());
    put(out, after);
    put(out, c.change ? ChangeNumberCodec::to_external(*c.change) : 0);
    put(out, t.operations);
    put(out, t.creations);
    put(out, t.activations);
    put(out, t.sources);
    put(out, t.entries);
    put(out, pages(t.operations, decision_page));
    put(out, pages(t.creations, creation_page));
    // Include opening and terminal. Fail before a physical ordinal could wrap.
    Count chunks = 2;
    for (auto n : {t.operations, pages(t.operations, decision_page),
                   pages(t.creations, creation_page), t.activations, t.sources, t.entries}) {
        check(n <= UINT32_MAX - chunks);
        chunks += n;
    }
    put(out, chunks);
    return out;
}

inline Commit unseal(base::ByteView bytes) {
    Input in{bytes};
    check(in.take(1)[0] == terminal);
    Commit c{in.id(), in.id(), ChangeNumberCodec::from_external(in.number()), {}, {}};
    if (auto change = in.number()) {
        c.change = ChangeNumberCodec::from_external(change);
    }
    c.totals = {in.number(), in.number(), in.number(), in.number(), in.number()};
    check(std::ranges::equal(bytes, seal(c)));
    return c;
}

inline Activation header(const taut::MapActivation &a, Count sources, Count entries) {
    return {record_detail::coordinate(a.owner),
            RecordFields::uuid(a.scope),
            RecordFields::version(a.before),
            RecordFields::uuid(a.instance),
            RecordFields::uuid(a.concept_id),
            RecordFields::uuid(a.definition),
            std::string(a.property),
            sources,
            entries};
}

inline BindingSource binding(const taut::BindingSource &s) {
    return {{RecordFields::uuid(s.instance), std::string(s.property), RecordFields::key(s.key)},
            record_detail::coordinate(s.supplied_by)};
}

inline MapActivationEntry element(const taut::ActivationEntry &e) {
    return {RecordFields::key(e.key),
            record_detail::token(e.incarnation),
            {record_detail::token(e.placement), record_detail::recipe(e.repeat_recipe)}};
}

template <class Wire> Wire document(base::ByteView bytes) {
    record_detail::Preflight(bytes, {}).run();
    auto tree = taut::try_decode(
        std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size()), 32);
    if (!tree) {
        record_detail::fail(tree.error);
    }
    auto result = Wire::try_from_cbor(tree.value);
    if (!result) {
        record_detail::fail(result.error);
    }
    check(std::ranges::equal(bytes, record_detail::bytes(result.value)));
    return std::move(result.value);
}

struct Groups {
    std::optional<Activation> current;
    std::optional<Uuid> concept_id;
    std::optional<PlacementToken> placement;
    Count sources{}, entries{};

    bool complete() const {
        return !current || (sources == current->source_count && entries == current->entry_count);
    }

    void begin(const Activation &a, const Commit &c, const Totals &seen) {
        check(complete() && seen.activations < c.totals.activations && a.source_count >= 2 &&
              a.source_count <= c.totals.sources - seen.sources &&
              a.entry_count <= c.totals.entries - seen.entries && !a.property.empty() &&
              a.owner.handle == c.journal_owner && a.owner.change == c.change);
        const auto &layers = a.before.layers();
        check(layers.front().handle == a.scope &&
              std::ranges::count(layers, a.owner.handle, &LayerChange::handle) == 1 &&
              std::ranges::find(layers, a.owner.handle, &LayerChange::handle)->change ==
                  c.after_change);
        auto order = [](const Activation &h) {
            return std::tie(h.scope, h.instance, h.definition, h.property);
        };
        check(!current || order(*current) < order(a));
        current = a;
        concept_id = a.concept_id;
        placement.reset();
        sources = entries = 0;
    }

    void accept(const BindingSource &s) {
        check(current && sources < current->source_count);
        auto limit = ChangeNumber::before_first();
        for (const auto &layer : current->before.layers()) {
            if (layer.handle == s.supplied_by.handle) {
                limit = std::max(limit, layer.change);
            }
        }
        if (s.supplied_by.handle == current->owner.handle) {
            limit = current->owner.change;
        }
        check(s.supplied_by.change != ChangeNumber::before_first() &&
              s.supplied_by.change <= limit);
        const auto &slot = s.slot;
        auto left = current->source_count - sources;
        if (left > 2) {
            check(slot.instance == *concept_id && slot.property == "extends" &&
                  slot.key.kind() == KeyKind::text);
            try {
                concept_id = Uuid::parse(slot.key.as_text());
            } catch (const base::InvalidArgument &) {
                record_detail::damage(base::Damage::invalid_value);
            }
            check(concept_id->text() == slot.key.as_text());
        } else if (left == 2) {
            check(slot.instance == *concept_id && slot.property == "properties" &&
                  slot.key.kind() == KeyKind::text && slot.key.as_text() == current->property);
        } else {
            check(slot.instance == current->definition && slot.property == "shape" &&
                  slot.key.kind() == KeyKind::none);
        }
        ++sources;
    }

    void accept(const MapActivationEntry &e) {
        check(current && sources == current->source_count && entries < current->entry_count &&
              e.key.kind() != KeyKind::none && e.incarnation.rank && e.placement.token.rank &&
              (!placement || *placement < e.placement.token));
        placement = e.placement.token;
        ++entries;
    }
};
} // namespace metadata_detail

// Treat observations as provisional until finish succeeds. Abandon on any error.
class MetadataDecoder {
    Commit c_;
    Totals seen_{};
    metadata_detail::Groups groups_;
    std::uint64_t effective_{};
    base::Bytes packed_;
    std::optional<Metadata> single_;
    metadata_detail::Count left_{}, index_{};
    std::size_t offset_{};
    bool failed_{};

  public:
    explicit MetadataDecoder(base::ByteView terminal_bytes)
        : c_(metadata_detail::unseal(terminal_bytes)) {}

    const Commit &commit() const noexcept {
        return c_;
    }

  private:
    // Validate the whole page header before yielding any of its items. The
    // payload is either a packed range or one decoded activation item.
    base::ByteView begin_page(base::ByteView bytes) {
        using namespace metadata_detail;
        check(!failed_ && !left_ && !single_);
        index_ = 0;
        record_detail::require_budget(DecodeBudget::record_bytes, bytes.size(),
                                      base::NumberAccess::raw(DecodeLimits{}.record_bytes));
        Input in{bytes};
        const auto tag = in.take(1)[0];
        const auto &t = c_.totals;
        if (seen_.operations < t.operations) {
            const auto n = std::min(decision_page, t.operations - seen_.operations);
            check(tag == decisions && in.number() == seen_.operations + 1 && in.number() == n &&
                  in.bytes.size() == (n + 7) / 8 && (n % 8 == 0 || !(in.bytes.back() >> (n % 8))));
            left_ = n;
            return in.bytes;
        } else if (seen_.creations < t.creations) {
            const auto n = std::min(creation_page, t.creations - seen_.creations);
            check(tag == creations && in.number() == seen_.creations + 1 && in.number() == n &&
                  in.bytes.size() == 16 * n);
            left_ = n;
            return in.bytes;
        } else if (groups_.complete()) {
            check(tag == activation && in.number() == seen_.activations + 1);
            auto ns = in.number(), ne = in.number();
            auto wire = document<taut::MapActivation>(in.bytes);
            check(wire.binding_sources.empty() && wire.entries.empty());
            auto a = header(wire, ns, ne);
            groups_.begin(a, c_, seen_);
            ++seen_.activations;
            single_.emplace(std::move(a));
        } else if (groups_.sources < groups_.current->source_count) {
            check(tag == source && in.number() == seen_.activations &&
                  in.number() == groups_.sources + 1);
            auto s = binding(document<taut::BindingSource>(in.bytes));
            groups_.accept(s);
            ++seen_.sources;
            single_.emplace(std::move(s));
        } else {
            check(tag == entry && in.number() == seen_.activations &&
                  in.number() == groups_.entries + 1);
            auto e = element(document<taut::ActivationEntry>(in.bytes));
            groups_.accept(e);
            ++seen_.entries;
            single_.emplace(std::move(e));
        }
        return {};
    }

    Metadata unpack(base::ByteView payload) {
        const auto i = index_++;
        --left_;
        if (seen_.operations < c_.totals.operations) {
            const bool on = ((payload[i / 8] >> (i % 8)) & 1) != 0;
            effective_ += on;
            return ReplayDecision{NumericCodec::from_external<OperationNumber>(++seen_.operations),
                                  on ? ReplayEffect::effective : ReplayEffect::dropped};
        }
        return Creation{++seen_.creations, metadata_detail::Input{payload.subspan(i * 16)}.id()};
    }

  public:
    template <class Emit> void consume(base::ByteView bytes, Emit &&emit) {
        const auto payload = begin_page(bytes);
        failed_ = true;
        if (single_) {
            emit(std::move(*single_));
            single_.reset();
        }
        while (left_) {
            emit(unpack(payload));
        }
        failed_ = false;
    }

    // Pull interface. Drain each page before loading another. Keep packed
    // bytes owned until the final item, with no borrowed span across moves.
    void load(base::Bytes bytes) {
        try {
            const auto payload = begin_page(bytes);
            if (left_) {
                offset_ = bytes.size() - payload.size();
                packed_ = std::move(bytes);
            }
        } catch (...) {
            failed_ = true;
            throw;
        }
    }

    std::optional<Metadata> next() {
        metadata_detail::check(!failed_);
        if (!left_) {
            return std::exchange(single_, std::nullopt);
        }
        metadata_detail::check(packed_.size() > offset_);
        auto result = unpack(base::ByteView(packed_).subspan(offset_));
        if (!left_) {
            base::Bytes{}.swap(packed_);
        }
        return result;
    }

    void finish() const {
        const auto &t = c_.totals;
        metadata_detail::check(!failed_ && !left_ && !single_ && groups_.complete() &&
                               (!c_.change || effective_) && effective_ >= t.creations &&
                               seen_.operations == t.operations && seen_.creations == t.creations &&
                               seen_.activations == t.activations && seen_.sources == t.sources &&
                               seen_.entries == t.entries);
    }
};

// All emitted spans expire on return from the callback. Only a successful
// return supplies the terminal. A partially emitted attempt must be abandoned.
template <class Emit>
base::Bytes encode_metadata(const Commit &c, const Sequence<Metadata> &sequence, Emit &&emit) {
    using namespace metadata_detail;
    auto result = seal(c);
    auto cursor = sequence.open();
    auto next = [&]() {
        auto item = cursor->next();
        check(item.has_value());
        return std::move(*item);
    };
    Count effective{};
    for (Count done = 0; done < c.totals.operations;) {
        auto n = std::min(decision_page, c.totals.operations - done);
        base::Bytes out{decisions};
        put(out, done + 1);
        put(out, n);
        auto start = out.size();
        out.resize(start + (n + 7) / 8);
        for (Count i = 0; i < n; ++i) {
            auto item = next();
            auto d = std::get_if<ReplayDecision>(&item);
            check(d && NumericCodec::to_external(d->operation) == ++done);
            if (d->effect == ReplayEffect::effective) {
                ++effective;
                out[start + i / 8] |= static_cast<std::uint8_t>(1U << (i % 8));
            } else {
                check(d->effect == ReplayEffect::dropped);
            }
        }
        emit(base::ByteView(out));
    }
    check((!c.change || effective) && effective >= c.totals.creations);
    for (Count done = 0; done < c.totals.creations;) {
        auto n = std::min(creation_page, c.totals.creations - done);
        base::Bytes out{creations};
        put(out, done + 1);
        put(out, n);
        out.reserve(out.size() + 16 * n);
        for (Count i = 0; i < n; ++i) {
            auto item = next();
            auto row = std::get_if<Creation>(&item);
            check(row && row->rank == ++done);
            base::append(out, row->instance.bytes());
        }
        emit(base::ByteView(out));
    }
    Groups group;
    Totals seen{};
    while (auto item = cursor->next()) {
        record_detail::Arena arena;
        base::Bytes out;
        auto write = [&](const auto &wire) {
            auto data = record_detail::bytes(wire);
            record_detail::Preflight(data, {}).run();
            record_detail::require_budget(DecodeBudget::record_bytes, data.size() + out.size(),
                                          base::NumberAccess::raw(DecodeLimits{}.record_bytes));
            base::append(out, data);
            emit(base::ByteView(out));
        };
        if (auto a = std::get_if<Activation>(&*item)) {
            group.begin(*a, c, seen);
            out.push_back(activation);
            put(out, ++seen.activations);
            put(out, a->source_count);
            put(out, a->entry_count);
            write(taut::MapActivation{{arena.id(a->owner.handle), arena.counter(a->owner.change)},
                                      arena.id(a->scope),
                                      arena.version(a->before),
                                      arena.id(a->instance),
                                      arena.id(a->concept_id),
                                      arena.id(a->definition),
                                      arena.text(a->property),
                                      {},
                                      {}});
        } else if (auto s = std::get_if<BindingSource>(&*item)) {
            group.accept(*s);
            ++seen.sources;
            out.push_back(source);
            put(out, seen.activations);
            put(out, group.sources);
            write(taut::BindingSource{
                arena.id(s->slot.instance),
                arena.text(s->slot.property),
                arena.key(s->slot.key),
                {arena.id(s->supplied_by.handle), arena.counter(s->supplied_by.change)}});
        } else {
            auto e = std::get_if<MapActivationEntry>(&*item);
            check(e != nullptr);
            group.accept(*e);
            ++seen.entries;
            out.push_back(entry);
            put(out, seen.activations);
            put(out, group.entries);
            write(taut::ActivationEntry{arena.key(e->key), arena.token(e->incarnation),
                                        arena.token(e->placement.token),
                                        arena.recipe(e->placement.recipe)});
        }
    }
    check(group.complete() && seen.activations == c.totals.activations &&
          seen.sources == c.totals.sources && seen.entries == c.totals.entries);
    return result;
}
} // namespace gyldan::core::stream
