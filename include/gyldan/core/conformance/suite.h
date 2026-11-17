// Include only in provider tests; GoogleTest is not a production dependency.
#pragma once
#include <concepts>
#include <map>
#include <memory>
#include <random>
#include <string_view>
#include <gtest/gtest.h>
#include "gyldan/core/storage.h"
#include "gyldan/core/builtins.h"

namespace gyldan::core::conformance {
template <class World>
concept ConformanceWorld = requires(World &world) {
    { World::name } -> std::convertible_to<std::string_view>;
    { world.create() } -> std::same_as<std::unique_ptr<Storage>>;
    { world.reopen() } -> std::same_as<std::unique_ptr<Storage>>;
};

struct Fixture {
    Uuid concept_id;
    Uuid definition;
    Uuid instance;
};

inline Fixture populate(Handle &h) {
    h.start_transaction();
    const auto definition =
        h.create_instance(builtins::property_id, "payload",
                          {{"property_type", Key::none(), Value::string("unknown")},
                           {"required", Key::none(), Value::boolean(false)}});
    const auto concept_id = h.create_instance(builtins::concept_id, "Fixture");
    h.set(concept_id, "properties", Key::text("payload"), Value::reference(definition));
    const auto instance = h.create_instance(concept_id, "");
    (void)h.commit();
    return {concept_id, definition, instance};
}

inline Value integer(std::int64_t value) {
    return Value::integer(NumericCodec::integer(value));
}

template <ConformanceWorld World> class CoreConformance : public ::testing::Test {
  protected:
    World world;
};

TYPED_TEST_SUITE_P(CoreConformance);

TYPED_TEST_P(CoreConformance, BuiltinsAndRootIdentitySurviveReopen) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    EXPECT_EQ(h.find_concept("concept"), builtins::concept_id);
    EXPECT_EQ(h.find_concept("property"), builtins::property_id);
    EXPECT_EQ(h.concept_of(builtins::concept_id), builtins::concept_id);
    EXPECT_TRUE(h.concept_is_a(builtins::concept_id, builtins::concept_id));
    const auto uuid = h.uuid();
    const auto logical = h.database_uuid();
    const auto version = h.version();
    EXPECT_THROW((void)storage->get_handle("other"), KeyError);
    storage.reset();
    auto reopened = this->world.reopen();
    auto after = reopened->get_handle("main");
    EXPECT_EQ(after.uuid(), uuid);
    EXPECT_EQ(after.database_uuid(), logical);
    EXPECT_EQ(after.version(), version);
}

TYPED_TEST_P(CoreConformance, BootstrapNumberingAndIndependentChildChanges) {
    auto storage = this->world.create();
    auto root = storage->get_handle("main");
    const auto bootstrap = root.version();
    ASSERT_EQ(bootstrap.layers().size(), 1U);
    EXPECT_EQ(bootstrap.layers().front().change, ChangeNumber::first());
    root.start_transaction();
    EXPECT_EQ(root.commit(), ChangeNumber::first());
    EXPECT_EQ(root.version(), bootstrap);
    root.start_transaction();
    root.set_store("bootstrap-numbering-probe", Key::none(), Value::boolean(true));
    EXPECT_EQ(root.commit(), ChangeNumber::first().next());
    const auto fixed = root.at(ChangeNumber::first());
    EXPECT_EQ(fixed.find_concept("concept"), builtins::concept_id);
    EXPECT_EQ(fixed.find_concept("property"), builtins::property_id);
    EXPECT_FALSE(fixed.try_get_store("bootstrap-numbering-probe"));
    auto child = root.create_handle(HandleMode::cow);
    EXPECT_EQ(child.version().layers().front().change, ChangeNumber::before_first());
    EXPECT_EQ(child.find_concept("concept"), builtins::concept_id);
    child.start_transaction();
    child.set_store("child-probe", Key::none(), Value::boolean(true));
    EXPECT_EQ(child.commit(), ChangeNumber::first());
    EXPECT_EQ(root.version().layers().front().change, ChangeNumber::first().next());
    storage.reset();
    auto reopened = this->world.reopen();
    auto after = reopened->get_handle("main");
    EXPECT_EQ(after.version().layers().front().change, ChangeNumber::first().next());
    EXPECT_EQ(after.at(ChangeNumber::first()).version(), bootstrap);
}

TYPED_TEST_P(CoreConformance, TransactionRefusalsRollbackAndNoChangeCommit) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto fixture = populate(h);
    EXPECT_THROW((void)h.commit(), StateError);
    EXPECT_THROW(h.rollback(), StateError);
    EXPECT_THROW(h.set(fixture.instance, "payload", Key::none(), integer(1)), StateError);
    const auto baseline = h.version();
    h.start_transaction();
    EXPECT_THROW(h.start_transaction(), StateError);
    h.set(fixture.instance, "payload", Key::none(), integer(1));
    EXPECT_EQ(h.get(fixture.instance, "payload"), integer(1));
    h.rollback();
    EXPECT_FALSE(h.try_get(fixture.instance, "payload"));
    EXPECT_EQ(h.version(), baseline);
    h.start_transaction();
    EXPECT_EQ(h.commit(), baseline.layers().front().change);
    EXPECT_EQ(h.version(), baseline);
}

TYPED_TEST_P(CoreConformance, RawAbsenceNullAndRemovedDefinition) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto f = populate(h);
    EXPECT_FALSE(h.try_get(f.instance, "payload"));
    EXPECT_THROW((void)h.try_get(Uuid{}, "payload"), KeyError);
    h.start_transaction();
    h.set(f.instance, "payload", Key::none(), Value::null());
    (void)h.commit();
    EXPECT_EQ(h.get(f.instance, "payload"), Value::null());
    h.start_transaction();
    h.remove(f.concept_id, "properties", Key::text("payload"));
    (void)h.commit();
    EXPECT_EQ(h.get(f.instance, "payload"), Value::null());
    const auto reading = h.reading(f.instance, "payload");
    EXPECT_FALSE(reading.definition);
    EXPECT_EQ(reading.value, Value::null());
    h.start_transaction();
    EXPECT_THROW(h.set(f.instance, "payload", Key::none(), integer(2)), ValueError);
    h.rollback();
}

TYPED_TEST_P(CoreConformance, FixedViewsOwnTheirVersionAndDoNotSeePendingWrites) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto f = populate(h);
    const auto old = h.fixed();
    const auto before = old.version();
    h.start_transaction();
    h.set(f.instance, "payload", Key::none(), integer(1));
    EXPECT_FALSE(h.fixed().try_get(f.instance, "payload"));
    const auto change = h.commit();
    EXPECT_EQ(old.version(), before);
    EXPECT_FALSE(old.try_get(f.instance, "payload"));
    EXPECT_EQ(h.at(change).get(f.instance, "payload"), integer(1));
    auto fixed = h.fixed();
    EXPECT_THROW(fixed.start_transaction(), StateError);
}

TYPED_TEST_P(CoreConformance, OverlayAndCowReadOnePropertyAtATime) {
    auto storage = this->world.create();
    auto parent = storage->get_handle("main");
    const auto f = populate(parent);
    parent.start_transaction();
    parent.set(f.instance, "payload", Key::none(), integer(1));
    (void)parent.commit();
    auto overlay = parent.create_handle(HandleMode::overlay);
    auto cow = parent.create_handle(HandleMode::cow);
    EXPECT_EQ(parent.children().size(), 2U);
    parent.start_transaction();
    parent.set(f.instance, "payload", Key::none(), integer(2));
    (void)parent.commit();
    EXPECT_EQ(overlay.get(f.instance, "payload"), integer(2));
    EXPECT_EQ(cow.get(f.instance, "payload"), integer(1));
    overlay.start_transaction();
    const auto pinned = overlay.version();
    parent.start_transaction();
    parent.set(f.instance, "payload", Key::none(), integer(3));
    (void)parent.commit();
    EXPECT_EQ(overlay.version(), pinned);
    EXPECT_EQ(overlay.get(f.instance, "payload"), integer(2));
    overlay.rollback();
    EXPECT_EQ(overlay.get(f.instance, "payload"), integer(3));
}

TYPED_TEST_P(CoreConformance, ChildCreationRefusalPreservesParentTransaction) {
    auto storage = this->world.create();
    auto parent = storage->get_handle("main");
    const auto fixture = populate(parent);
    ASSERT_TRUE(parent.children().empty());
    const auto before = parent.version();
    parent.start_transaction();
    parent.set(fixture.instance, "payload", Key::none(), integer(42));
    auto copy = parent;
    for (const auto mode : {HandleMode::overlay, HandleMode::cow}) {
        try {
            (void)copy.create_handle(mode);
            FAIL() << "child creation must refuse an open parent transaction";
        } catch (const StateError &error) {
            EXPECT_EQ(error.reason(), StateFault::transaction_open);
        }
        EXPECT_TRUE(parent.children().empty());
        EXPECT_EQ(parent.in_transaction(), InTransaction::open);
        EXPECT_EQ(copy.in_transaction(), InTransaction::open);
        EXPECT_EQ(parent.version(), before);
        EXPECT_EQ(parent.get(fixture.instance, "payload"), integer(42));
    }
    const auto committed = parent.commit();
    EXPECT_EQ(committed, before.layers().front().change.next());
    EXPECT_EQ(parent.get(fixture.instance, "payload"), integer(42));
    const auto child = parent.create_handle(HandleMode::overlay);
    EXPECT_EQ(parent.children().size(), 1U);
    EXPECT_EQ(child.label(), parent.label() + ".1");
    EXPECT_EQ(parent.version().layers().front().change, committed);
}

TYPED_TEST_P(CoreConformance, IndependentHandleWritersAndSharedHandleCopies) {
    auto storage = this->world.create();
    auto parent = storage->get_handle("main");
    auto child = parent.create_handle(HandleMode::overlay);
    auto copy = parent;
    parent.start_transaction();
    child.start_transaction();
    EXPECT_EQ(copy.in_transaction(), InTransaction::open);
    EXPECT_EQ(child.in_transaction(), InTransaction::open);
    copy.rollback();
    child.rollback();
    EXPECT_EQ(parent.in_transaction(), InTransaction::none);
}

TYPED_TEST_P(CoreConformance, StorePropertiesAreLocalHistoricalAndReopenable) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto old = h.fixed();
    h.start_transaction();
    h.set_store("setting", Key::none(), Value::null_reference());
    const auto change = h.commit();
    EXPECT_EQ(h.try_get_store("setting"), Value::null_reference());
    EXPECT_FALSE(old.try_get_store("setting"));
    auto child = h.create_handle(HandleMode::overlay);
    EXPECT_FALSE(child.try_get_store("setting"));
    EXPECT_EQ(h.at(change).try_get_store("setting"), Value::null_reference());
    storage.reset();
    auto reopened = this->world.reopen();
    EXPECT_EQ(reopened->get_handle("main").try_get_store("setting"), Value::null_reference());
}

TYPED_TEST_P(CoreConformance, QueriesCaptureMembershipAndOwnMetadata) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto f = populate(h);
    h.start_transaction();
    h.set(f.instance, "payload", Key::none(), integer(5));
    (void)h.commit();
    const auto condition =
        Conditions::leaf("payload", Conditions::equals(Value::bigint(BigInt::from_int64(5))));
    auto cursor = h.find(f.concept_id, condition);
    h.start_transaction();
    h.set(f.instance, "payload", Key::none(), integer(6));
    (void)h.commit();
    const auto result = cursor.next();
    ASSERT_TRUE(result);
    EXPECT_EQ(result->instance_uuid(), f.instance);
    EXPECT_EQ(result->concept_uuid(), f.concept_id);
    EXPECT_TRUE(result->metadata().concept_descriptor(f.concept_id));
    EXPECT_FALSE(cursor.next());
    EXPECT_FALSE(h.find(f.concept_id, condition).next());
}

TYPED_TEST_P(CoreConformance, QueryPendingCreationsSurviveRollbackInCapturedCursor) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto f = populate(h);
    h.start_transaction();
    const auto instance = h.create_instance(f.concept_id, "");
    auto cursor = h.instances_of(f.concept_id);
    h.rollback();
    std::set<Uuid> ids;
    while (auto result = cursor.next()) {
        ids.insert(result->instance_uuid());
    }
    EXPECT_TRUE(ids.contains(instance));
    EXPECT_TRUE(ids.contains(f.instance));
    EXPECT_THROW((void)h.concept_of(instance), KeyError);
}

TYPED_TEST_P(CoreConformance, OrderedCanonicalKeysAndIndependentAnyEntryLooks) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto f = populate(h);
    h.start_transaction();
    h.set(f.instance, "payload", Key::integer(BigInt::from_int64(0)), integer(1));
    h.set(f.instance, "payload", Key::index(NumericCodec::position(0)), integer(2));
    h.set(f.instance, "payload", Key::flag(false), integer(3));
    (void)h.commit();
    EXPECT_EQ(h.keys(f.instance, "payload"),
              (std::vector<Key>{Key::flag(false), Key::index(NumericCodec::position(0))}));
    const auto condition = Conditions::all_of(
        {Conditions::leaf("payload", Conditions::any_entry(), Conditions::equals(integer(2))),
         Conditions::leaf("payload", Conditions::any_entry(), Conditions::equals(integer(3)))});
    const auto result = h.find(f.concept_id, condition).next();
    ASSERT_TRUE(result);
    EXPECT_EQ(result->instance_uuid(), f.instance);
}

TYPED_TEST_P(CoreConformance, SameLayerHistoryAndMergeRetainRemovals) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto f = populate(h);
    h.start_transaction();
    h.set(f.instance, "payload", Key::none(), integer(1));
    const auto first = h.commit();
    auto child = h.create_handle(HandleMode::overlay);
    child.start_transaction();
    child.remove(f.instance, "payload");
    (void)child.commit();
    const auto merged = child.merge_all_to_parent();
    EXPECT_FALSE(h.try_get(f.instance, "payload"));
    EXPECT_EQ(h.at(first).get(f.instance, "payload"), integer(1));
    EXPECT_EQ(h.last_change(f.instance), (LayerChange{h.uuid(), merged}));
    const auto previous = h.change_before(f.instance, {h.uuid(), merged});
    ASSERT_TRUE(previous);
    EXPECT_EQ(previous->change, first);
}

TYPED_TEST_P(CoreConformance, FailedInitialValuesAreAtomicAndInheritanceRejectsCycles) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto f = populate(h);
    h.start_transaction();
    EXPECT_THROW(
        (void)h.create_instance(f.concept_id, "", {{"undefined", Key::none(), integer(1)}}),
        ValueError);
    EXPECT_THROW(h.set(f.concept_id, "extends", Key::text("self"), Value::reference(f.concept_id)),
                 ValueError);
    const auto result = h.instances_of(f.concept_id).next();
    ASSERT_TRUE(result);
    EXPECT_EQ(result->instance_uuid(), f.instance);
    h.rollback();
}

TYPED_TEST_P(CoreConformance, CloseKeepsReadsAndRefusesWrites) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto f = populate(h);
    h.start_transaction();
    EXPECT_THROW(h.close(), StateError);
    h.rollback();
    h.close();
    EXPECT_EQ(h.concept_of(f.instance), f.concept_id);
    EXPECT_THROW(h.start_transaction(), StateError);
    EXPECT_THROW((void)h.create_handle(HandleMode::cow), StateError);
}

TYPED_TEST_P(CoreConformance, LongRandomRunMatchesSmallIndependentMapAcrossReopen) {
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto f = populate(h);
    std::map<Key, Value> expected;
    std::mt19937 random(81233);
    for (unsigned step = 0; step < 1000; ++step) {
        auto next = expected;
        h.start_transaction();
        const auto key =
            Key::index(NumericCodec::position(static_cast<std::int64_t>(random() % 17U)));
        const auto value = integer(static_cast<std::int64_t>(random() % 1000U));
        if (random() % 3U == 0 && next.contains(key)) {
            h.remove(f.instance, "payload", key);
            next.erase(key);
        } else {
            h.set(f.instance, "payload", key, value);
            next.insert_or_assign(key, value);
        }
        if (random() % 5U == 0) {
            h.rollback();
        } else {
            (void)h.commit();
            expected = std::move(next);
        }
        std::vector<Key> keys;
        for (const auto &[k, v] : expected) {
            keys.push_back(k);
            EXPECT_EQ(h.get(f.instance, "payload", k), v);
        }
        EXPECT_EQ(h.keys(f.instance, "payload"), keys);
        if (step % 100U == 0) {
            storage = this->world.reopen();
            h = storage->get_handle("main");
        }
    }
}

REGISTER_TYPED_TEST_SUITE_P(
    CoreConformance, BuiltinsAndRootIdentitySurviveReopen,
    BootstrapNumberingAndIndependentChildChanges, TransactionRefusalsRollbackAndNoChangeCommit,
    RawAbsenceNullAndRemovedDefinition, FixedViewsOwnTheirVersionAndDoNotSeePendingWrites,
    OverlayAndCowReadOnePropertyAtATime, ChildCreationRefusalPreservesParentTransaction,
    IndependentHandleWritersAndSharedHandleCopies, StorePropertiesAreLocalHistoricalAndReopenable,
    QueriesCaptureMembershipAndOwnMetadata, QueryPendingCreationsSurviveRollbackInCapturedCursor,
    OrderedCanonicalKeysAndIndependentAnyEntryLooks, SameLayerHistoryAndMergeRetainRemovals,
    FailedInitialValuesAreAtomicAndInheritanceRejectsCycles, CloseKeepsReadsAndRefusesWrites,
    LongRandomRunMatchesSmallIndependentMapAcrossReopen);
GTEST_ALLOW_UNINSTANTIATED_PARAMETERIZED_TEST(CoreConformance);
} // namespace gyldan::core::conformance
