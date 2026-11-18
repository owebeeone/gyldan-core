// Named numeric boundaries; model counters never wrap (CORE-17, CORE-130).
#pragma once
#include <compare>
#include <concepts>
#include <cstdint>
#include <limits>
#include "gyldan/base/number.h"
#include "gyldan/core/errors.h"

namespace gyldan::core {
struct NumericCodec;

template <class Tag, std::signed_integral Representation = std::int64_t> class SignedValue {
  public:
    using representation = Representation;

    static constexpr SignedValue zero() noexcept {
        return SignedValue(Representation{});
    }

    friend constexpr auto operator<=>(const SignedValue &, const SignedValue &) noexcept = default;

  private:
    friend struct NumericCodec;
    friend struct base::NumberAccess;

    explicit constexpr SignedValue(Representation value) noexcept : value_(value) {}

    static constexpr SignedValue from_representation(Representation value) noexcept {
        return SignedValue(value);
    }

    Representation value_;
};
struct IntegerValueTag;
struct ListPositionTag;
using IntegerValue = SignedValue<IntegerValueTag>;
using ListPosition = SignedValue<ListPositionTag>;

template <base::UnsignedRepresentation Representation = std::uint64_t>
class BasicChangeNumber
    : public base::TypedNumber<BasicChangeNumber<Representation>, Representation> {
    using Parent = base::TypedNumber<BasicChangeNumber<Representation>, Representation>;

  public:
    static constexpr BasicChangeNumber before_first() noexcept {
        return BasicChangeNumber(Representation{});
    }

    static constexpr BasicChangeNumber first() noexcept {
        return BasicChangeNumber(Representation{1});
    }

    constexpr BasicChangeNumber next() const {
        if (this->raw() == std::numeric_limits<Representation>::max()) {
            throw StateError(StateFault::number_exhausted);
        }
        return BasicChangeNumber(static_cast<Representation>(this->raw() + Representation{1}));
    }

  private:
    friend struct base::NumberAccess;

    explicit constexpr BasicChangeNumber(Representation value) noexcept : Parent(value) {}

    static constexpr BasicChangeNumber from_representation(Representation value) noexcept {
        return BasicChangeNumber(value);
    }
};

using ChangeNumber = BasicChangeNumber<>;

class RevisionNumber : public base::TypedNumber<RevisionNumber, std::uint64_t> {
  public:
    static constexpr RevisionNumber initial() noexcept {
        return RevisionNumber(0);
    }

  private:
    friend struct base::NumberAccess;

    explicit constexpr RevisionNumber(std::uint64_t value) noexcept : TypedNumber(value) {}

    static constexpr RevisionNumber from_representation(std::uint64_t value) noexcept {
        return RevisionNumber(value);
    }
};
struct OperationTag;
struct ModelFormatTag;
struct BuiltinManifestTag;

template <class Tag, base::UnsignedRepresentation Representation = std::uint64_t>
class Ordinal : public base::TypedNumber<Ordinal<Tag, Representation>, Representation> {
    using Parent = base::TypedNumber<Ordinal<Tag, Representation>, Representation>;

  public:
    static constexpr Ordinal first() noexcept {
        return Ordinal(Representation{1});
    }

    constexpr Ordinal next() const {
        if (this->raw() == std::numeric_limits<Representation>::max()) {
            throw StateError(StateFault::number_exhausted);
        }
        return Ordinal(static_cast<Representation>(this->raw() + Representation{1}));
    }

  private:
    friend struct base::NumberAccess;

    explicit constexpr Ordinal(Representation value) noexcept : Parent(value) {}

    static constexpr Ordinal from_representation(Representation value) noexcept {
        return Ordinal(value);
    }
};

using OperationNumber = Ordinal<OperationTag>;
using ModelFormatVersion = Ordinal<ModelFormatTag>;
using BuiltinManifestVersion = Ordinal<BuiltinManifestTag>;

// Explicit external/representation boundary; ordinary model APIs use named types.
struct NumericCodec {
    template <class Number>
    static constexpr Number from_external(typename Number::representation value) noexcept {
        return base::NumberAccess::make<Number>(value);
    }

    template <class Tag, std::signed_integral R>
    static constexpr SignedValue<Tag, R> signed_from_external(R value) noexcept {
        return SignedValue<Tag, R>(value);
    }

    template <class Number> static constexpr auto to_external(const Number &value) noexcept {
        return base::NumberAccess::raw(value);
    }

    template <class Tag, std::signed_integral R>
    static constexpr R to_external(const SignedValue<Tag, R> &value) noexcept {
        return value.value_;
    }

    static constexpr IntegerValue integer(std::int64_t value) noexcept {
        return IntegerValue(value);
    }

    static constexpr ListPosition position(std::int64_t value) noexcept {
        return ListPosition(value);
    }
};

struct ChangeNumberCodec {
    static constexpr ChangeNumber from_external(std::uint64_t value) noexcept {
        return NumericCodec::from_external<ChangeNumber>(value);
    }

    static constexpr std::uint64_t to_external(ChangeNumber value) noexcept {
        return NumericCodec::to_external(value);
    }
};
} // namespace gyldan::core
