#include <gyldan/core/core.h>
#include <gyldan/testing/reason.h>
#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <limits>
#include <new>
#include <set>
#include <type_traits>
#include <unordered_set>
namespace c = gyldan::core;
namespace b = c::builtins;
using gyldan::testing::reason_of;

namespace {
c::IntegerValue integer(std::int64_t value) {
    return c::NumericCodec::integer(value);
}

c::Key position(std::int64_t value) {
    return c::Key::index(c::NumericCodec::position(value));
}

c::Uuid id(std::string_view text) {
    return c::Uuid::parse(text);
}

double bits(std::uint64_t value) {
    return std::bit_cast<double>(value);
}

const c::Value *slot(const b::Instance &instance, std::string_view name,
                     const c::Key &key = c::Key::none()) {
    for (const auto &property : instance.properties) {
        if (property.property == name && property.key == key) {
            return &property.value;
        }
    }
    return nullptr;
}
template <class A, class B>
concept Comparable = requires(A a, B z) {
    a == z;
    a <=> z;
};
static_assert(!std::is_constructible_v<c::IntegerValue, std::int64_t>);
static_assert(!std::is_convertible_v<c::IntegerValue, std::int64_t>);
static_assert(!Comparable<c::IntegerValue, c::ListPosition>);
static_assert(!Comparable<c::ChangeNumber, c::OperationNumber>);
static_assert(!std::is_default_constructible_v<c::Value>);

template <class T>
concept GraphAccessible = requires(T &&version) { std::forward<T>(version).graph(); };
static_assert(GraphAccessible<c::Version &>);
static_assert(GraphAccessible<const c::Version &>);
static_assert(!GraphAccessible<c::Version>);
static_assert(!GraphAccessible<const c::Version>);
static_assert(std::is_same_v<decltype(std::declval<c::Version>().bytes()), gyldan::base::Bytes>);
static_assert(std::is_same_v<decltype(std::declval<c::Version>().layers()), std::vector<c::LayerChange>>);
static_assert(std::is_same_v<decltype(std::declval<c::AmbiguousBranch>().candidates()), std::vector<c::Branch>>);

// Substitute the bigint collaborator. Its copy hook also detects hidden comparison copies.
class ObservedBigInt {
  public:
    static inline unsigned copies{};
    static inline bool fail_copy{};

    explicit ObservedBigInt(c::BigInt value) : value_(std::move(value)) {}

    ObservedBigInt(const ObservedBigInt &other) : value_(copy(other)) {
        ++copies;
    }

    ObservedBigInt(ObservedBigInt &&) noexcept = default;
    ObservedBigInt &operator=(const ObservedBigInt &) = default;
    ObservedBigInt &operator=(ObservedBigInt &&) noexcept = default;

    static ObservedBigInt from_int64(std::int64_t value) {
        return ObservedBigInt(c::BigInt::from_int64(value));
    }

    auto to_int64() const noexcept {
        return value_.to_int64();
    }

    auto sign() const noexcept {
        return value_.sign();
    }

    auto to_string() const {
        return value_.to_string();
    }

    friend bool operator==(const ObservedBigInt &a, const ObservedBigInt &z) {
        return a.value_ == z.value_;
    }

    friend auto operator<=>(const ObservedBigInt &a, const ObservedBigInt &z) {
        return a.value_ <=> z.value_;
    }

  private:
    static c::BigInt copy(const ObservedBigInt &other) {
        if (fail_copy) {
            throw std::bad_alloc();
        }
        return other.value_;
    }

    c::BigInt value_;
};

struct AlternateTraits : c::FoundationTraits {
    using bigint_type = ObservedBigInt;
};

struct CustomIntegerTag;
struct CustomIntegerTraits : c::FoundationTraits {
    using integer_type = c::SignedValue<CustomIntegerTag>;
};

struct NarrowIntegerTag;
struct NarrowIntegerTraits : c::FoundationTraits {
    using integer_type = c::SignedValue<NarrowIntegerTag, std::int32_t>;
};
} // namespace

TEST(Values, KindsRemainDistinctAtEqualNumericValues) {
    const std::array values{c::Value::integer(integer(5)), c::Value::real(5),
                            c::Value::bigint(c::BigInt::from_int64(5)), c::Value::boolean(true),
                            c::Value::string("5")};
    for (auto a = values.begin(); a != values.end(); ++a) {
        EXPECT_EQ(*a, *a);
        for (auto z = std::next(a); z != values.end(); ++z) {
            EXPECT_NE(*a, *z);
        }
    }
    EXPECT_EQ(values.front().type(), c::PropertyType::number);
    EXPECT_EQ(values.back().type(), c::PropertyType::string);
}

TEST(Values, EveryFloatBitSurvivesIdentityAndExtraction) {
    const std::array<std::uint64_t, 10> patterns{0,
                                                 0x8000000000000000ULL,
                                                 0x7ff0000000000000ULL,
                                                 0xfff0000000000000ULL,
                                                 0x7ff8000000000001ULL,
                                                 0x7ff8000000000002ULL,
                                                 0xfff8000000000001ULL,
                                                 0x7ff0000000000001ULL,
                                                 1,
                                                 0x0010000000000000ULL};
    for (const auto pattern : patterns) {
        const auto value = c::Value::real(bits(pattern));
        EXPECT_EQ(std::bit_cast<std::uint64_t>(value.as_real()), pattern);
        EXPECT_EQ(value, value);
        for (const auto other : patterns) {
            EXPECT_EQ(value == c::Value::real(bits(other)), pattern == other);
        }
    }
}

TEST(Values, TextOwnsArbitraryBytesWithoutNormalization) {
    std::string bytes("a\0\xff", 3);
    auto value = c::Value::string(bytes);
    bytes.assign("changed");
    EXPECT_EQ(value.as_string(), std::string("a\0\xff", 3));
    EXPECT_NE(c::Value::string("\xc3\xa9"), c::Value::string("e\xcc\x81"));
}

TEST(Values, BytesOwnThePayloadAndKeepTheirScalarIdentity) {
    const gyldan::base::Bytes expected{0x61, 0x00, 0xff};
    auto input = expected;
    const auto value = c::Value::bytes(input);
    input.clear();
    EXPECT_TRUE(value.is_bytes());
    EXPECT_EQ(value.kind(), c::ValueKind::bytes);
    EXPECT_EQ(value.type(), c::PropertyType::bytes);
    EXPECT_EQ(c::parse_type("bytes"), value.type());
    EXPECT_EQ(c::type_name(value.type()), "bytes");
    EXPECT_EQ(value.as_bytes(), expected);
    EXPECT_EQ(value, c::Value::bytes(expected));
    EXPECT_EQ(std::hash<c::Value>{}(value), std::hash<c::Value>{}(c::Value::bytes(expected)));
    EXPECT_NE(value, c::Value::string(std::string("a\0\xff", 3)));
    EXPECT_NE(c::Value::bytes({}), c::Value::null());
    EXPECT_EQ(reason_of(&c::ValueError::reason, [&] { static_cast<void>(value.as_string()); }),
              c::ValueFault::wrong_value_kind);
    const auto text = c::Value::string("different type");
    EXPECT_EQ(reason_of(&c::ValueError::reason, [&] { static_cast<void>(text.as_bytes()); }),
              c::ValueFault::wrong_value_kind);
}

TEST(Values, BigintAndReferencePayloadsAreOwned) {
    auto big = c::BigInt::parse("184467440737095516160000000000000000000");
    const auto original = big;
    const auto value = c::Value::bigint(big);
    big = c::BigInt::from_int64(0);
    EXPECT_EQ(value.as_bigint(), original);
    const auto target = id("12345678-1234-5678-9abc-def012345678");
    EXPECT_EQ(c::Value::reference(target).as_reference(), target);
}

TEST(Values, AbsenceNullAndNullReferenceNeverCollapse) {
    const std::optional<c::Value> absent;
    const auto null = c::Value::null();
    const auto reference = c::Value::null_reference();
    const auto nil_target = c::Value::reference(c::Uuid{});
    EXPECT_FALSE(absent.has_value());
    EXPECT_TRUE(null.is_null());
    EXPECT_TRUE(reference.is_null_reference());
    EXPECT_FALSE(nil_target.is_null_reference());
    EXPECT_NE(null, reference);
    EXPECT_NE(reference, nil_target);
    EXPECT_NE(null, nil_target);
    EXPECT_EQ(reference.type(), c::PropertyType::concept_instance);
}

TEST(Values, WrongExtractionHasNamedModelError) {
    const auto value = c::Value::boolean(false);
    EXPECT_EQ(reason_of(&c::ValueError::reason, [&] { static_cast<void>(value.as_integer()); }),
              c::ValueFault::wrong_value_kind);
    EXPECT_EQ(reason_of(&c::ValueError::reason, [&] { static_cast<void>(value.as_reference()); }),
              c::ValueFault::wrong_value_kind);
}

TEST(Values, AssignmentKeepsPreviousValueWhenCollaboratorCopyFails) {
    using V = c::BasicValue<AlternateTraits>;
    auto previous = V::string("retained");
    const auto incoming = V::bigint(ObservedBigInt(c::BigInt::parse("18446744073709551616")));
    ObservedBigInt::fail_copy = true;
    EXPECT_THROW(previous = incoming, std::bad_alloc);
    ObservedBigInt::fail_copy = false;
    EXPECT_EQ(previous, V::string("retained"));
    previous = incoming;
    EXPECT_EQ(previous, incoming);
}

TEST(Values, EqualValuesHaveEqualRuntimeHashes) {
    const std::array values{c::Value::null(), c::Value::null_reference(),
                            c::Value::reference(c::Uuid{}),
                            c::Value::real(bits(0x7ff8000000000001ULL)),
                            c::Value::bigint(c::BigInt::parse("999999999999999999999999999999"))};
    std::unordered_set<c::Value> unique;
    for (const auto &value : values) {
        unique.insert(value);
        unique.insert(value);
    }
    EXPECT_EQ(unique.size(), values.size());
}

TEST(Keys, AllSmallIntegerRepresentationsAreCanonical) {
    for (const auto value :
         {std::numeric_limits<std::int64_t>::min(), std::int64_t{-1}, std::int64_t{0},
          std::int64_t{1}, std::numeric_limits<std::int64_t>::max()}) {
        const auto a = position(value);
        const auto z = c::Key::integer(c::BigInt::from_int64(value));
        EXPECT_EQ(a, z);
        EXPECT_EQ(std::hash<c::Key>{}(a), std::hash<c::Key>{}(z));
        EXPECT_EQ(a.kind(), c::KeyKind::integer);
        ASSERT_TRUE(z.as_index().has_value());
        EXPECT_EQ(*z.as_index(), integer(value));
        EXPECT_FALSE(z.is_large_integer());
    }
}

TEST(Keys, CustomIntegerBindingKeepsPositionsAndBigintsCanonical) {
    using K = c::BasicKey<CustomIntegerTraits>;
    using Hash = std::hash<K>;
    for (const auto value :
         {std::numeric_limits<std::int64_t>::min(), std::int64_t{0},
          std::numeric_limits<std::int64_t>::max()}) {
        const auto big = c::BigInt::from_int64(value);
        const auto from_position = K::index(c::NumericCodec::position(value));
        const auto from_copy = K::integer(big);
        const auto from_move = K::integer(c::BigInt::from_int64(value));
        EXPECT_EQ(from_position, from_copy);
        EXPECT_EQ(from_position, from_move);
        EXPECT_EQ(Hash{}(from_position), Hash{}(from_copy));
        const auto index = from_position.as_index();
        ASSERT_TRUE(index.has_value());
        EXPECT_EQ(*index, c::NumericCodec::signed_from_external<CustomIntegerTag>(value));
        EXPECT_EQ(from_position.as_integer(), big);
    }
}

TEST(Keys, NarrowIntegerBindingKeepsOutOfRangeKeysInBigintForm) {
    using K = c::BasicKey<NarrowIntegerTraits>;
    constexpr std::int64_t minimum = std::numeric_limits<std::int32_t>::min();
    constexpr std::int64_t maximum = std::numeric_limits<std::int32_t>::max();
    const auto low = K::index(c::NumericCodec::position(minimum - 1));
    const auto high = K::index(c::NumericCodec::position(maximum + 1));
    const auto low_big = c::BigInt::from_int64(minimum - 1);
    const auto high_big = c::BigInt::from_int64(maximum + 1);
    EXPECT_EQ(low, K::integer(low_big));
    EXPECT_EQ(high, K::integer(c::BigInt::from_int64(maximum + 1)));
    EXPECT_EQ(low.as_integer(), low_big);
    EXPECT_EQ(high.as_integer(), high_big);
    EXPECT_FALSE(low.as_index().has_value());
    EXPECT_FALSE(high.as_index().has_value());

    const auto min_index = K::index(c::NumericCodec::position(minimum));
    const auto max_index = K::index(c::NumericCodec::position(maximum));
    ASSERT_TRUE(min_index.as_index().has_value());
    ASSERT_TRUE(max_index.as_index().has_value());
    EXPECT_LT(low, min_index);
    EXPECT_LT(min_index, max_index);
    EXPECT_LT(max_index, high);
}

TEST(Keys, WideIntegerOrderAtBothInt64Boundaries) {
    const auto low = c::Key::integer(c::BigInt::parse("-9223372036854775809"));
    const auto high = c::Key::integer(c::BigInt::parse("9223372036854775808"));
    EXPECT_LT(low, position(std::numeric_limits<std::int64_t>::min()));
    EXPECT_LT(position(std::numeric_limits<std::int64_t>::max()), high);
    EXPECT_LT(low, high);
    EXPECT_FALSE(low.as_index().has_value());
    EXPECT_EQ(high.as_large_integer().to_string(), "9223372036854775808");
    EXPECT_EQ(high.as_integer(), high.as_large_integer());
}

TEST(Keys, IntegerComparisonNeverCopiesExistingBigints) {
    using K = c::BasicKey<AlternateTraits>;
    const auto large = K::integer(ObservedBigInt(c::BigInt::parse("18446744073709551616")));
    const auto larger = K::integer(ObservedBigInt(c::BigInt::parse("18446744073709551617")));
    const auto small = K::index(c::NumericCodec::position(1));
    ObservedBigInt::copies = 0;
    EXPECT_LT(small, large);
    EXPECT_GT(large, small);
    EXPECT_LT(large, larger);
    EXPECT_NE(large, larger);
    EXPECT_EQ(ObservedBigInt::copies, 0U);
}

TEST(Keys, FailedAssignmentPreservesKey) {
    using K = c::BasicKey<AlternateTraits>;
    auto previous = K::text("retained");
    const auto incoming = K::integer(ObservedBigInt(c::BigInt::parse("18446744073709551616")));
    ObservedBigInt::fail_copy = true;
    EXPECT_THROW(previous = incoming, std::bad_alloc);
    ObservedBigInt::fail_copy = false;
    EXPECT_EQ(previous, K::text("retained"));
}

TEST(Keys, RealZeroNormalizedNaNRefusedInfinitiesOrdered) {
    const auto positive = c::Key::real(0.0), negative = c::Key::real(-0.0);
    EXPECT_EQ(positive, negative);
    EXPECT_FALSE(std::signbit(negative.as_real()));
    EXPECT_EQ(std::hash<c::Key>{}(positive), std::hash<c::Key>{}(negative));
    EXPECT_LT(c::Key::real(-std::numeric_limits<double>::infinity()), positive);
    EXPECT_LT(positive, c::Key::real(std::numeric_limits<double>::infinity()));
    for (const auto nan : {bits(0x7ff8000000000001ULL), bits(0x7ff0000000000001ULL)}) {
        EXPECT_EQ(reason_of(&c::ValueError::reason, [&] { static_cast<void>(c::Key::real(nan)); }),
                  c::ValueFault::invalid_key);
    }
}

TEST(Keys, KindsHaveSpecifiedOrderAndDifferentIdentities) {
    const std::array ordered{c::Key::none(),  c::Key::flag(false), c::Key::flag(true),
                             position(-1),    position(1),         c::Key::real(-1000),
                             c::Key::real(1), c::Key::text(""),    c::Key::text("1")};
    for (auto a = ordered.begin(); a != ordered.end(); ++a) {
        EXPECT_EQ(*a, *a);
        for (auto z = std::next(a); z != ordered.end(); ++z) {
            EXPECT_LT(*a, *z);
            EXPECT_NE(*a, *z);
        }
    }
}

TEST(Keys, UnicodeOrderUsesCodePointsNotSignedCharsOrUtf16Units) {
    EXPECT_LT(c::Key::text("z"), c::Key::text("\xc3\xa9"));
    EXPECT_LT(c::Key::text("\xee\x80\x80"), c::Key::text("\xf0\x90\x80\x80"));
    EXPECT_LT(c::Key::text("foo"), c::Key::text("fooex"));
    EXPECT_LT(c::Key::text(std::string("a\0b", 3)), c::Key::text("aa"));
}

TEST(Keys, WrongExtractionHasNamedError) {
    const auto key = c::Key::none();
    EXPECT_EQ(reason_of(&c::ValueError::reason, [&] { static_cast<void>(key.as_index()); }),
              c::ValueFault::wrong_key_kind);
    EXPECT_EQ(reason_of(&c::ValueError::reason, [&] { static_cast<void>(position(1).as_real()); }),
              c::ValueFault::wrong_key_kind);
}

TEST(Keys, RandomizedOrderAndHashRespectCanonicalIdentity) {
    std::vector<c::Key> keys;
    for (std::int64_t value = -40; value < 40; ++value) {
        keys.push_back(position(value));
        keys.push_back(c::Key::integer(c::BigInt::from_int64(value)));
    }
    std::reverse(keys.begin(), keys.end());
    std::sort(keys.begin(), keys.end());
    std::set<c::Key> ordered(keys.begin(), keys.end());
    std::unordered_set<c::Key> hashed(keys.begin(), keys.end());
    EXPECT_EQ(ordered.size(), 80U);
    EXPECT_EQ(hashed.size(), ordered.size());
    EXPECT_TRUE(std::is_sorted(keys.begin(), keys.end()));
}

TEST(Numbers, NamedBoundariesRoundTripAndNarrowCountersRefuseWrap) {
    using Narrow = c::BasicChangeNumber<std::uint8_t>;
    auto change = Narrow::first();
    for (unsigned n = 1; n < 255; ++n) {
        change = change.next();
    }
    EXPECT_EQ(c::NumericCodec::to_external(change), 255U);
    EXPECT_EQ(reason_of(&c::StateError::reason, [&] { static_cast<void>(change.next()); }),
              c::StateFault::number_exhausted);
    EXPECT_EQ(c::ChangeNumber::before_first().next(), c::ChangeNumber::first());
    EXPECT_EQ(c::ChangeNumberCodec::from_external(123),
              c::NumericCodec::from_external<c::ChangeNumber>(123));
    EXPECT_EQ(c::ChangeNumberCodec::to_external(c::ChangeNumberCodec::from_external(123)), 123U);
}

TEST(Numbers, DistinctOrdinalExhaustionIsChecked) {
    using SmallOperation = c::Ordinal<c::OperationTag, std::uint8_t>;
    const auto last = c::NumericCodec::from_external<SmallOperation>(255);
    EXPECT_EQ(reason_of(&c::StateError::reason, [&] { static_cast<void>(last.next()); }),
              c::StateFault::number_exhausted);
    EXPECT_EQ(c::OperationNumber::first().next(),
              c::NumericCodec::from_external<c::OperationNumber>(2));
}

TEST(Identities, VersionsPreserveOrderedLayerCoordinates) {
    const auto parent = b::concept_id, child = b::property_id;
    const auto parent_view = c::Version::compose({parent, c::ChangeNumberCodec::from_external(7)});
    const auto a = c::Version::compose({child, c::ChangeNumberCodec::from_external(3)},
                                       {{c::HandleMode::overlay, parent_view}});
    const auto same = c::Version::from_text(a.to_text());
    const auto reversed = c::Version::compose(a.layers().back(),
        {{c::HandleMode::overlay, c::Version::compose(a.layers().front())}});
    EXPECT_EQ(a, same);
    EXPECT_NE(a, reversed);
    EXPECT_EQ(a.layers().front().handle, child);
    EXPECT_EQ(a.layers().back().change, c::ChangeNumberCodec::from_external(7));
}

TEST(Identities, EmptyOrRepeatedLayersRefuseByName) {
    EXPECT_EQ(reason_of(&c::ValueError::reason, [] { static_cast<void>(c::Version(taut::CaptureGraph{})); }),
              c::ValueFault::invalid_version);
    const auto layer = c::LayerChange{b::concept_id, c::ChangeNumber::first()};
    EXPECT_EQ(
        reason_of(&c::ValueError::reason, [&] { static_cast<void>(c::Version::compose(layer, {{c::HandleMode::cow, c::Version::compose(layer)}, {c::HandleMode::overlay, c::Version::compose(layer)}})); }),
        c::ValueFault::invalid_version);
}

TEST(Identities, OutcomesCannotAttachChangeToNoncommit) {
    EXPECT_EQ(c::TransactionOutcome::unknown().status(), c::TransactionStatus::unknown);
    EXPECT_FALSE(c::TransactionOutcome::not_committed().change().has_value());
    EXPECT_FALSE(c::TransactionOutcome::committed().change().has_value());
    EXPECT_EQ(c::TransactionOutcome::committed(c::ChangeNumber::first()).change(),
              c::ChangeNumber::first());
}

TEST(Errors, CategoriesAndCommitIdentitiesRemainCatchable) {
    const c::CommitOutcomeUnknown error(b::concept_id, b::property_id);
    EXPECT_EQ(error.reason(), c::StateFault::outcome_unknown);
    EXPECT_EQ(error.handle(), b::concept_id);
    EXPECT_EQ(error.transaction(), b::property_id);
    EXPECT_EQ(c::WriterBusy(b::concept_id).reason(), c::StateFault::writer_busy);
    EXPECT_EQ(c::KeyError(c::KeyFault::missing_value).reason(), c::KeyFault::missing_value);
    EXPECT_EQ(reason_of(&c::ValueError::reason, [] { c::require_property_name(""); }),
              c::ValueFault::empty_property_name);
    EXPECT_NO_THROW(c::require_property_name(std::string_view("a\0b", 3)));
    static_assert(std::is_base_of_v<std::logic_error, c::StateError>);
    static_assert(!std::is_base_of_v<c::StateError, gyldan::base::Damaged>);
}

TEST(Builtins, PropertyTypeNamesAreExactAndUnknownIsDeclarationOnly) {
    for (const auto name :
         {"string", "number", "bigint", "boolean", "null", "concept_instance", "unknown", "bytes", "handle"}) {
        EXPECT_EQ(c::type_name(c::parse_type(name)), name);
    }
    EXPECT_EQ(c::storage_type(c::PropertyType::handle), c::PropertyType::string);
    for (const auto name : {"", "integer", "NUMBER", "bool"}) {
        EXPECT_EQ(
            reason_of(&c::ValueError::reason, [&] { static_cast<void>(c::parse_type(name)); }),
            c::ValueFault::unknown_property_type);
    }
}

TEST(Builtins, UuidsMatchPublishedRequirementFixtures) {
    const std::array expected{
        "92bf4a45-2d96-5038-868e-e92ccefc6052", "0a99b202-ba30-5448-937c-34fd2983fb63",
        "e3cffd5e-dfe4-5611-adf1-a8bce63a5eb6", "5e829a95-8801-5c50-9123-a1505d8c44e2",
        "f3f25d2f-3419-5585-a4d2-3f6641f632e9", "f3876d77-9599-53f7-9f40-a8ae3022697e",
        "3b650e6c-8467-543d-9771-ce9113cac802", "9def06b4-4e4e-5edf-8033-83e667f95a0e",
        "de459e6c-f541-56ae-a09b-4041d4637ca0", "730dfd35-5027-5b06-b70d-189adc16e666",
        "987953db-2d6c-50d9-9675-07bce176a9d0", "4229c350-b547-58b5-90ca-1f163f853645",
        "bb61bdfb-580f-5566-801a-a8c3bcae1686", "e470b9aa-3089-5cf8-a103-06d497f91c29"};
    const auto instances = b::instances();
    ASSERT_EQ(instances.size(), expected.size());
    for (auto a = instances.begin(); a != instances.end(); ++a) {
        const auto offset = std::distance(instances.begin(), a);
        EXPECT_EQ(a->identity.text(), expected.at(static_cast<std::size_t>(offset)));
    }
    EXPECT_EQ(b::namespace_id.text(), "56f5715e-1c28-51b0-9d9a-bc13c4544663");
}

TEST(Builtins, BootstrapGraphIsCompleteOwnedAndSelfDescribing) {
    auto instances = b::instances();
    ASSERT_EQ(instances.size(), 14U);
    std::set<c::Uuid> ids;
    for (const auto &instance : instances) {
        EXPECT_TRUE(ids.insert(instance.identity).second);
    }
    for (const auto &instance : instances) {
        EXPECT_TRUE(ids.contains(instance.concept_identity));
        ASSERT_NE(slot(instance, "name"), nullptr);
        for (const auto &property : instance.properties) {
            if (property.value.is_reference()) {
                ASSERT_TRUE(property.value.as_reference().has_value());
                EXPECT_TRUE(ids.contains(*property.value.as_reference()));
            }
        }
    }
    EXPECT_EQ(instances.front().concept_identity, b::concept_id);
    EXPECT_EQ(instances.at(1).concept_identity, b::concept_id);
    EXPECT_EQ(instances.front().properties.size(), 6U);
    EXPECT_EQ(instances.at(1).properties.size(), 12U);
    for (const auto &definition : b::definitions) {
        const auto found = std::find_if(instances.begin(), instances.end(), [&](const auto &item) {
            return item.identity == definition.identity;
        });
        ASSERT_NE(found, instances.end());
        EXPECT_EQ(slot(*found, "property_type")->as_string(), c::type_name(definition.type));
        EXPECT_EQ(slot(*found, "required")->as_boolean(),
                  definition.required == c::Required::required);
        EXPECT_EQ(slot(*found, "default"), nullptr);
        const auto validator = slot(*found, "validator");
        if (definition.validator) {
            ASSERT_NE(validator, nullptr);
            EXPECT_EQ(validator->as_string(), *definition.validator);
        } else {
            EXPECT_EQ(validator, nullptr);
        }
        EXPECT_EQ(slot(instances.front(), "properties",
                       c::Key::text(std::string(definition.name))) != nullptr,
                  definition.applies_to(b::concept_id));
        EXPECT_EQ(slot(instances.at(1), "properties", c::Key::text(std::string(definition.name))) !=
                      nullptr,
                  definition.applies_to(b::property_id));
    }
    instances.front().properties.clear();
    EXPECT_EQ(b::instances().front().properties.size(), 6U);
}
