// Owned item-history views. Providers supply captured model state, never a Handle.at projection.
#pragma once
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>
#include "gyldan/core/cursor.h"

namespace gyldan::core {
struct HistoryTraits : FoundationTraits {
    using value_type = Value;
    using key_type = Key;
    using property_reading_type = PropertyReading;
    using layer_change_type = LayerChange;
};

template <class Traits = HistoryTraits> class BasicHistorySnapshotProvider {
  public:
    using Uuid = typename Traits::uuid_type;
    using Value = typename Traits::value_type;
    using Key = typename Traits::key_type;
    using PropertyReading = typename Traits::property_reading_type;
    virtual ~BasicHistorySnapshotProvider() = default;
    virtual Uuid instance_uuid() const = 0;
    virtual Uuid concept_uuid() const = 0;
    virtual std::optional<Value> try_get(std::string_view property, const Key &key) const = 0;
    virtual std::vector<Key> keys(std::string_view property) const = 0;
    virtual PropertyReading reading(std::string_view property) const = 0;
};

template <class Traits = HistoryTraits> class BasicHistorySnapshot {
  public:
    using Uuid = typename Traits::uuid_type;
    using Value = typename Traits::value_type;
    using Key = typename Traits::key_type;
    using PropertyReading = typename Traits::property_reading_type;
    using Provider = BasicHistorySnapshotProvider<Traits>;

    BasicHistorySnapshot(std::shared_ptr<const Provider> provider,
                         std::shared_ptr<const ViewGuard> guard)
        : provider_(std::move(provider)), guard_(std::move(guard)) {
        if (!provider_ || !guard_) {
            throw StateError(StateFault::no_provider);
        }
    }

    Uuid instance_uuid() const {
        return provider().instance_uuid();
    }

    Uuid concept_uuid() const {
        return provider().concept_uuid();
    }

    std::optional<Value> try_get(std::string_view property, const Key &key = Key::none()) const {
        return provider().try_get(property, key);
    }

    Value get(std::string_view property, const Key &key = Key::none()) const {
        auto result = try_get(property, key);
        if (!result) {
            throw KeyError(KeyFault::missing_value);
        }
        return std::move(*result);
    }

    std::vector<Key> keys(std::string_view property) const {
        return provider().keys(property);
    }

    PropertyReading reading(std::string_view property) const {
        return provider().reading(property);
    }

  private:
    const Provider &provider() const {
        if (!provider_ || !guard_) {
            throw StateError(StateFault::no_provider);
        }
        guard_->check();
        return *provider_;
    }

    std::shared_ptr<const Provider> provider_;
    std::shared_ptr<const ViewGuard> guard_;
};

template <class Traits = HistoryTraits> struct BasicHistoryEntry {
    typename Traits::layer_change_type source;
    BasicHistorySnapshot<Traits> state;
};

template <class Traits = HistoryTraits> class BasicHistoryCursorProvider {
  public:
    using Entry = BasicHistoryEntry<Traits>;
    virtual ~BasicHistoryCursorProvider() = default;
    virtual std::optional<Entry> current() const = 0;
    // Starts at the newest item. False at a boundary must preserve position.
    virtual bool previous() = 0;
    virtual bool next() = 0;
};

template <class Traits = HistoryTraits> class BasicHistoryCursor {
  public:
    using Entry = BasicHistoryEntry<Traits>;
    using Provider = BasicHistoryCursorProvider<Traits>;

    BasicHistoryCursor(std::unique_ptr<Provider> provider, std::shared_ptr<const ViewGuard> guard)
        : provider_(std::move(provider)), guard_(std::move(guard)) {
        if (!provider_ || !guard_) {
            throw StateError(StateFault::no_provider);
        }
    }

    BasicHistoryCursor(BasicHistoryCursor &&) noexcept = default;
    BasicHistoryCursor &operator=(BasicHistoryCursor &&) noexcept = default;
    BasicHistoryCursor(const BasicHistoryCursor &) = delete;
    BasicHistoryCursor &operator=(const BasicHistoryCursor &) = delete;

    std::optional<Entry> current() const {
        return provider().current();
    }

    bool previous() {
        return provider().previous();
    }

    bool next() {
        return provider().next();
    }

  private:
    Provider &provider() const {
        if (!provider_ || !guard_) {
            throw StateError(StateFault::no_provider);
        }
        guard_->check();
        return *provider_;
    }

    std::unique_ptr<Provider> provider_;
    std::shared_ptr<const ViewGuard> guard_;
};

using HistorySnapshotProvider = BasicHistorySnapshotProvider<>;
using HistorySnapshot = BasicHistorySnapshot<>;
using HistoryEntry = BasicHistoryEntry<>;
using HistoryCursorProvider = BasicHistoryCursorProvider<>;
using HistoryCursor = BasicHistoryCursor<>;
} // namespace gyldan::core
