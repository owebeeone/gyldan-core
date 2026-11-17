#include <gyldan/core/core.h>
#include <gyldan/query/executor.h>
#include <gyldan/query/index.h>
#include <gyldan/testing/reason.h>
#include <gtest/gtest.h>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <limits>
#include <map>
#include <new>
#include <set>
#include <sstream>
#include <type_traits>
#include "numeric_fixture.h"

namespace {
namespace c = gyldan::core;
namespace q = gyldan::query;
using F = c::Conditions;
using gyldan::testing::reason_of;

c::Value integer(std::int64_t n) {
    return c::Value::integer(c::NumericCodec::integer(n));
}

c::Value big(std::string_view n) {
    return c::Value::bigint(c::BigInt::parse(n));
}

c::Key key(std::int64_t n) {
    return c::Key::index(c::NumericCodec::position(n));
}

struct Record {
    std::map<std::string, c::Value, std::less<>> singles;
    std::map<std::string, std::map<c::Key, c::Value>, std::less<>> entries;
};

struct Reader {
    const Record &record;

    const c::Value *single(std::string_view property) const {
        const auto found = record.singles.find(property);
        return found == record.singles.end() ? nullptr : &found->second;
    }

    const c::Value *entry(std::string_view property, const c::Key &selected) const {
        const auto found = record.entries.find(property);
        if (found == record.entries.end()) {
            return nullptr;
        }
        const auto slot = found->second.find(selected);
        return slot == found->second.end() ? nullptr : &slot->second;
    }

    template <class Predicate>
    bool any_entry(std::string_view property, const Predicate &predicate) const {
        const auto found = record.entries.find(property);
        if (found == record.entries.end()) {
            return false;
        }
        for (const auto &[entry_key, value] : found->second) {
            if (!entry_key.is_none() && predicate(value)) {
                return true;
            }
        }
        return false;
    }
};

bool holds(const c::Condition &condition, const Record &record) {
    return c::evaluate_condition(condition, Reader{record});
}

c::Condition equal(c::Value value) {
    return F::leaf("x", F::equals(std::move(value)));
}

static_assert(std::is_same_v<c::Condition, q::BasicCondition<c::QueryBinding>>);
static_assert(std::is_same_v<c::Look, q::BasicLook<c::QueryBinding>>);
static_assert(std::is_same_v<c::Test, q::BasicTest<c::QueryBinding>>);
static_assert(std::is_same_v<c::Bound, q::BasicBound<c::QueryBinding>>);
static_assert(std::is_same_v<c::ConditionKind, q::ConditionKind>);

TEST(CoreQuery, SharedTreeOwnsItsLiteralsAndEvaluatesDirectly) {
    auto text = std::string("hello");
    const auto condition = equal(c::Value::string(text));
    text.clear();
    EXPECT_EQ(condition.test().values().front().as_string(), "hello");
    EXPECT_TRUE(q::evaluate(condition, Reader{Record{{{"x", c::Value::string("hello")}}, {}}}));
    EXPECT_EQ(condition.look().kind(), c::LookKind::single_value);
    EXPECT_EQ(&F::leaf_test(condition), &condition.test());
    EXPECT_TRUE(holds(F::all_of({}), Record{}));
    EXPECT_FALSE(holds(F::any_of({}), Record{}));
    EXPECT_TRUE(holds(F::any_of({equal(integer(4)), equal(c::Value::string("hello"))}),
                      Record{{{"x", c::Value::string("hello")}}, {}}));
}

TEST(CoreQuery, PredicateNumericEqualityDoesNotChangeStoredIdentity) {
    const std::array values{integer(5), c::Value::real(5), big("5")};
    for (const auto &a : values) {
        for (const auto &b : values) {
            EXPECT_TRUE(holds(equal(a), Record{{{"x", b}}, {}}));
            EXPECT_EQ(a == b, a.kind() == b.kind());
        }
        EXPECT_FALSE(holds(equal(c::Value::boolean(true)), Record{{{"x", a}}, {}}));
        EXPECT_FALSE(holds(equal(c::Value::string("5")), Record{{{"x", a}}, {}}));
    }
    EXPECT_NE(c::Value::real(-0.0), c::Value::real(0.0));
    EXPECT_TRUE(holds(equal(c::Value::real(-0.0)), Record{{{"x", big("0")}}, {}}));
}

c::Value fixture_value(char kind, const std::string &payload) {
    if (kind == 'i') {
        return integer(std::stoll(payload));
    }
    if (kind == 'b') {
        return big(payload);
    }
    return c::Value::real(
        std::bit_cast<double>(static_cast<std::uint64_t>(std::stoull(payload, nullptr, 16))));
}

TEST(CoreQuery, ExactNumericRelationsAgreeWithPythonGoldenFixture) {
    std::ifstream input(numeric_fixture_path);
    ASSERT_TRUE(input.good());
    char a_kind{}, b_kind{};
    std::string a_text, b_text;
    int expected{};
    std::size_t count{};
    while (input >> a_kind >> a_text >> b_kind >> b_text >> expected) {
        const auto a = fixture_value(a_kind, a_text);
        const auto b = fixture_value(b_kind, b_text);
        const auto order = c::QueryBinding::compare(a, b);
        ASSERT_NE(order, std::partial_ordering::unordered);
        EXPECT_EQ(order < 0 ? -1 : order > 0 ? 1 : 0, expected) << a_text << " / " << b_text;
        EXPECT_EQ(holds(equal(a), Record{{{"x", b}}, {}}), expected == 0);
        EXPECT_EQ(
            holds(F::leaf("x", F::in_range(F::inclusive(a), std::nullopt)), Record{{{"x", b}}, {}}),
            expected <= 0);
        EXPECT_EQ(
            holds(F::leaf("x", F::in_range(std::nullopt, F::exclusive(a))), Record{{{"x", b}}, {}}),
            expected > 0);
        ++count;
    }
    EXPECT_EQ(count, 2304U);
    EXPECT_TRUE(input.eof());
}

TEST(CoreQuery, NullAbsenceAndReferenceTargetsRemainDistinct) {
    const auto exists = F::leaf("x", F::exists());
    EXPECT_FALSE(holds(exists, Record{}));
    const std::array values{
        c::Value::null(), c::Value::null_reference(), c::Value::reference(c::Uuid{}),
        c::Value::reference(c::Uuid::parse("12345678-1234-1234-1234-123456789abc"))};
    for (const auto &a : values) {
        const Record record{{{"x", a}}, {}};
        EXPECT_TRUE(holds(exists, record));
        EXPECT_FALSE(holds(F::leaf("x", F::in_range(std::nullopt, std::nullopt)), record));
        for (const auto &b : values) {
            EXPECT_EQ(holds(equal(b), record), a == b);
        }
        EXPECT_EQ(reason_of(&c::ValueError::reason,
                            [&] { (void)F::in_range(F::inclusive(a), std::nullopt); }),
                  c::ValueFault::unordered_condition_range);
    }
    EXPECT_TRUE(holds(F::negation(equal(c::Value::null())), Record{}));
}

TEST(CoreQuery, AllLooksUseBorrowedSlotsAndCanonicalKeys) {
    const auto wide = c::Key::integer(c::BigInt::parse("18446744073709551616"));
    const Record record{{{"x", integer(1)}},
                        {{"x",
                          {{key(0), integer(2)},
                           {wide, big("3")},
                           {c::Key::flag(true), c::Value::null()},
                           {c::Key::none(), integer(99)}}}}};
    EXPECT_TRUE(holds(equal(integer(1)), record));
    EXPECT_FALSE(holds(F::leaf("x", F::any_entry(), F::equals(integer(1))), record));
    EXPECT_FALSE(holds(F::leaf("x", F::any_entry(), F::equals(integer(99))), record));
    EXPECT_TRUE(
        holds(F::leaf("x", F::entry(c::Key::integer(c::BigInt{})), F::equals(integer(2))), record));
    EXPECT_TRUE(holds(F::leaf("x", F::entry(wide), F::equals(integer(3))), record));
    EXPECT_FALSE(holds(F::leaf("x", F::entry(c::Key::real(0)), F::exists()), record));
    EXPECT_TRUE(
        holds(F::leaf("x", F::entry(c::Key::flag(true)), F::equals(c::Value::null())), record));
    EXPECT_TRUE(holds(F::all_of({F::leaf("x", F::any_entry(), F::equals(integer(2))),
                                 F::leaf("x", F::any_entry(), F::equals(integer(3)))}),
                      record));
    EXPECT_FALSE(holds(F::leaf("x", F::any_entry(), F::exists()), Record{{{"x", integer(1)}}, {}}));
}

TEST(CoreQuery, NanIsStoredButCannotMatchNumericPredicatesOrEnterBuilders) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const auto value = c::Value::real(nan);
    const Record record{{{"x", value}}, {}};
    EXPECT_TRUE(holds(F::leaf("x", F::exists()), record));
    for (const auto &literal : {integer(0), big("0"), c::Value::real(0)}) {
        EXPECT_EQ(c::QueryBinding::compare(value, literal), std::partial_ordering::unordered);
        EXPECT_EQ(c::QueryBinding::compare(literal, value), std::partial_ordering::unordered);
        EXPECT_FALSE(holds(equal(literal), record));
        EXPECT_FALSE(holds(F::leaf("x", F::one_of({literal})), record));
        EXPECT_TRUE(holds(F::negation(equal(literal)), record));
        for (const bool low : {false, true}) {
            for (const bool high : {false, true}) {
                EXPECT_FALSE(holds(
                    F::leaf("x", F::in_range(
                                     low ? std::optional(F::inclusive(literal)) : std::nullopt,
                                     high ? std::optional(F::inclusive(literal)) : std::nullopt)),
                    record));
            }
        }
    }
    EXPECT_EQ(reason_of(&c::ValueError::reason, [&] { (void)F::equals(value); }),
              c::ValueFault::nan_condition_value);
    EXPECT_EQ(reason_of(&c::ValueError::reason, [&] { (void)F::one_of({integer(0), value}); }),
              c::ValueFault::nan_condition_value);
    EXPECT_EQ(reason_of(&c::ValueError::reason,
                        [&] { (void)F::in_range(F::inclusive(value), std::nullopt); }),
              c::ValueFault::nan_condition_value);
}

TEST(CoreQuery, CoreBoundaryMapsEveryQueryReasonAndPreservesOtherFailures) {
    EXPECT_EQ(reason_of(&c::ValueError::reason, [] { (void)F::entry(c::Key::none()); }),
              c::ValueFault::no_entry_key);
    EXPECT_EQ(reason_of(&c::ValueError::reason, [] { (void)F::leaf("", F::exists()); }),
              c::ValueFault::empty_property_name);
    EXPECT_EQ(reason_of(&c::ValueError::reason,
                        [] {
                            (void)F::in_range(F::inclusive(integer(1)),
                                              F::inclusive(c::Value::string("a")));
                        }),
              c::ValueFault::mixed_condition_bounds);
    EXPECT_EQ(reason_of(&c::StateError::reason, [] { (void)F::leaf_test(F::all_of({})); }),
              c::StateFault::condition_not_leaf);
    EXPECT_EQ(reason_of(&c::StateError::reason, [] { (void)F::entry_key(F::single_value()); }),
              c::StateFault::look_not_entry);
    EXPECT_THROW((void)c::Look::entry(c::Key::none()), q::QueryError);
    EXPECT_THROW(c::with_query_errors([] { throw std::bad_alloc(); }), std::bad_alloc);
    EXPECT_THROW(c::with_query_errors([] { throw std::runtime_error("reader failure"); }),
                 std::runtime_error);
    int count{};
    c::with_query_errors([&] { ++count; });
    int &reference = c::with_query_errors([&]() -> int & { return count; });
    EXPECT_EQ(&reference, &count);
    EXPECT_EQ(count, 1);
    EXPECT_FALSE(
        holds(F::leaf("x", F::in_range(F::inclusive(integer(6)), F::inclusive(integer(5)))),
              Record{{{"x", integer(5)}}, {}}));
    EXPECT_FALSE(holds(F::leaf("x", F::one_of({})), Record{{{"x", integer(5)}}, {}}));
}

class AdapterBigInt {
  public:
    static inline unsigned copies{};

    explicit AdapterBigInt(c::BigInt value) : value_(std::move(value)) {}

    AdapterBigInt(const AdapterBigInt &other) : value_(other.value_) {
        ++copies;
    }

    AdapterBigInt(AdapterBigInt &&) noexcept = default;
    AdapterBigInt &operator=(const AdapterBigInt &) = default;
    AdapterBigInt &operator=(AdapterBigInt &&) noexcept = default;

    static AdapterBigInt from_int64(std::int64_t value) {
        return AdapterBigInt(c::BigInt::from_int64(value));
    }

    auto to_int64() const {
        return value_.to_int64();
    }

    auto sign() const {
        return value_.sign();
    }

    auto compare(double value) const {
        return value_.compare(value);
    }

    friend bool operator==(const AdapterBigInt &a, const AdapterBigInt &b) {
        return a.value_ == b.value_;
    }

    friend auto operator<=>(const AdapterBigInt &a, const AdapterBigInt &b) {
        return a.value_ <=> b.value_;
    }

  private:
    c::BigInt value_;
};

struct AdapterTraits : c::FoundationTraits {
    using bigint_type = AdapterBigInt;
};

TEST(CoreQuery, ConfigurableBindingComparesWithoutBigintCopies) {
    using V = c::BasicValue<AdapterTraits>;
    using B = c::BasicQueryBinding<AdapterTraits>;
    const auto large = V::bigint(AdapterBigInt(c::BigInt::parse("9223372036854775808")));
    const auto small = V::integer(c::NumericCodec::integer(5));
    const auto real = V::real(0x1p63);
    AdapterBigInt::copies = 0;
    EXPECT_TRUE(B::compare(large, small) > 0);
    EXPECT_TRUE(B::compare(small, large) < 0);
    EXPECT_TRUE(B::compare(large, real) == 0);
    EXPECT_TRUE(B::compare(real, large) == 0);
    EXPECT_TRUE(B::compare(large, large) == 0);
    EXPECT_EQ(AdapterBigInt::copies, 0U);
    const auto condition = c::BasicConditions<AdapterTraits>::leaf(
        "x", c::BasicConditions<AdapterTraits>::equals(large));
    EXPECT_EQ(condition.test().values().front(), large);
}

TEST(CoreQuery, CompleteCandidateFallbackAgreesWithScanAndDeduplicatesOwners) {
    const std::vector<Record> records{Record{}, Record{{{"x", integer(5)}}, {}},
                                      Record{{{"x", big("6")}}, {}},
                                      Record{{{"x", c::Value::null_reference()}}, {}}};
    const auto condition = F::leaf("x", F::in_range(F::exclusive(integer(5)), std::nullopt));
    const std::vector<int> owners{0, 1, 1, 2, 2, 3};
    std::vector<int> expected;
    q::scan(
        condition, owners,
        [&](int owner) { return Reader{records.at(static_cast<std::size_t>(owner))}; },
        [&](int owner) { expected.push_back(owner); });
    EXPECT_EQ(expected, std::vector<int>({2}));
    for (const auto direction : {q::Direction::ascending, q::Direction::descending}) {
        const auto plan = q::plan(condition, q::IndexSpec({{"x", direction}}));
        EXPECT_EQ(plan.exactness, q::Exactness::superset);
        EXPECT_EQ(plan.source, q::CandidateSource::index);
        q::MapIndex<int> index;
        std::int64_t serial{};
        for (int owner : owners) {
            gyldan::key_encoding::KeyWriter writer;
            writer.integer(gyldan::key_encoding::SignedInteger64::from_native(serial++), direction);
            index.emplace(writer.take(), owner);
        }
        std::vector<int> actual;
        (void)q::execute_filtered(
            condition, plan, index, [](int owner) { return owner; },
            [&](int owner) { return Reader{records.at(static_cast<std::size_t>(owner))}; },
            [&](int owner) { actual.push_back(owner); });
        EXPECT_EQ(actual, expected);
    }
    const auto sparse = q::plan(
        condition, q::IndexSpec({{"x", q::Direction::ascending}}, q::IndexCoverage::sparse));
    EXPECT_EQ(sparse.source, q::CandidateSource::scan);
    EXPECT_EQ(reason_of(&c::StateError::reason,
                        [&] { c::with_query_errors([&] { (void)q::Traversal(sparse); }); }),
              c::StateFault::query_scan_required);
}
} // namespace
