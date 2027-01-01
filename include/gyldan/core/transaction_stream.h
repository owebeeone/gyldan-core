// Logical exchange only. Neither a physical journal nor an encoding selection.
#pragma once
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <gyldan/core/map_order.h>
#include <gyldan/core/records.h>

namespace gyldan::core::stream {
// Each cursor pins one immutable generation. Each result owns its data.
// Empty means clean exhaustion. Errors throw and invalidate that cursor.
template <class T> struct Cursor {
    virtual ~Cursor() = default;
    virtual std::optional<T> next() = 0;
};

template <class T> struct Sequence {
    virtual ~Sequence() = default;
    // Independent cursors start at the same first item, including after EOF.
    virtual std::unique_ptr<Cursor<T>> open() const = 0;
};

struct Operation {
    OperationNumber number;
    Record record;
};

struct Creation {
    std::uint64_t rank; // one-based, independent of operation order
    Uuid instance;
};

// Followed by exactly source_count binding sources and entry_count entries.
// No MapBinding::sources or MapActivation::entries vector crosses this boundary.
struct Activation {
    LayerChange owner;
    Uuid scope;
    Version before;
    Uuid instance;
    Uuid concept_id;
    Uuid definition;
    std::string property;
    std::uint64_t source_count;
    std::uint64_t entry_count;
};

// In order, one decision per operation, creation ranks, then activation groups.
// Codecs pack these logical items into bounded ranges and own physical counts.
using Metadata = std::variant<ReplayDecision, Creation, Activation, BindingSource,
                              MapActivationEntry>;

struct Totals {
    std::uint64_t operations;
    std::uint64_t creations;
    std::uint64_t activations;
    std::uint64_t sources;
    std::uint64_t entries;
};

struct Commit {
    Uuid journal_owner;
    Uuid attempt;
    ChangeNumber after_change;
    std::optional<ChangeNumber> change;
    Totals totals;
};

// A frozen change. Opening is separate from numbered operations.
// Both sequences must be repeatable without materializing the transaction.
struct Change {
    virtual ~Change() = default;
    virtual const Record &opening() const = 0;
    virtual const Commit &commit() const = 0;
    virtual const Sequence<Operation> &operations() const = 0;
    virtual const Sequence<Metadata> &metadata() const = 0;
};
} // namespace gyldan::core::stream
