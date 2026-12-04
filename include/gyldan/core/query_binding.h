// Domain binding only: Query owns the AST, predicate evaluator and planner.
#pragma once
#include <cmath>
#include <compare>
#include <optional>
#include <string_view>
#include "gyldan/core/key.h"
#include "gyldan/core/value.h"
#include "gyldan/query/value.h"

namespace gyldan::core {
template <class Traits = FoundationTraits> struct BasicQueryBinding {
    using value_type = BasicValue<Traits>;
    using key_type = BasicKey<Traits>;
    using big_integer_type = typename Traits::bigint_type;
    using integer_type = typename Traits::integer_type;

    static bool is_nan(const value_type &value) {
        return value.is_real() && std::isnan(value.as_real());
    }

    static bool number(const value_type &value) noexcept {
        return value.is_integer() || value.is_real() || value.is_bigint();
    }

    static bool ordered(const value_type &value) {
        return !is_nan(value) &&
               (number(value) || value.is_string() || value.is_boolean() || value.is_bytes());
    }

    static bool same_order_class(const value_type &a, const value_type &b) noexcept {
        return a.kind() == b.kind() || (number(a) && number(b));
    }

    static bool is_no_key(const key_type &key) noexcept {
        return key.is_none();
    }

    static std::partial_ordering compare(const value_type &a, const value_type &b) {
        // Stored NaNs are legal Core values. Guard both operands before casts.
        if (is_nan(a) || is_nan(b)) {
            return std::partial_ordering::unordered;
        }
        if (a.is_bigint()) {
            if (b.is_bigint()) {
                return a.as_bigint() <=> b.as_bigint();
            }
            if (b.is_real()) {
                return a.as_bigint().compare(b.as_real());
            }
            if (b.is_integer()) {
                return compare_big_integer(a.as_bigint(), b.as_integer());
            }
        }
        if (b.is_bigint() && number(a)) {
            return 0 <=> compare(b, a);
        }
        if (a.is_real()) {
            if (b.is_real()) {
                return a.as_real() <=> b.as_real();
            }
            if (b.is_integer()) {
                return query::compare_exact(a.as_real(), NumericCodec::to_external(b.as_integer()));
            }
        }
        if (b.is_real() && a.is_integer()) {
            return 0 <=> compare(b, a);
        }
        if (a.kind() != b.kind()) {
            return std::partial_ordering::unordered;
        }
        switch (a.kind()) {
        case ValueKind::integer: {
            return a.as_integer() <=> b.as_integer();
        }
        case ValueKind::boolean: {
            return a.as_boolean() <=> b.as_boolean();
        }
        case ValueKind::text: {
            return a.as_string().compare(b.as_string()) <=> 0;
        }
        case ValueKind::bytes: {
            return a.as_bytes() <=> b.as_bytes();
        }
        case ValueKind::null: {
            return std::partial_ordering::equivalent;
        }
        case ValueKind::reference: {
            return a.as_reference() == b.as_reference() ? std::partial_ordering::equivalent
                                                        : std::partial_ordering::unordered;
        }
        case ValueKind::real:
        case ValueKind::bigint: {
            break;
        }
        }
        return std::partial_ordering::unordered;
    }

    static std::optional<std::string_view> substring_view(const value_type &value) {
        if (value.is_string()) {
            return std::string_view(value.as_string());
        }
        if (value.is_bytes()) {
            const auto &bytes = value.as_bytes();
            if (bytes.empty()) {
                return std::string_view{};
            }
            return std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        }
        return std::nullopt;
    }

  private:
    static std::partial_ordering compare_big_integer(const big_integer_type &big,
                                                     integer_type integer) {
        if (const auto small = big.to_int64()) {
            return *small <=> NumericCodec::to_external(integer);
        }
        return big.sign() == bigint::Sign::negative ? std::partial_ordering::less
                                                    : std::partial_ordering::greater;
    }
};

using QueryBinding = BasicQueryBinding<>;
} // namespace gyldan::core
