#include <gyldan/core/history.h>
#include <gyldan/core/builtins.h>
#include <gyldan/core/handle.h>
#include <gtest/gtest.h>
#include <algorithm>
#include <type_traits>

namespace {
namespace c = gyldan::core;
const auto instance = c::Uuid::parse("10000000-0000-0000-0000-000000000001");
const auto ancestor = c::Uuid::parse("10000000-0000-0000-0000-000000000002");

class Guard final : public c::ViewGuard {
  public:
    std::optional<c::StateFault> fault;
    mutable unsigned checks{};

    void check() const override {
        ++checks;
        if (fault) {
            throw c::StateError(*fault);
        }
    }
};

class Snapshot final : public c::HistorySnapshotProvider {
  public:
    explicit Snapshot(std::vector<c::InitialProperty> properties)
        : properties_(std::move(properties)) {}

    c::Uuid instance_uuid() const override {
        return instance;
    }

    c::Uuid concept_uuid() const override {
        return c::builtins::concept_id;
    }

    std::optional<c::Value> try_get(std::string_view property, const c::Key &key) const override {
        for (const auto &entry : properties_) {
            if (entry.property == property && entry.key == key) {
                return entry.value;
            }
        }
        return std::nullopt;
    }

    std::vector<c::Key> keys(std::string_view property) const override {
        std::vector<c::Key> result;
        for (const auto &entry : properties_) {
            if (entry.property == property) {
                result.push_back(entry.key);
            }
        }
        std::sort(result.begin(), result.end());
        return result;
    }

    c::PropertyReading reading(std::string_view property) const override {
        return {try_get(property, c::Key::none()), c::builtins::name_id, c::Required::required,
                c::Value::string("default metadata")};
    }

  private:
    const std::vector<c::InitialProperty> properties_;
};

class Cursor final : public c::HistoryCursorProvider {
  public:
    explicit Cursor(std::vector<c::HistoryEntry> entries) : entries_(std::move(entries)) {}

    std::optional<c::HistoryEntry> current() const override {
        if (entries_.empty()) {
            return std::nullopt;
        }
        return entries_[position_];
    }

    bool previous() override {
        if (entries_.empty() || position_ == entries_.size() - 1) {
            return false;
        }
        ++position_;
        return true;
    }

    bool next() override {
        if (position_ == 0) {
            return false;
        }
        --position_;
        return true;
    }

  private:
    const std::vector<c::HistoryEntry> entries_;
    std::size_t position_{};
};

static_assert(!std::is_copy_constructible_v<c::HistoryCursor>);
static_assert(std::is_copy_constructible_v<c::HistorySnapshot>);
static_assert(std::is_same_v<decltype(std::declval<const c::Handle &>().previous_transaction(
                                 c::ChangeNumber::first())),
                             std::optional<c::LayerChange>>);
static_assert(std::is_same_v<decltype(std::declval<const c::Handle &>().next_transaction(
                                 c::ChangeNumber::first())),
                             std::optional<c::LayerChange>>);
static_assert(std::is_same_v<decltype(std::declval<const c::Handle &>().instance_history(instance)),
                             c::HistoryCursor>);

TEST(HistoryApi, RetainedEntryOwnsItsSnapshotAndGuardAfterCursorDestruction) {
    auto guard = std::make_shared<Guard>();
    auto provider = std::make_shared<const Snapshot>(std::vector<c::InitialProperty>{
        {"title", c::Key::none(), c::Value::string("child title")},
        {"author", c::Key::none(), c::Value::string("parent author")},
        {"notes", c::Key::flag(true), c::Value::null()},
        {"notes", c::Key::index(c::NumericCodec::position(1)), c::Value::null_reference()}});
    std::weak_ptr<const Snapshot> weak_provider = provider;
    std::weak_ptr<const Guard> weak_guard = guard;
    std::optional<c::HistoryEntry> entry;
    {
        const c::HistorySnapshot snapshot(provider, guard);
        c::HistoryCursor cursor(std::make_unique<Cursor>(std::vector<c::HistoryEntry>{
                                    {{ancestor, c::ChangeNumber::first()}, snapshot}}),
                                guard);
        entry = cursor.current();
    }
    provider.reset();
    guard.reset();
    EXPECT_FALSE(weak_provider.expired());
    EXPECT_FALSE(weak_guard.expired());
    ASSERT_TRUE(entry);
    EXPECT_EQ(entry->source.handle, ancestor);
    EXPECT_EQ(entry->state.instance_uuid(), instance);
    EXPECT_EQ(entry->state.concept_uuid(), c::builtins::concept_id);
    EXPECT_EQ(entry->state.get("title"), c::Value::string("child title"));
    EXPECT_EQ(entry->state.get("author"), c::Value::string("parent author"));
    EXPECT_EQ(entry->state.try_get("notes", c::Key::flag(true)), c::Value::null());
    EXPECT_EQ(entry->state.try_get("notes", c::Key::index(c::NumericCodec::position(1))),
              c::Value::null_reference());
    EXPECT_EQ(
        entry->state.keys("notes"),
        (std::vector<c::Key>{c::Key::flag(true), c::Key::index(c::NumericCodec::position(1))}));
    const auto reading = entry->state.reading("missing");
    EXPECT_FALSE(reading.value);
    EXPECT_EQ(reading.required, c::Required::required);
    EXPECT_EQ(reading.default_value, c::Value::string("default metadata"));
    EXPECT_THROW((void)entry->state.get("missing"), c::KeyError);
    entry.reset();
    EXPECT_TRUE(weak_provider.expired());
    EXPECT_TRUE(weak_guard.expired());
}

TEST(HistoryApi, EveryOperationChecksTheOwnedGuardIncludingEmptyCursorBoundaries) {
    const auto guard = std::make_shared<Guard>();
    const auto provider = std::make_shared<const Snapshot>(std::vector<c::InitialProperty>{});
    const c::HistorySnapshot snapshot(provider, guard);
    c::HistoryCursor cursor(std::make_unique<Cursor>(std::vector<c::HistoryEntry>{}), guard);
    EXPECT_FALSE(cursor.current());
    EXPECT_FALSE(cursor.previous());
    EXPECT_FALSE(cursor.next());
    guard->fault = c::StateFault::forked_session;
    const auto before = guard->checks;
    EXPECT_THROW((void)snapshot.instance_uuid(), c::StateError);
    EXPECT_THROW((void)snapshot.concept_uuid(), c::StateError);
    EXPECT_THROW((void)snapshot.try_get("title"), c::StateError);
    EXPECT_THROW((void)snapshot.get("title"), c::StateError);
    EXPECT_THROW((void)snapshot.keys("title"), c::StateError);
    EXPECT_THROW((void)snapshot.reading("title"), c::StateError);
    EXPECT_THROW((void)cursor.current(), c::StateError);
    EXPECT_THROW((void)cursor.previous(), c::StateError);
    EXPECT_THROW((void)cursor.next(), c::StateError);
    EXPECT_EQ(guard->checks, before + 9U);
}

TEST(HistoryApi, CursorPreservesQualifiedSourcesAndBoundaryPositionAcrossMoves) {
    const auto guard = std::make_shared<Guard>();
    const c::HistorySnapshot state(
        std::make_shared<const Snapshot>(std::vector<c::InitialProperty>{}), guard);
    const c::LayerChange newer{instance, c::NumericCodec::from_external<c::ChangeNumber>(20)};
    const c::LayerChange older{ancestor, c::NumericCodec::from_external<c::ChangeNumber>(11)};
    c::HistoryCursor initial(
        std::make_unique<Cursor>(std::vector<c::HistoryEntry>{{newer, state}, {older, state}}),
        guard);
    auto cursor = std::move(initial);
    EXPECT_THROW((void)initial.current(), c::StateError);
    ASSERT_TRUE(cursor.current());
    EXPECT_EQ(cursor.current()->source, newer);
    EXPECT_FALSE(cursor.next());
    EXPECT_EQ(cursor.current()->source, newer);
    EXPECT_TRUE(cursor.previous());
    EXPECT_EQ(cursor.current()->source, older);
    EXPECT_FALSE(cursor.previous());
    EXPECT_EQ(cursor.current()->source, older);
    EXPECT_TRUE(cursor.next());
    EXPECT_EQ(cursor.current()->source, newer);
    EXPECT_THROW((void)c::HistorySnapshot(nullptr, guard), c::StateError);
    EXPECT_THROW((void)c::HistorySnapshot(
                     std::make_shared<const Snapshot>(std::vector<c::InitialProperty>{}), nullptr),
                 c::StateError);
    EXPECT_THROW((void)c::HistoryCursor(nullptr, guard), c::StateError);
}
} // namespace
