// Upgrade-only view of a validated, owning encoding-5 unit. The source
// remains subject to its original decode budgets. No destination arrays.
#pragma once
#include <gyldan/core/recorded_unit.h>
#include <gyldan/core/transaction_stream_codec.h>

namespace gyldan::core::stream {
namespace legacy_detail {
using Unit = std::shared_ptr<const RecordedUnit>;

struct Operations : Cursor<Operation> {
    Unit unit;
    std::size_t index = 1;

    std::optional<Operation> next() override {
        if (index == unit->records().size()) {
            return {};
        }
        return Operation{NumericCodec::from_external<OperationNumber>(index),
                         unit->records()[index++]};
    }
};

struct Rows : Cursor<Metadata> {
    Unit unit;
    std::size_t decision{}, creation{}, group{}, source{}, entry{};
    bool opened{};

    std::optional<Metadata> next() override {
        auto &body = unit->commit().wire();
        if (decision < body.decisions.size()) {
            auto &d = body.decisions[decision++];
            return ReplayDecision{NumericCodec::from_external<OperationNumber>(decision),
                                  d.effective ? ReplayEffect::effective : ReplayEffect::dropped};
        }
        if (creation < body.creations.size()) {
            auto id = RecordFields::uuid(body.creations[creation++]);
            return Creation{creation, id};
        }
        while (group < body.map_activations.size()) {
            auto &a = body.map_activations[group];
            if (!opened) {
                opened = true;
                return metadata_detail::header(a, a.binding_sources.size(), a.entries.size());
            }
            if (source < a.binding_sources.size()) {
                return metadata_detail::binding(a.binding_sources[source++]);
            }
            if (entry < a.entries.size()) {
                return metadata_detail::element(a.entries[entry++]);
            }
            ++group;
            opened = false;
            source = entry = 0;
        }
        return {};
    }
};

template <class T, class Reader> struct View : Sequence<T> {
    Unit unit;

    explicit View(Unit u) : unit(std::move(u)) {}

    std::unique_ptr<Cursor<T>> open() const override {
        auto r = std::make_unique<Reader>();
        r->unit = unit;
        return r;
    }
};

class Converted final : public Change {
    View<Operation, Operations> operations_;
    View<Metadata, Rows> metadata_;
    Commit commit_;

  public:
    Converted(Uuid owner, Unit u)
        : operations_(u), metadata_(u),
          commit_{owner,
                  u->transaction_uuid(),
                  RecordFields::change(u->commit().wire().after_change),
                  {},
                  {}} {
        auto &b = u->commit().wire();
        if (b.change) {
            commit_.change = RecordFields::change(*b.change);
        }
        auto &t = commit_.totals;
        t = {b.decisions.size(), b.creations.size(), b.map_activations.size(), 0, 0};
        // Disjoint rows in a single resident source bound both sums.
        for (auto &a : b.map_activations) {
            t.sources += a.binding_sources.size();
            t.entries += a.entries.size();
        }
    }

    const Record &opening() const override {
        return operations_.unit->records().front();
    }

    const Commit &commit() const override {
        return commit_;
    }

    const Sequence<Operation> &operations() const override {
        return operations_;
    }

    const Sequence<Metadata> &metadata() const override {
        return metadata_;
    }
};
} // namespace legacy_detail

inline std::shared_ptr<const Change> from_encoding5(Uuid journal_owner,
                                                    std::shared_ptr<const RecordedUnit> unit) {
    return std::make_shared<legacy_detail::Converted>(journal_owner, std::move(unit));
}
} // namespace gyldan::core::stream
