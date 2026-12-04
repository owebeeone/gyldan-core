// Runtime hash adapters: never a persisted format. Bigint export may allocate.
#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string_view>
#include "gyldan/core/key.h"
#include "gyldan/core/value.h"

namespace gyldan::core {
namespace detail {
inline std::size_t combine_hash(std::size_t kind, std::size_t value) noexcept {
    constexpr std::size_t multiplier = 131;
    return kind * multiplier + value;
}
} // namespace detail

// std::hash-compatible numeric return types are an explicit external boundary.
template <class Traits = FoundationTraits> struct ValueHash {
    std::size_t operator()(const BasicValue<Traits> &value) const {
        std::size_t payload{};
        switch (value.kind()) {
        case ValueKind::text: {
            payload = std::hash<std::string_view>{}(value.as_string());
            break;
        }
        case ValueKind::integer: {
            payload = std::hash<std::int64_t>{}(NumericCodec::to_external(value.as_integer()));
            break;
        }
        case ValueKind::real: {
            payload = std::hash<std::uint64_t>{}(std::bit_cast<std::uint64_t>(value.as_real()));
            break;
        }
        case ValueKind::bigint: {
            payload = std::hash<std::string>{}(value.as_bigint().to_string());
            break;
        }
        case ValueKind::boolean: {
            payload = std::hash<bool>{}(value.as_boolean());
            break;
        }
        case ValueKind::null: {
            break;
        }
        case ValueKind::reference: {
            if (value.as_reference().has_value()) {
                payload = detail::combine_hash(
                    1, std::hash<typename Traits::uuid_type>{}(*value.as_reference()));
            }
            break;
        }
        case ValueKind::bytes: {
            const auto &bytes = value.as_bytes();
            const auto view = bytes.empty()
                                  ? std::string_view{}
                                  : std::string_view(reinterpret_cast<const char *>(bytes.data()),
                                                     bytes.size());
            payload = std::hash<std::string_view>{}(view);
            break;
        }
        }
        return detail::combine_hash(static_cast<std::size_t>(value.kind()), payload);
    }
};

template <class Traits = FoundationTraits> struct KeyHash {
    std::size_t operator()(const BasicKey<Traits> &key) const {
        std::size_t payload{};
        switch (key.kind()) {
        case KeyKind::none: {
            break;
        }
        case KeyKind::boolean: {
            payload = std::hash<bool>{}(key.as_flag());
            break;
        }
        case KeyKind::integer: {
            if (const auto small = key.as_index()) {
                payload = std::hash<std::int64_t>{}(NumericCodec::to_external(*small));
            } else {
                payload = std::hash<std::string>{}(key.as_large_integer().to_string());
            }
            break;
        }
        case KeyKind::real: {
            payload = std::hash<double>{}(key.as_real());
            break;
        }
        case KeyKind::text: {
            payload = std::hash<std::string_view>{}(key.as_text());
            break;
        }
        }
        return detail::combine_hash(static_cast<std::size_t>(key.kind()), payload);
    }
};
} // namespace gyldan::core

namespace std {
template <class Traits>
struct hash<gyldan::core::BasicValue<Traits>> : gyldan::core::ValueHash<Traits> {};

template <class Traits>
struct hash<gyldan::core::BasicKey<Traits>> : gyldan::core::KeyHash<Traits> {};
} // namespace std
