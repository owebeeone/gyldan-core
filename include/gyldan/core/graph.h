// Graph selections over one captured view: the lens query operators.
//
// A selection is a tree of set expressions over instance identities: explicit
// identities and session parameters, concept scans, reference paths followed
// outward or inward, set algebra and filters. Named rules deliver the records
// they select at a detail level. Gyldan knows no application concepts here:
// concepts and properties are named and resolved in the queried view.
//
// The evaluator is written against the Core handle seam only, so it runs on
// every provider. It also records the read set of each evaluation (see
// Dependencies), so a caller can tell whether a later change can affect the
// result without evaluating again.
//
// The semantics are those of the reference evaluator in Core Py
// (gyldan_core.graph) and of dev-docs/LENS_QUERY_DESIGN.md in the workspace
// root; the lens conformance cases check both against an independent oracle.
// Status: first native stage. Each evaluation reads through the handle; there
// is no partial re-evaluation yet.
#pragma once

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "gyldan/core/handle.h"

namespace gyldan::core::graph {

enum class Direction { out, in };

// Ordered: a record reached by several rules keeps the highest level.
enum class Detail { ref = 0, summary = 1, full = 2 };

struct Predicate;
struct Node;
using PredicatePtr = std::shared_ptr<const Predicate>;
using NodePtr = std::shared_ptr<const Node>;

// One reference hop. Outward reads `property` on each current record and moves
// to its target. Inward moves to the records of `concept` whose `property`
// names a current record. `where` filters the records the step reaches.
struct Step {
    std::string property;
    Direction direction = Direction::out;
    std::string concept_name;
    PredicatePtr where;
};

using Path = std::vector<Step>;

enum class PredicateKind { condition, exists, compare };

// condition: the record's own values match, as for find.
// exists: following `left` from the record reaches a record (none, if negate).
// compare: the identities reached by `left` and `right` are equal (or differ).
struct Predicate {
    PredicateKind kind = PredicateKind::condition;
    std::optional<Condition> condition;
    Path left;
    Path right;
    bool negate = false;
    bool equal = true;
};

// An explicit identity, or a session parameter naming identities.
struct Item {
    std::optional<Uuid> identity;
    std::string parameter;
};

enum class NodeKind { ids, scan, follow, set_union, set_intersect, set_except, where };

// ids: `items`. scan: every instance of `concept_name`, derived concepts
// included, filtered by `condition` when present. follow: the records reached
// from `source` by repeating `steps` between `min_repeat` and `max_repeat`
// times (no maximum: until nothing new is reached); `include_source` adds the
// source records, and `fanout` keeps at most that many reached records per
// source record, in identity order. set_except: parts[0] minus parts[1].
// where: the records of `source` for which `predicate` holds.
struct Node {
    NodeKind kind = NodeKind::ids;
    std::vector<Item> items;
    std::string concept_name;
    std::optional<Condition> condition;
    NodePtr source;
    Path steps;
    std::size_t min_repeat = 1;
    std::optional<std::size_t> max_repeat = 1;
    bool include_source = false;
    std::optional<std::size_t> fanout;
    std::vector<NodePtr> parts;
    PredicatePtr predicate;
};

struct Rule {
    std::string name;
    NodePtr set;
    Detail detail = Detail::full;
};

// Rules plus the fields that make up a summary, keyed by concept name.
struct Selection {
    std::vector<Rule> rules;
    std::map<std::string, std::vector<std::string>> summaries;
};

using Parameters = std::map<std::string, std::vector<Uuid>>;

struct Record {
    Uuid concept_id;
    Detail detail = Detail::ref;
    // Projected fields in delivery order; absent values are left out.
    std::vector<std::pair<std::string, Value>> values;
};

// What one evaluation read. `reads` are (instance, property) slots; `whole`
// are records read as a whole, the concepts and property definitions behind a
// projection; `inward` are (concept, property) pairs searched by inward steps,
// where any record of that concept gaining or losing that reference can change
// the result; `scans` are concepts whose instances were enumerated.
struct Dependencies {
    std::set<std::pair<Uuid, std::string>> reads;
    std::set<Uuid> whole;
    std::set<std::pair<Uuid, std::string>> inward;
    std::set<Uuid> scans;
};

struct Result {
    Version version;
    std::map<Uuid, Record> records;
    Dependencies dependencies;
};

using Identities = std::set<Uuid>;

namespace detail {

template <class Traits> class Evaluation {
  public:
    using HandleType = BasicHandle<Traits>;

    Evaluation(HandleType handle, const Parameters &parameters)
        : handle_(std::move(handle)), parameters_(parameters) {}

    const HandleType &handle() const noexcept {
        return handle_;
    }

    Dependencies &dependencies() noexcept {
        return dependencies_;
    }

    Identities set(const Node &node) {
        switch (node.kind) {
        case NodeKind::ids: {
            Identities found;
            for (const auto &item : node.items) {
                if (item.identity) {
                    found.insert(*item.identity);
                } else {
                    const auto &named = parameter(item.parameter);
                    found.insert(named.begin(), named.end());
                }
            }
            return found;
        }
        case NodeKind::scan: {
            const auto concept_id = concept_named(node.concept_name);
            dependencies_.scans.insert(concept_id);
            return node.condition ? collect(handle_.find(concept_id, *node.condition))
                                  : collect(handle_.instances_of(concept_id));
        }
        case NodeKind::follow: {
            return follow(node, set(required(node.source)));
        }
        case NodeKind::set_union: {
            Identities found;
            for (const auto &part : node.parts) {
                const auto more = set(required(part));
                found.insert(more.begin(), more.end());
            }
            return found;
        }
        case NodeKind::set_intersect: {
            if (node.parts.empty()) {
                return {};
            }
            auto found = set(required(node.parts.front()));
            for (std::size_t index = 1; index < node.parts.size(); ++index) {
                const auto other = set(required(node.parts[index]));
                std::erase_if(found, [&](const Uuid &id) { return !other.contains(id); });
            }
            return found;
        }
        case NodeKind::set_except: {
            if (node.parts.size() != 2) {
                throw ValueError(ValueFault::invalid_condition);
            }
            auto found = set(required(node.parts[0]));
            for (const auto &id : set(required(node.parts[1]))) {
                found.erase(id);
            }
            return found;
        }
        case NodeKind::where: {
            const auto &predicate = required(node.predicate);
            auto found = set(required(node.source));
            std::erase_if(found, [&](const Uuid &id) { return !holds(id, predicate); });
            return found;
        }
        }
        throw ValueError(ValueFault::invalid_condition);
    }

    Uuid concept_of(const Uuid &identity) {
        if (const auto known = concepts_of_.find(identity); known != concepts_of_.end()) {
            return known->second;
        }
        const auto concept_id = handle_.concept_of(identity);
        concepts_of_.emplace(identity, concept_id);
        return concept_id;
    }

    // The value of a single-valued slot, recorded in the read set. A record
    // whose concept does not define the property simply has no value.
    const std::optional<Value> &value(const Uuid &identity, const std::string &property) {
        auto key = std::pair{identity, property};
        dependencies_.reads.insert(key);
        if (const auto known = values_.find(key); known != values_.end()) {
            return known->second;
        }
        std::optional<Value> found;
        try {
            found = handle_.try_get(identity, property, Key::none());
        } catch (const KeyError &) {
        } catch (const ValueError &) {
        }
        return values_.emplace(std::move(key), std::move(found)).first->second;
    }

    std::vector<std::pair<std::string, Value>> fields(const Uuid &identity, Detail detail,
                                                      const Selection &selection) {
        std::vector<std::pair<std::string, Value>> values;
        if (detail == Detail::ref) {
            return values;
        }
        const auto concept_id = concept_of(identity);
        // Reading a concept's definitions reads the concept and definition
        // records as a whole: any change to them can change the projection.
        dependencies_.whole.insert(concept_id);
        std::vector<std::string> names;
        if (detail == Detail::full) {
            for (const auto &definition : handle_.all_property_definitions(concept_id)) {
                dependencies_.whole.insert(definition.definition);
                names.push_back(definition.name);
            }
            // Inherited definitions come from ancestor concepts; a definition
            // added to an ancestor changes this projection without touching
            // this concept.
            for (const auto &ancestor : lineage(concept_id)) {
                dependencies_.whole.insert(ancestor);
            }
            std::sort(names.begin(), names.end());
            names.erase(std::unique(names.begin(), names.end()), names.end());
        } else {
            const auto name = handle_.try_get(concept_id, "name", Key::none());
            if (name && name->is_string()) {
                if (const auto listed = selection.summaries.find(name->as_string());
                    listed != selection.summaries.end()) {
                    names = listed->second;
                }
            }
        }
        for (const auto &name : names) {
            if (const auto &found = value(identity, name)) {
                values.emplace_back(name, *found);
            }
        }
        return values;
    }

  private:
    template <class T> static const T &required(const std::shared_ptr<const T> &part) {
        if (!part) {
            throw ValueError(ValueFault::invalid_condition);
        }
        return *part;
    }

    template <class Cursor> static Identities collect(Cursor cursor) {
        Identities found;
        while (const auto row = cursor.next()) {
            found.insert(row->instance_uuid());
        }
        return found;
    }

    const std::vector<Uuid> &parameter(const std::string &name) const {
        const auto found = parameters_.find(name);
        if (found == parameters_.end()) {
            throw KeyError(KeyFault::missing_value);
        }
        return found->second;
    }

    Uuid concept_named(const std::string &name) {
        if (const auto known = concepts_.find(name); known != concepts_.end()) {
            return known->second;
        }
        const auto concept_id = handle_.find_concept(name);
        concepts_.emplace(name, concept_id);
        return concept_id;
    }

    // The concept and every concept it extends, transitively.
    std::vector<Uuid> lineage(const Uuid &concept_id) {
        std::vector<Uuid> result;
        std::set<Uuid> seen;
        std::vector<Uuid> pending{concept_id};
        while (!pending.empty()) {
            const auto id = pending.back();
            pending.pop_back();
            if (!seen.insert(id).second) {
                continue;
            }
            result.push_back(id);
            for (const auto &key : handle_.keys(id, "extends")) {
                const auto parent = handle_.try_get(id, "extends", key);
                if (parent && parent->is_reference() && !parent->is_null_reference()) {
                    pending.push_back(*parent->as_reference());
                }
            }
        }
        return result;
    }

    Identities step(const Identities &records, const Step &hop) {
        Identities reached;
        if (hop.direction == Direction::out) {
            for (const auto &identity : records) {
                const auto &found = value(identity, hop.property);
                if (found && found->is_reference() && !found->is_null_reference()) {
                    reached.insert(*found->as_reference());
                }
            }
        } else if (!records.empty()) {
            std::vector<Value> targets;
            targets.reserve(records.size());
            for (const auto &identity : records) {
                targets.push_back(Value::reference(identity));
            }
            const auto concept_id = concept_named(hop.concept_name);
            dependencies_.inward.emplace(concept_id, hop.property);
            reached = collect(
                handle_.find(concept_id, Conditions::leaf(hop.property,
                                                          Conditions::one_of(std::move(targets)))));
        }
        if (hop.where) {
            std::erase_if(reached, [&](const Uuid &id) { return !holds(id, *hop.where); });
        }
        return reached;
    }

    Identities path(Identities records, const Path &steps) {
        for (const auto &hop : steps) {
            records = step(records, hop);
            if (records.empty()) {
                break;
            }
        }
        return records;
    }

    bool holds(const Uuid &identity, const Predicate &predicate) {
        switch (predicate.kind) {
        case PredicateKind::exists: {
            return path({identity}, predicate.left).empty() == predicate.negate;
        }
        case PredicateKind::compare: {
            const bool same = path({identity}, predicate.left) == path({identity}, predicate.right);
            return same == predicate.equal;
        }
        case PredicateKind::condition: {
            if (!predicate.condition) {
                throw ValueError(ValueFault::invalid_condition);
            }
            return condition_holds(identity, predicate);
        }
        }
        throw ValueError(ValueFault::invalid_condition);
    }

    static void condition_properties(const Condition &condition, std::vector<std::string> &out) {
        if (condition.kind() == ConditionKind::leaf) {
            out.push_back(condition.property());
            return;
        }
        for (const auto &part : condition.parts()) {
            condition_properties(part, out);
        }
    }

    // A record matches when find on its own concept returns it. The matching
    // set is computed once per (predicate, concept) in this evaluation.
    bool condition_holds(const Uuid &identity, const Predicate &predicate) {
        std::vector<std::string> properties;
        condition_properties(*predicate.condition, properties);
        for (auto &property : properties) {
            dependencies_.reads.emplace(identity, std::move(property));
        }
        const auto concept_id = concept_of(identity);
        auto key = std::pair{&predicate, concept_id};
        auto known = matches_.find(key);
        if (known == matches_.end()) {
            known = matches_
                        .emplace(key, collect(handle_.find(
                                          concept_id, Conditions::all_of({*predicate.condition}))))
                        .first;
        }
        return known->second.contains(identity);
    }

    Identities walk(const Node &node, const Identities &start) {
        Identities reached = node.include_source ? start : Identities{};
        Identities frontier = start;
        Identities seen = start;
        std::size_t depth = 0;
        while (!frontier.empty() && (!node.max_repeat || depth < *node.max_repeat)) {
            frontier = path(std::move(frontier), node.steps);
            ++depth;
            if (!node.max_repeat) {
                std::erase_if(frontier, [&](const Uuid &id) { return seen.contains(id); });
            }
            seen.insert(frontier.begin(), frontier.end());
            if (depth >= node.min_repeat) {
                reached.insert(frontier.begin(), frontier.end());
            }
        }
        return reached;
    }

    Identities follow(const Node &node, const Identities &source) {
        if (node.steps.empty()) {
            throw ValueError(ValueFault::invalid_condition);
        }
        if (!node.fanout) {
            return walk(node, source);
        }
        Identities result;
        for (const auto &identity : source) {
            const auto reached = walk(node, {identity});
            auto end = reached.begin();
            for (std::size_t kept = 0; kept < *node.fanout && end != reached.end(); ++kept) {
                ++end;
            }
            result.insert(reached.begin(), end);
        }
        return result;
    }

    HandleType handle_;
    const Parameters &parameters_;
    Dependencies dependencies_;
    std::map<std::string, Uuid> concepts_;
    std::map<Uuid, Uuid> concepts_of_;
    std::map<std::pair<Uuid, std::string>, std::optional<Value>> values_;
    std::map<std::pair<const Predicate *, Uuid>, Identities> matches_;
};

} // namespace detail

// The identities one set expression selects in `handle`'s view.
template <class Traits>
Identities evaluate_set(const BasicHandle<Traits> &handle, const Node &node,
                        const Parameters &parameters = {}) {
    detail::Evaluation<Traits> evaluation(core::detail::ReadCapture::from(handle), parameters);
    return evaluation.set(node);
}

// Evaluate every rule in one captured view of `handle`. A record reached by
// several rules is delivered once, at the highest detail among them.
template <class Traits>
Result evaluate(const BasicHandle<Traits> &handle, const Selection &selection,
                const Parameters &parameters = {}) {
    detail::Evaluation<Traits> evaluation(core::detail::ReadCapture::from(handle), parameters);
    std::map<Uuid, Detail> levels;
    for (const auto &rule : selection.rules) {
        if (!rule.set) {
            throw ValueError(ValueFault::invalid_condition);
        }
        for (const auto &identity : evaluation.set(*rule.set)) {
            auto [entry, inserted] = levels.emplace(identity, rule.detail);
            if (!inserted && rule.detail > entry->second) {
                entry->second = rule.detail;
            }
        }
    }
    Result result{evaluation.handle().version(), {}, {}};
    for (const auto &[identity, level] : levels) {
        Record record{evaluation.concept_of(identity), level,
                      evaluation.fields(identity, level, selection)};
        result.records.emplace(identity, std::move(record));
    }
    result.dependencies = std::move(evaluation.dependencies());
    return result;
}

} // namespace gyldan::core::graph
