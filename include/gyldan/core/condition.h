// Query-owned condition types, with a Core error boundary and factory facade.
#pragma once
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "gyldan/core/query_binding.h"
#include "gyldan/query/condition.h"
#include "gyldan/query/evaluate.h"

namespace gyldan::core {
using query::ConditionKind;
using query::LookKind;
using query::TestKind;
using query::Inclusion;
template <class Traits = FoundationTraits>
using BasicCondition = query::BasicCondition<BasicQueryBinding<Traits>>;
template <class Traits = FoundationTraits>
using BasicLook = query::BasicLook<BasicQueryBinding<Traits>>;
template <class Traits = FoundationTraits>
using BasicTest = query::BasicTest<BasicQueryBinding<Traits>>;
template <class Traits = FoundationTraits>
using BasicBound = query::BasicBound<BasicQueryBinding<Traits>>;
using Condition = BasicCondition<>;
using Look = BasicLook<>;
using Test = BasicTest<>;
using Bound = BasicBound<>;

// Apply at a Core-facing call boundary. Preserve returns/references and unrelated errors.
template <class Call> decltype(auto) with_query_errors(Call &&call) {
    try {
        return std::invoke(std::forward<Call>(call));
    } catch (const query::QueryError &error) {
        switch (error.reason()) {
        case query::QueryFault::empty_property: {
            throw ValueError(ValueFault::empty_property_name);
        }
        case query::QueryFault::no_entry_key: {
            throw ValueError(ValueFault::no_entry_key);
        }
        case query::QueryFault::no_order: {
            throw ValueError(ValueFault::nan_condition_value);
        }
        case query::QueryFault::unordered_range: {
            throw ValueError(ValueFault::unordered_condition_range);
        }
        case query::QueryFault::mixed_bounds: {
            throw ValueError(ValueFault::mixed_condition_bounds);
        }
        case query::QueryFault::invalid_substring_operand: {
            throw ValueError(ValueFault::wrong_value_kind);
        }
        case query::QueryFault::not_leaf: {
            throw StateError(StateFault::condition_not_leaf);
        }
        case query::QueryFault::not_entry_look: {
            throw StateError(StateFault::look_not_entry);
        }
        case query::QueryFault::scan_required: {
            throw StateError(StateFault::query_scan_required);
        }
        }
        throw ValueError(ValueFault::invalid_condition);
    }
}

// These functions construct the actual Query types, never a second tree.
// Native aliases' own static factories retain QueryError; this facade maps it.
template <class Traits = FoundationTraits> struct BasicConditions {
    using value_type = BasicValue<Traits>;
    using key_type = BasicKey<Traits>;
    using condition_type = BasicCondition<Traits>;
    using look_type = BasicLook<Traits>;
    using test_type = BasicTest<Traits>;
    using bound_type = BasicBound<Traits>;

    static look_type single_value() {
        return look_type::single_value();
    }

    static look_type any_entry() {
        return look_type::any_entry();
    }

    static look_type entry(key_type key) {
        return with_query_errors([&] { return look_type::entry(std::move(key)); });
    }

    static bound_type inclusive(value_type value) {
        return bound_type::inclusive(std::move(value));
    }

    static bound_type exclusive(value_type value) {
        return bound_type::exclusive(std::move(value));
    }

    static test_type equals(value_type value) {
        return with_query_errors([&] { return test_type::equals(std::move(value)); });
    }

    static test_type one_of(std::vector<value_type> values) {
        return with_query_errors([&] { return test_type::one_of(std::move(values)); });
    }

    static test_type in_range(std::optional<bound_type> lower, std::optional<bound_type> upper) {
        return with_query_errors(
            [&] { return test_type::in_range(std::move(lower), std::move(upper)); });
    }

    static test_type exists() {
        return test_type::exists();
    }

    static test_type substring(value_type value) {
        return with_query_errors([&] { return test_type::substring(std::move(value)); });
    }

    static condition_type leaf(std::string property, test_type test) {
        return with_query_errors(
            [&] { return condition_type::leaf(std::move(property), std::move(test)); });
    }

    static condition_type leaf(std::string property, look_type look, test_type test) {
        return with_query_errors([&] {
            return condition_type::leaf(std::move(property), std::move(look), std::move(test));
        });
    }

    static condition_type all_of(std::vector<condition_type> parts) {
        return condition_type::all_of(std::move(parts));
    }

    static condition_type any_of(std::vector<condition_type> parts) {
        return condition_type::any_of(std::move(parts));
    }

    static condition_type negation(condition_type part) {
        return condition_type::negation(std::move(part));
    }

    static const test_type &leaf_test(const condition_type &condition) {
        return with_query_errors([&]() -> const test_type & { return condition.test(); });
    }

    static const key_type &entry_key(const look_type &look) {
        return with_query_errors([&]() -> const key_type & { return look.key(); });
    }
};

using Conditions = BasicConditions<>;

// Readers are supplied/pinned by the caller; no property gathering or view ownership.
template <class Traits, class Reader>
bool evaluate_condition(const query::BasicCondition<BasicQueryBinding<Traits>> &condition,
                        const Reader &reader) {
    return with_query_errors([&] { return query::evaluate(condition, reader); });
}
} // namespace gyldan::core
