#include <gyldan/core/core.h>
#include <gyldan/core/graph.h>
#include <gyldan/testing/reason.h>
#include <gtest/gtest.h>
#include <taut/ext.hpp>
#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <random>
#include "numeric_fixture.h"
#include "support/stub_handle.h"

namespace {
namespace c = gyldan::core;
template <class T>
concept RvalueWire = requires(T &&value) { std::move(value).wire(); };
static_assert(!RvalueWire<c::Record>);
using gyldan::testing::reason_of;

c::Uuid id() {
    return c::builtins::concept_id;
}

c::Version version() {
    return c::Version::compose({id(), c::ChangeNumber::first()});
}

c::RecordBytes hex(const std::string &text) {
    c::RecordBytes result;
    for (std::size_t i = 0; i < text.size(); i += 2) {
        result.push_back(static_cast<std::uint8_t>(std::stoul(text.substr(i, 2), nullptr, 16)));
    }
    return result;
}

template <class T> concept HasBorrowedGraph = requires(T &&owner) {
    std::forward<T>(owner).graph();
};
static_assert(HasBorrowedGraph<const c::Version &>);
static_assert(!HasBorrowedGraph<c::Version>);
static_assert(std::is_same_v<decltype(version().bytes()), c::RecordBytes>);
static_assert(std::is_same_v<decltype(version().layers()), std::vector<c::LayerChange>>);

TEST(Identities, PortableCaptureGraphCorpus) {
    std::ifstream input(capture_fixture_path);
    ASSERT_TRUE(input.good());
    std::string group, name, raw;
    while (input >> group >> name >> raw) {
        SCOPED_TRACE(name);
        const auto bytes = hex(raw);
        if (group == "invalid") {
            EXPECT_THROW((void)c::Version::from_bytes(bytes), c::ValueError);
        } else {
            const auto version = c::Version::from_bytes(bytes);
            EXPECT_EQ(version.bytes(), bytes);
            EXPECT_EQ(c::Version::from_text(version.to_text()), version);
            std::vector<std::pair<c::HandleMode, c::Version>> parents;
            for (auto link : version.graph().nodes.back().links) {
                parents.emplace_back(static_cast<c::HandleMode>(link.mode),
                                     version.subview(static_cast<std::size_t>(link.target)));
            }
            EXPECT_EQ(c::Version::compose(version.layers().front(), parents), version);
        }
    }
}

TEST(Identities, BuilderKeepsSubtreesDistinctWhenLocalCoordinatesMatch) {
    const auto root = id(), parent = c::builtins::property_id;
    const auto child = c::Uuid::parse("00000000-0000-4000-8000-000000000004");
    const auto first = c::ChangeNumber::first();
    c::VersionBuilder builder;
    auto r2 = builder.node({root, first.next()});
    auto r1 = builder.node({root, first});
    auto p = builder.node({parent, first}, {{c::HandleMode::cow, r1}});
    EXPECT_EQ(p, builder.node({parent, first}, {{c::HandleMode::cow, r1}}));
    auto d = builder.node({child, first}, {{c::HandleMode::cow, p}, {c::HandleMode::overlay, r2}});
    const auto captured = builder.finish(d);
    EXPECT_EQ(captured.graph().nodes.size(), 4U);
    EXPECT_EQ(captured.ancestor(std::vector<c::Uuid>{parent, root}), builder.finish(r1));
    EXPECT_EQ(captured.ancestor(std::vector<c::Uuid>{root}), builder.finish(r2));
    try {
        (void)captured.ancestor(root);
        FAIL() << "Two root revisions need a path";
    } catch (const c::AmbiguousBranch &fault) {
        ASSERT_EQ(fault.candidates().size(), 2U);
        EXPECT_EQ(fault.candidates()[0].layer.change, first);
        EXPECT_EQ(fault.candidates()[1].layer.change, first.next());
    }
}

TEST(Records, GeneratedCppMatchesIndependentPythonCorpus) {
    std::ifstream input(wire_fixture_path);
    ASSERT_TRUE(input.good());
    std::string name, kind, bytes;
    unsigned count{};
    while (input >> name >> kind >> bytes) {
        SCOPED_TRACE(name);
        const auto encoded = hex(bytes);
        if (kind == "DamagedCommitBody") {
            EXPECT_THROW((void)c::decode_commit(encoded), gyldan::base::Damaged);
        } else if (kind == "Record") {
            auto document = c::decode_record(encoded);
            EXPECT_EQ(c::encode(document), encoded);
            if (name == "set_0") {
                EXPECT_EQ(c::RecordFields::value(document.wire().set->value).as_string(),
                          std::string("hello\0\xff", 7));
            }
            if (name == "set_2") {
                EXPECT_EQ(std::bit_cast<std::uint64_t>(
                              c::RecordFields::value(document.wire().set->value).as_real()),
                          0x7ff8000000001234ULL);
            }
            if (name == "key_4") {
                const auto placement = c::RecordFields::keyed_placement(*document.wire().set);
                ASSERT_TRUE(placement && placement->authored && placement->authored->recipe);
                EXPECT_EQ(placement->incarnation.rank, 5U);
                EXPECT_EQ(placement->authored->token.rank, 11U);
                EXPECT_EQ(placement->authored->recipe->back(), 31U);
            }
        } else {
            ASSERT_EQ(kind, "CommitBody");
            const auto document = c::decode_commit(encoded);
            EXPECT_EQ(c::encode(document), encoded);
            if (name == "activation") {
                ASSERT_EQ(document.wire().map_activations.size(), 1U);
                const auto activation = c::RecordFields::activation(document.wire().map_activations.front());
                ASSERT_EQ(activation.entries.size(), 2U);
                EXPECT_EQ(activation.entries[0].key, c::Key::flag(false));
                EXPECT_EQ(activation.entries[0].placement.token.rank, 3U);
                EXPECT_FALSE(activation.entries[0].placement.recipe);
                ASSERT_TRUE(activation.entries[1].placement.recipe);
                EXPECT_EQ(activation.entries[1].placement.recipe->back(), 31U);
            }
        }
        ++count;
    }
    EXPECT_EQ(count, 28U);
}

TEST(Records, ExtensionRewriteRoundTripsBigIntValues) {
    const auto positive = taut::BigIntValue::from_argument(false, std::array<std::uint8_t, 9>{1});
    const auto negative = taut::BigIntValue::from_argument(true, std::array<std::uint8_t, 1>{255});
    const auto as_view = [](const std::vector<unsigned char> &bytes) {
        return std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    };
    taut::Buf host;
    host.map(1);
    host.uint(1);
    host.array(1);
    host.bigint(positive);
    const auto original = host.encoded_bytes();

    taut::Buf extension;
    extension.bigint(negative);
    const auto extension_bytes = extension.encoded_bytes();
    const auto value = taut::try_decode(as_view(extension_bytes));
    ASSERT_TRUE(value);

    constexpr auto tag = taut::EXT_BAND_START;
    const auto updated = taut::ext_set(as_view(original), tag, value.value);
    ASSERT_TRUE(updated);
    const auto stored = taut::ext_get(as_view(updated.value), tag);
    ASSERT_TRUE(stored);
    ASSERT_TRUE(stored.value);
    const auto decoded = stored.value->try_bigint();
    ASSERT_TRUE(decoded);
    EXPECT_EQ(decoded.value, negative);

    const auto cleared = taut::ext_clear(as_view(updated.value), tag);
    ASSERT_TRUE(cleared);
    EXPECT_EQ(cleared.value, original);
}

TEST(Graph, ChangesBetweenStopsAtMaximumChangeNumber) {
    class FinalChangeProvider final : public core_fixture::StubHandle {
      public:
        explicit FinalChangeProvider(LayerChange last) : last_(last) {}

        std::vector<PropertyRef> changed_properties(const LayerChange &change) const override {
            if (change != last_) {
                throw std::logic_error("unexpected change lookup");
            }
            return {{change.handle, "title", c::Key::none()}};
        }

        std::vector<Uuid> created_instances(const LayerChange &change) const override {
            return {change.handle};
        }

      private:
        LayerChange last_;
    };
    constexpr auto max = std::numeric_limits<std::uint64_t>::max();
    const c::LayerChange last{id(), c::ChangeNumberCodec::from_external(max)};
    const auto before = c::Version::compose({id(), c::ChangeNumberCodec::from_external(max - 1)});
    const auto after = c::Version::compose(last);
    const c::Handle handle(std::make_shared<FinalChangeProvider>(last));

    const auto changes = c::graph::changes_between(handle, before, after);
    EXPECT_TRUE(changes.complete);
    EXPECT_EQ(changes.slots, (std::set<std::pair<c::Uuid, std::string>>{{id(), "title"}}));
    EXPECT_EQ(changes.created, std::set<c::Uuid>{id()});

    const auto unchanged = c::graph::changes_between(handle, after, after);
    EXPECT_TRUE(unchanged.complete);
    EXPECT_TRUE(unchanged.slots.empty());
    EXPECT_TRUE(unchanged.created.empty());
}

TEST(Graph, ChangesBetweenTracksOccurrencesAndRefusesTopologyChanges) {
    class RecordingProvider final : public core_fixture::StubHandle {
      public:
        mutable std::vector<LayerChange> queried;

        std::vector<PropertyRef> changed_properties(const LayerChange &change) const override {
            queried.push_back(change);
            return {};
        }

        std::vector<Uuid> created_instances(const LayerChange &) const override { return {}; }
    };
    const auto left_id = c::Uuid::parse("00000000-0000-0000-0000-000000000002");
    const auto right_id = c::Uuid::parse("00000000-0000-0000-0000-000000000003");
    const auto child_id = c::Uuid::parse("00000000-0000-0000-0000-000000000004");
    const auto capture = [&](std::uint64_t earlier) {
        const auto old_root = c::Version::compose({id(), c::ChangeNumberCodec::from_external(earlier)});
        const auto new_root = c::Version::compose({id(), c::ChangeNumberCodec::from_external(5)});
        const auto left = c::Version::compose({left_id, c::ChangeNumber::first()},
                                             {{c::HandleMode::overlay, old_root}});
        const auto right = c::Version::compose({right_id, c::ChangeNumber::first()},
                                              {{c::HandleMode::cow, new_root}});
        return c::Version::compose({child_id, c::ChangeNumber::first()},
                                  {{c::HandleMode::overlay, left}, {c::HandleMode::overlay, right}});
    };
    const auto provider = std::make_shared<RecordingProvider>();
    const c::Handle handle(provider);
    const auto before = capture(2), after = capture(3);
    EXPECT_TRUE(c::graph::changes_between(handle, before, after).complete);
    EXPECT_EQ(provider->queried,
              (std::vector<c::LayerChange>{{id(), c::ChangeNumberCodec::from_external(3)}}));
    provider->queried.clear();
    EXPECT_FALSE(c::graph::changes_between(handle, after, capture(5)).complete);
    EXPECT_FALSE(c::graph::changes_between(handle, after, before).complete);
    EXPECT_TRUE(provider->queried.empty());
}

TEST(Graph, LocalChangesBatchEveryProjectedRecordInOneProviderCallPerSubview) {
    class BatchProvider final : public core_fixture::StubHandle {
      public:
        mutable std::vector<std::set<Uuid>> batches;

        Version version() const override {
            return Version::compose({id(), ChangeNumber::first()});
        }

        std::map<Uuid, LayerChange> local_changes(const std::set<Uuid> &instances,
                                                   const std::vector<Uuid> &path) const override {
            EXPECT_TRUE(path.empty());
            batches.push_back(instances);
            return {{id(), {id(), ChangeNumber::first()}}};
        }
    };
    const auto provider = std::make_shared<BatchProvider>();
    const c::graph::Parameters parameters;
    c::graph::detail::Evaluation<c::ModelTraits> evaluation(c::Handle(provider), nullptr, parameters);
    const c::graph::Identities instances{id(), c::builtins::property_id};
    std::map<c::Uuid, c::graph::Record> records;
    for (const auto &instance : instances) {
        records.emplace(instance, c::graph::Record{id(), c::graph::Detail::full, {}, {}, {}});
    }
    evaluation.fill_changes(instances, records);
    EXPECT_EQ(provider->batches, std::vector<c::graph::Identities>{instances});
    EXPECT_EQ(records.at(id()).changes.size(), 1U);
    EXPECT_TRUE(records.at(c::builtins::property_id).changes.empty());
}

TEST(Graph, RecordChangesPreserveDistinctBranchCutoffsAndLocalWrites) {
    class Guard final : public c::ViewGuard {
        void check() const override {}
    };
    class Snapshot final : public c::HistorySnapshotProvider {
        c::Uuid instance_uuid() const override { return id(); }
        c::Uuid concept_uuid() const override { return id(); }
        std::optional<c::Value> try_get(std::string_view, const c::Key &) const override { return {}; }
        std::vector<c::Key> keys(std::string_view) const override { return {}; }
        c::PropertyReading reading(std::string_view) const override {
            throw std::logic_error("unused history snapshot");
        }
    };
    class Cursor final : public c::HistoryCursorProvider {
      public:
        explicit Cursor(std::optional<c::HistoryEntry> entry) : entry_(std::move(entry)) {}
        std::optional<c::HistoryEntry> current() const override { return entry_; }
        bool previous() override { return false; }
        bool next() override { return false; }

      private:
        std::optional<c::HistoryEntry> entry_;
    };
    class BranchProvider final : public core_fixture::StubHandle {
      public:
        BranchProvider(Version capture, Uuid root, Uuid branch, Uuid empty)
            : view(std::move(capture)), root_(root), branch_(branch), empty_(empty) {}
        Version view;
        mutable std::vector<std::vector<Uuid>> queried;

        Version version() const override { return view; }
        c::HistoryCursor instance_history(const Uuid &, const std::vector<Uuid> &path) const override {
            queried.push_back(path);
            const auto local = view.ancestor(path).layers().front();
            if (local.handle == empty_) {
                throw c::KeyError(c::KeyFault::unknown_instance);
            }
            std::optional<c::HistoryEntry> entry;
            const auto guard = std::make_shared<Guard>();
            if (local.handle == root_ || local.handle == branch_) {
                entry.emplace(local, c::HistorySnapshot(std::make_shared<Snapshot>(), guard));
            }
            return c::HistoryCursor(std::make_unique<Cursor>(std::move(entry)), guard);
        }

      private:
        Uuid root_, branch_, empty_;
    };
    const auto q = c::Uuid::parse("00000000-0000-0000-0000-000000000002");
    const auto p = c::Uuid::parse("00000000-0000-0000-0000-000000000003");
    const auto child = c::Uuid::parse("00000000-0000-0000-0000-000000000004");
    const auto coordinate = [](c::Uuid handle, std::uint64_t number) {
        return c::LayerChange{handle, c::ChangeNumberCodec::from_external(number)};
    };
    const auto newer = c::Version::compose(coordinate(id(), 3));
    const auto older = c::Version::compose(coordinate(id(), 2));
    const auto frozen = c::Version::compose(coordinate(q, 1), {{c::HandleMode::cow, older}});
    const auto shared = c::Version::compose(coordinate(p, 0), {{c::HandleMode::overlay, newer}});
    const auto view = c::Version::compose(coordinate(child, 0),
        {{c::HandleMode::overlay, newer}, {c::HandleMode::overlay, frozen},
         {c::HandleMode::overlay, shared}});
    const auto provider = std::make_shared<BranchProvider>(view, id(), q, p);
    const c::graph::Parameters parameters;
    c::graph::detail::Evaluation<c::ModelTraits> evaluation(c::Handle(provider), nullptr, parameters);
    std::map<c::Uuid, c::graph::Record> records;
    records.emplace(id(), c::graph::Record{id(), c::graph::Detail::full, {}, {}, {}});
    evaluation.fill_changes({}, records);
    EXPECT_TRUE(provider->queried.empty());
    evaluation.fill_changes({id()}, records);
    EXPECT_EQ(records.at(id()).changes,
              (std::vector<c::LayerChange>{coordinate(id(), 3), coordinate(q, 1), coordinate(id(), 2)}));
    EXPECT_EQ(provider->queried,
              (std::vector<std::vector<c::Uuid>>{{}, {id()}, {q}, {q, id()}, {p}}));
    // Distinct subviews of Q can have the same own latest write. Retain it
    // once while keeping both different root changes in their encounter order.
    const auto old_live_q = c::Version::compose(coordinate(q, 1), {{c::HandleMode::overlay, older}});
    const auto live_q = c::Version::compose(coordinate(q, 1), {{c::HandleMode::overlay, newer}});
    provider->view = c::Version::compose(coordinate(child, 0),
        {{c::HandleMode::overlay, old_live_q}, {c::HandleMode::overlay,
            c::Version::compose(coordinate(p, 0), {{c::HandleMode::overlay, live_q}})}});
    records.at(id()).changes.clear();
    evaluation.fill_changes({id()}, records);
    EXPECT_EQ(records.at(id()).changes,
              (std::vector<c::LayerChange>{coordinate(q, 1), coordinate(id(), 2), coordinate(id(), 3)}));
}

TEST(Records, OwningFactoriesPreserveEveryValueAndKeyAndSurviveMoves) {
    const std::array values{c::Value::string(std::string("a\0\xff", 3)),
                            c::Value::integer(c::NumericCodec::integer(-4)),
                            c::Value::real(std::bit_cast<double>(0xfff0000000000001ULL)),
                            c::Value::bigint(c::BigInt::parse("-123456789012345678901234567890")),
                            c::Value::boolean(false),
                            c::Value::null(),
                            c::Value::null_reference(),
                            c::Value::reference(id())};
    const std::array keys{c::Key::none(),
                          c::Key::flag(true),
                          c::Key::index(c::NumericCodec::position(2)),
                          c::Key::integer(c::BigInt::parse("18446744073709551616")),
                          c::Key::real(-0.0),
                          c::Key::text(std::string("k\0", 2))};
    for (const auto &value : values) {
        for (const auto &key : keys) {
            std::optional<c::KeyedPlacement> placement;
            if (key.kind() != c::KeyKind::none) {
                placement = c::KeyedPlacement{{1, id()}, c::MapPlacement{{2, id()}, std::nullopt}};
            }
            const auto original = c::Records::set({id(), "property", key}, value, placement);
            auto bytes = c::encode(original);
            auto decoded = c::decode_record(bytes);
            bytes.assign(300, 0);
            auto moved = std::move(decoded);
            EXPECT_EQ(c::RecordFields::value(moved.wire().set->value), value);
            EXPECT_EQ(c::RecordFields::key(moved.wire().set->key), key);
            EXPECT_EQ(c::RecordFields::keyed_placement(*moved.wire().set), placement);
            EXPECT_EQ(c::encode(moved), c::encode(original));
            const auto copy = moved;
            EXPECT_EQ(c::encode(copy), c::encode(original));
        }
    }
}

TEST(Records, TrustedFactoriesExceedDefaultRecordAndStringBudgets) {
    const auto payload = c::Value::string(std::string(17U * 1024U * 1024U, 'x'));
    const auto record = c::Records::set({id(), "large", c::Key::none()}, payload);
    ASSERT_TRUE(record.wire().set->value.text);
    EXPECT_EQ(reason_of(&c::DecodeBudgetExceeded::budget,
                        [&] { record.require_decode_limits(); }),
              c::DecodeBudget::record_bytes);
    EXPECT_EQ(record.wire().set->value.text->size(), payload.as_string().size());
    EXPECT_TRUE(*record.wire().set->value.text == payload.as_string());
    EXPECT_EQ(reason_of(&gyldan::base::Damaged::reason,
                        [&] { (void)c::decode_record(record.encoded()); }),
              gyldan::base::Damage::invalid_value);
    EXPECT_EQ(reason_of(&c::DecodeBudgetExceeded::budget,
                        [&] { (void)c::decode_record(record.encoded()); }),
              c::DecodeBudget::record_bytes);
    c::DecodeLimits wider_record;
    wider_record.record_bytes = gyldan::base::ByteCount::mebibytes(32);
    EXPECT_EQ(reason_of(&c::DecodeBudgetExceeded::budget,
                        [&] { record.require_decode_limits(wider_record); }),
              c::DecodeBudget::string_bytes);
    EXPECT_EQ(reason_of(&c::DecodeBudgetExceeded::budget,
                        [&] { (void)c::decode_record(record.encoded(), wider_record); }),
              c::DecodeBudget::string_bytes);
    wider_record.string_bytes = gyldan::base::ByteCount::mebibytes(32);
    const auto decoded = c::decode_record(record.encoded(), wider_record);
    EXPECT_NO_THROW(decoded.require_decode_limits(wider_record));
    EXPECT_TRUE(decoded.encoded() == record.encoded());
    const auto small = c::Records::root(id(), "main");
    c::DecodeLimits tiny;
    tiny.record_bytes = gyldan::base::ByteCount::bytes(1);
    EXPECT_THROW((void)c::Record::from_wire(small.wire(), tiny), gyldan::base::Damaged);
}

TEST(Records, DecisionStreamExceedsFormerItemLimit) {
    std::vector<c::ReplayDecision> decisions;
    decisions.reserve(100001);
    auto operation = c::OperationNumber::first();
    for (unsigned i = 0; i < 100001U; ++i) {
        decisions.push_back({operation, c::ReplayEffect::effective});
        operation = operation.next();
    }
    const auto commit =
        c::Commits::make(c::ChangeNumber::first(), c::ChangeNumber::before_first(), decisions, {});
    EXPECT_EQ(commit.wire().decisions.size(), decisions.size());
    EXPECT_FALSE(commit.wire().decisions.back().operation.is_negative());
    EXPECT_TRUE(std::ranges::equal(commit.wire().decisions.back().operation.argument(),
                                   std::array<std::uint8_t, 3>{0x01, 0x86, 0xa1}));
    EXPECT_NO_THROW(commit.require_decode_limits());
    const auto decoded = c::decode_commit(commit.encoded());
    EXPECT_EQ(decoded.wire().decisions.size(), decisions.size());
    EXPECT_TRUE(decoded.encoded() == commit.encoded());
    c::DecodeLimits tiny;
    tiny.elements = c::NumericCodec::from_external<c::ElementLimit>(10);
    EXPECT_EQ(reason_of(&c::DecodeBudgetExceeded::budget,
                        [&] { commit.require_decode_limits(tiny); }),
              c::DecodeBudget::items);
    EXPECT_THROW((void)c::decode_commit(commit.encoded(), tiny), c::DecodeBudgetExceeded);
    tiny.elements = c::NumericCodec::from_external<c::ElementLimit>(13);
    EXPECT_NO_THROW(decoded.require_decode_limits(tiny));
    tiny.depth = c::NumericCodec::from_external<c::DepthLimit>(2);
    EXPECT_THROW((void)c::decode_commit(commit.encoded(), tiny), c::DecodeBudgetExceeded);
    EXPECT_THROW(decoded.require_decode_limits(tiny), c::DecodeBudgetExceeded);
}

TEST(Records, DecisionStreamRejectsMalformedRowsAndPinsCreationBytes) {
    const auto make = [] {
        const auto first = c::OperationNumber::first();
        const auto body = c::Commits::make(c::ChangeNumber::first(),
            c::ChangeNumber::before_first(),
            {{first, c::ReplayEffect::dropped}, {first.next(), c::ReplayEffect::effective}},
            {id()});
        return c::decode_commit(body.encoded());
    };
    const auto decoded = make();
    ASSERT_EQ(decoded.wire().creations.size(), 1U);
    EXPECT_EQ(c::RecordFields::uuid(decoded.wire().creations.front()), id());
    const auto bytes = decoded.encoded();
    const c::RecordBytes rows{0x82, 0xa2, 1, 0xc2, 0x41, 1, 2, 0xf4,
                              0xa2, 1, 0xc2, 0x41, 2, 2, 0xf5};
    const auto table = std::ranges::search(bytes, rows);
    ASSERT_FALSE(table.empty());
    const auto at = static_cast<std::size_t>(table.begin() - bytes.begin());
    const auto damaged = [&](std::size_t offset, std::uint8_t replacement) {
        auto copy = bytes;
        copy.at(at + offset) = replacement;
        EXPECT_THROW((void)c::decode_commit(copy), gyldan::base::Damaged);
    };
    damaged(0, 0x9b); // hostile count
    damaged(1, 0xa1);
    damaged(2, 2);
    damaged(3, 0xc3);
    damaged(4, 0x49);
    damaged(5, 0);
    damaged(6, 1);
    damaged(7, 0xf6);
    damaged(12, 1); // repeated ordinal
    damaged(14, 0xf4); // no effect
    auto truncated = bytes;
    truncated.resize(at + rows.size() - 1);
    EXPECT_THROW((void)c::decode_commit(truncated), gyldan::base::Damaged);
    auto padded = bytes;
    padded[at + 4] = 0x42;
    padded.insert(padded.begin() + static_cast<std::ptrdiff_t>(at + 5), 0);
    EXPECT_THROW((void)c::decode_commit(padded), gyldan::base::Damaged);
    c::DecodeLimits limits;
    limits.record_bytes = gyldan::base::ByteCount::bytes(bytes.size() - 1);
    EXPECT_THROW((void)c::decode_commit(bytes, limits), c::DecodeBudgetExceeded);
    EXPECT_THROW(decoded.require_decode_limits(limits), c::DecodeBudgetExceeded);
}

TEST(Records, EveryRecordFactoryAndLifecyclePosition) {
    EXPECT_EQ(c::NumericCodec::to_external(c::record_encoding_version), 5U);
    const auto child = c::builtins::property_id;
    const auto child_version = c::Version::compose({child, c::ChangeNumber::first()},
        {{c::HandleMode::cow, version()}});
    const std::array records{
        c::Records::root(id(), "main"),
        c::Records::child(child, {{id(), c::HandleMode::cow, version()}}),
        c::Records::close(id()),
        c::Records::begin(id(), version()),
        c::Records::create(child, id()),
        c::Records::set({child, "name", c::Key::none()}, c::Value::string("test")),
        c::Records::remove({child, "name", c::Key::none()}),
        c::Records::set_store("setting", c::Key::none(), c::Value::null()),
        c::Records::merge(child, id(), child_version, version())};
    for (const auto &r : records) {
        EXPECT_EQ(c::encode(c::decode_record(c::encode(r))), c::encode(r));
    }
    const auto top = c::ChangeNumberCodec::from_external(std::numeric_limits<std::uint64_t>::max());
    const auto before =
        c::ChangeNumberCodec::from_external(std::numeric_limits<std::uint64_t>::max() - 1);
    const auto body =
        c::Commits::make(top, before,
                         {{c::OperationNumber::first(), c::ReplayEffect::effective},
                          {c::OperationNumber::first().next(), c::ReplayEffect::dropped}},
                         {id()});
    EXPECT_EQ(c::record_detail::counter(*body.wire().change),
              std::numeric_limits<std::uint64_t>::max());
    const auto lifecycle = c::Commits::make(std::nullopt, top, {}, {});
    EXPECT_FALSE(lifecycle.wire().change);
    EXPECT_THROW((void)c::Commits::make(c::ChangeNumber::first(), c::ChangeNumber::first(), {}, {}),
                 gyldan::base::Damaged);
    EXPECT_THROW((void)c::Commits::make(c::ChangeNumber::first(), c::ChangeNumber::before_first(),
                                        {{c::OperationNumber::first(), c::ReplayEffect::dropped}},
                                        {}),
                 gyldan::base::Damaged);
}

TEST(Records, ByteStringsHaveTheirOwnCanonicalValueArm) {
    const auto value = c::Value::bytes({0x00, 0x80, 0xff});
    const auto document = c::Records::set({id(), "data", c::Key::none()}, value);
    const auto decoded = c::decode_record(document.encoded());
    ASSERT_TRUE(decoded.wire().set);
    EXPECT_EQ(c::RecordFields::value(decoded.wire().set->value), value);
    taut::Buf binary_wire;
    decoded.wire().set->value.to_cbor(binary_wire);
    EXPECT_EQ(binary_wire.encoded_bytes(), hex("a8010702f603f604f605f606f607f608430080ff"));

    const auto text = c::Records::set({id(), "data", c::Key::none()}, c::Value::string("A"));
    taut::Buf text_wire;
    text.wire().set->value.to_cbor(text_wire);
    EXPECT_EQ(text_wire.encoded_bytes(), hex("a7010002414103f604f605f606f607f6"));

    const auto empty = c::Records::set_store("setting", c::Key::none(), c::Value::bytes({}));
    const auto read_empty = c::decode_record(empty.encoded());
    ASSERT_TRUE(read_empty.wire().set_store);
    const auto &wire = read_empty.wire().set_store->value;
    ASSERT_TRUE(wire.bytes);
    EXPECT_TRUE(wire.bytes->empty());
    auto missing = read_empty.wire();
    missing.set_store->value.bytes.reset();
    EXPECT_THROW((void)c::Record::from_wire(missing), gyldan::base::Damaged);
}

TEST(Records, ByteStringsUseTheConfiguredStringBudget) {
    const auto value = c::Value::bytes(gyldan::base::Bytes(17, 0xff));
    const auto document = c::Records::set({id(), "data", c::Key::none()}, value);
    c::DecodeLimits limits;
    limits.string_bytes = gyldan::base::ByteCount::bytes(16);
    EXPECT_EQ(reason_of(&c::DecodeBudgetExceeded::budget,
                        [&] { (void)c::decode_record(document.encoded(), limits); }),
              c::DecodeBudget::string_bytes);
}

TEST(Records, MalformedBytesHaveNamedDamageAndStrictCanonicalForm) {
    const auto document = c::Records::root(id(), "main");
    auto bytes = c::encode(document);
    for (std::size_t length = 0; length < bytes.size(); ++length) {
        EXPECT_EQ(
            reason_of(&gyldan::base::Damaged::reason,
                      [&] { (void)c::decode_record(gyldan::base::ByteView(bytes).first(length)); }),
            gyldan::base::Damage::cut_short);
    }
    bytes.push_back(0);
    EXPECT_EQ(reason_of(&gyldan::base::Damaged::reason, [&] { (void)c::decode_record(bytes); }),
              gyldan::base::Damage::trailing_bytes);
    EXPECT_EQ(reason_of(&gyldan::base::Damaged::reason, [] { (void)c::decode_record(hex("a0")); }),
              gyldan::base::Damage::missing);
    auto unknown = c::encode(document);
    unknown[2] = 99;
    EXPECT_THROW((void)c::decode_record(unknown), gyldan::base::Damaged);
    auto padded = c::encode(document);
    padded[0] = 0xb8;
    padded.insert(padded.begin() + 1, 10);
    EXPECT_EQ(reason_of(&gyldan::base::Damaged::reason, [&] { (void)c::decode_record(padded); }),
              gyldan::base::Damage::not_canonical);
    taut::Record invalid = document.wire();
    invalid.close = taut::Close{};
    EXPECT_THROW((void)c::Record::from_wire(invalid), gyldan::base::Damaged);
    const auto child_document =
        c::Records::child(c::builtins::property_id, {{id(), c::HandleMode::overlay, version()}});
    auto child = child_document.wire();
    child.child->links.push_back(child.child->links.front());
    EXPECT_THROW((void)c::Record::from_wire(child), gyldan::base::Damaged);
}

TEST(Records, BoundsAreCheckedBeforeGeneratedTreeAllocation) {
    const auto bytes = c::encode(c::Records::root(id(), "main"));
    c::DecodeLimits limits;
    limits.record_bytes = gyldan::base::ByteCount::bytes(1);
    EXPECT_THROW((void)c::decode_record(bytes, limits), gyldan::base::Damaged);
    limits = {};
    limits.string_bytes = gyldan::base::ByteCount::bytes(1);
    EXPECT_THROW((void)c::decode_record(bytes, limits), gyldan::base::Damaged);
    limits = {};
    limits.elements = c::NumericCodec::from_external<c::ElementLimit>(2);
    EXPECT_THROW((void)c::decode_record(bytes, limits), gyldan::base::Damaged);
    limits = {};
    limits.depth = c::NumericCodec::from_external<c::DepthLimit>(1);
    EXPECT_THROW((void)c::decode_record(bytes, limits), gyldan::base::Damaged);
    EXPECT_THROW((void)c::decode_record(hex("9bffffffffffffffff")), gyldan::base::Damaged);
    std::mt19937 random(731);
    for (unsigned i = 0; i < 2000; ++i) {
        auto mutated = bytes;
        mutated[static_cast<std::size_t>(random()) % mutated.size()] =
            static_cast<std::uint8_t>(random());
        try {
            const auto r = c::decode_record(mutated);
            EXPECT_EQ(c::encode(r), mutated);
        } catch (const gyldan::base::Damaged &) {
        }
    }
}

TEST(Records, RecordedUnitsCheckEveryDecisionAndCreationWithoutReplaying) {
    const auto begin = c::Records::begin(id(), version());
    const auto create = c::Records::create(c::builtins::property_id, id());
    const auto numbered = c::Commits::make(
        c::ChangeNumber::first().next(), c::ChangeNumber::first(),
        {{c::OperationNumber::first(), c::ReplayEffect::effective}}, {c::builtins::property_id});
    const c::RecordedUnit unit(id(), {begin, create}, numbered);
    EXPECT_EQ(unit.transaction_uuid(), id());
    EXPECT_EQ(unit.records().size(), 2U);
    EXPECT_THROW((void)c::RecordedUnit(id(), {create}, numbered), gyldan::base::Damaged);
    EXPECT_THROW((void)c::RecordedUnit(id(), {begin}, numbered), gyldan::base::Damaged);
    EXPECT_THROW((void)c::RecordedUnit(id(), {begin, c::Records::close(id())}, numbered),
                 gyldan::base::Damaged);
    const c::RecordedUnit lifecycle(
        id(), {c::Records::close(id())},
        c::Commits::make(std::nullopt, c::ChangeNumber::first(), {}, {}));
    EXPECT_FALSE(lifecycle.commit().wire().change);
}

class Guard : public c::ViewGuard {
  public:
    bool closed{};

    void check() const override {
        if (closed) {
            throw c::StateError(c::StateFault::closed_handle);
        }
    }
};

std::shared_ptr<const c::QueryMetadata>
metadata(const std::shared_ptr<Guard> &guard,
         c::DatabaseIdentity database = c::DatabaseIdentity::create()) {
    const c::ViewIdentity view{database, version(), std::nullopt};
    return std::make_shared<const c::QueryMetadata>(
        view, view, std::vector<c::ConceptDescriptor>{{id(), "concept", {}, {}}}, guard);
}

class Cursor : public c::CursorProvider {
  public:
    explicit Cursor(std::shared_ptr<const c::QueryMetadata> metadata)
        : metadata_(std::move(metadata)) {}

    std::optional<c::QueryResult> next() override {
        return c::QueryResult(id(), id(), c::SchemaAvailability::available, metadata_);
    }

  private:
    std::shared_ptr<const c::QueryMetadata> metadata_;
};

TEST(ModelApi, ResultsOwnMetadataAndHonorExplicitSessionGuards) {
    auto guard = std::make_shared<Guard>();
    auto description = metadata(guard);
    c::InstanceCursor cursor(std::make_unique<Cursor>(description));
    auto result = cursor.next();
    description.reset();
    ASSERT_TRUE(result);
    EXPECT_EQ(result->metadata().concepts().front().name, "concept");
    EXPECT_EQ(reason_of(&c::StateError::reason, [&] { (void)cursor.next(); }),
              c::StateFault::invalid_cursor);
    guard->closed = true;
    EXPECT_THROW((void)result->concept_uuid(), c::StateError);
    EXPECT_THROW((void)result->metadata(), c::StateError);
}

TEST(ModelApi, MetadataRejectsIncompleteAncestryAndDistinguishesMissingClassSchema) {
    auto guard = std::make_shared<Guard>();
    auto description = metadata(guard);
    c::QueryResult staged(id(), c::builtins::property_id, c::SchemaAvailability::absent,
                          description);
    EXPECT_EQ(staged.schema_availability(), c::SchemaAvailability::absent);
    EXPECT_THROW((void)c::QueryResult(id(), id(), c::SchemaAvailability::absent, description),
                 c::StateError);
    const c::ViewIdentity view{c::DatabaseIdentity::create(), version(), std::nullopt};
    EXPECT_THROW((void)c::QueryMetadata(view, view, {{id(), "cycle", {id()}, {}}}, guard),
                 c::StateError);
    EXPECT_THROW((void)c::QueryMetadata(view, view,
                                        {{id(), "concept", {c::builtins::property_id}, {}}}, guard),
                 c::StateError);
    EXPECT_THROW(
        (void)c::QueryMetadata(view, view, {{id(), "a", {}, {}}, {id(), "b", {}, {}}}, guard),
        c::StateError);
}

class Handle : public core_fixture::StubHandle {
  public:
    c::DatabaseIdentity identity = c::DatabaseIdentity::create();
    bool transaction{};
    c::ChangeNumber number = c::ChangeNumber::before_first();

    c::Uuid uuid() const override {
        return id();
    }

    c::Uuid database_uuid() const override {
        return id();
    }

    c::DatabaseIdentity database() const override {
        return identity;
    }

    c::Pinning pinning() const override {
        return c::Pinning::live;
    }

    c::InTransaction in_transaction() const override {
        return transaction ? c::InTransaction::open : c::InTransaction::none;
    }

    void start_transaction() override {
        if (transaction) {
            throw c::StateError(c::StateFault::transaction_open);
        }
        transaction = true;
    }

    c::ChangeNumber commit() override {
        if (!transaction) {
            throw c::StateError(c::StateFault::no_transaction);
        }
        transaction = false;
        return number;
    }

    std::optional<c::Value> try_get(const c::Uuid &, std::string_view,
                                    const c::Key &) const override {
        return std::nullopt;
    }

    std::optional<c::Uuid> try_find_concept(std::string_view) const override {
        return std::nullopt;
    }
};

TEST(ModelApi, HandleCopiesShareProviderAndDatabaseIdentityIsRuntimeScoped) {
    const auto provider = std::make_shared<Handle>();
    c::Handle a(provider);
    auto b = a;
    EXPECT_EQ(a, b);
    a.start_transaction();
    EXPECT_EQ(b.in_transaction(), c::InTransaction::open);
    EXPECT_EQ(b.commit(), c::ChangeNumber::before_first());
    EXPECT_EQ(a.in_transaction(), c::InTransaction::none);
    EXPECT_EQ(reason_of(&c::KeyError::reason, [&] { (void)a.get(id(), "missing"); }),
              c::KeyFault::missing_value);
    EXPECT_EQ(reason_of(&c::KeyError::reason, [&] { (void)a.find_concept("missing"); }),
              c::KeyFault::unknown_concept);
    const c::Handle separate(std::make_shared<Handle>());
    EXPECT_EQ(a.database_uuid(), separate.database_uuid());
    EXPECT_NE(a, separate);
    EXPECT_THROW((void)c::Handle(nullptr), c::StateError);
    EXPECT_THROW((void)c::Storage(nullptr), c::StateError);
}
} // namespace
