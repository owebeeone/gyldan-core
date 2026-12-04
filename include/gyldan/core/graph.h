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
// `evaluate_tracked` keeps, for every operator node and every projected
// record, the result and what producing it read. `advance` moves a tracked
// selection to a newer view: it collects the slots written and the instances
// created between the two versions, re-evaluates only the nodes and
// projections whose read sets they meet, and reports the delta.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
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
    // The record's last change in each layer of the view that changed it, in
    // the view's layer order: a client's edit precondition. Empty at `ref`.
    std::vector<LayerChange> changes;
    // The names of the rules that reached the record, in selection order.
    std::vector<std::string> rules;
    friend bool operator==(const Record &, const Record &) = default;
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

    void merge(const Dependencies &other) {
        reads.insert(other.reads.begin(), other.reads.end());
        whole.insert(other.whole.begin(), other.whole.end());
        inward.insert(other.inward.begin(), other.inward.end());
        scans.insert(other.scans.begin(), other.scans.end());
    }

    friend bool operator==(const Dependencies &, const Dependencies &) = default;
};

struct Result {
    Version version;
    std::map<Uuid, Record> records;
    Dependencies dependencies;
};

using Identities = std::set<Uuid>;

// One operator node's result and what producing it read, its inputs included.
struct NodeMemo {
    Identities result;
    Dependencies dependencies;
};

// A result plus what is needed to advance it. `nodes` is indexed by each
// node's position in a pre-order walk of the selection's rules, so a tracked
// result must be advanced with the same selection and parameters.
struct Tracked {
    Result result;
    std::vector<std::optional<NodeMemo>> nodes;
    std::map<Uuid, Dependencies> projections;
    std::optional<ViewIdentity> capture;
};

struct Delta {
    Version from;
    Version to;
    std::map<Uuid, Record> added;
    std::set<Uuid> removed;
    std::map<Uuid, Record> updated;

    bool empty() const noexcept {
        return added.empty() && removed.empty() && updated.empty();
    }
};

// `affected` is false when nothing changed between the versions met the read
// set, and nothing was evaluated. The counts say how much work was reused.
struct Advance {
    Delta delta;
    Tracked tracked;
    bool affected = false;
    std::size_t nodes_evaluated = 0;
    std::size_t nodes_reused = 0;
    std::size_t projections_evaluated = 0;
    std::size_t projections_reused = 0;
};

// The slots written and the instances created between two versions of one
// handle, across every occurrence visible in `to`. `complete` is false when
// the DAG shape changes or an occurrence moves backwards; nothing can then
// be reused based on local writes alone.
struct Changes {
    std::set<std::pair<Uuid, std::string>> slots;
    std::set<Uuid> created;
    bool complete = true;
    bool migration_schema_changed = false;
};

template <class Traits>
Changes changes_between(const BasicHandle<Traits> &handle, const Version &from, const Version &to) {
    Changes changes;
    const auto &before = from.graph().nodes;
    const auto &after = to.graph().nodes;
    if (before.size() != after.size()) {
        changes.complete = false;
        return changes;
    }
    for (std::size_t i = 0; i < before.size(); ++i) {
        if (before[i].handle != after[i].handle || from.layer(i).change > to.layer(i).change ||
            !std::ranges::equal(before[i].links, after[i].links, [](const auto &a, const auto &b) {
                return a.mode == b.mode && a.target == b.target;
            })) {
            changes.complete = false;
            return changes;
        }
    }
    std::set<std::pair<Uuid, std::uint64_t>> visited;
    for (std::size_t i = 0; i < after.size(); ++i) {
        const auto layer = to.layer(i);
        const auto first = NumericCodec::to_external(from.layer(i).change);
        const auto last = NumericCodec::to_external(layer.change);
        if (first == last) {
            continue;
        }
        for (std::uint64_t number = first + 1;; ++number) {
            const LayerChange change{layer.handle,
                                     NumericCodec::from_external<ChangeNumber>(number)};
            try {
                if (visited.emplace(layer.handle, number).second) {
                    for (const auto &slot : handle.changed_properties(change)) {
                        changes.slots.emplace(slot.instance, slot.property);
                        changes.migration_schema_changed =
                            changes.migration_schema_changed || slot.property == "migration_head";
                    }
                    for (const auto &instance : handle.created_instances(change)) {
                        changes.created.insert(instance);
                    }
                }
            } catch (const KeyError &error) {
                if (error.reason() != KeyFault::unknown_change) {
                    throw;
                }
            }
            if (number == last) {
                break;
            }
        }
    }
    return changes;
}

namespace detail {

// Whether a set of changes can alter what a read set describes, judged in the
// newer view.
template <class Traits> class ChangeTest {
  public:
    ChangeTest(BasicHandle<Traits> handle, const Changes &changes)
        : handle_(std::move(handle)), changes_(changes) {
        for (const auto &[instance, property] : changes_.slots) {
            touched_.insert(instance);
        }
    }

    bool affects(const Dependencies &found) {
        if (!changes_.complete || changes_.migration_schema_changed) {
            return true;
        }
        for (const auto &slot : changes_.slots) {
            if (found.reads.contains(slot) || found.whole.contains(slot.first)) {
                return true;
            }
            for (const auto &[concept_id, property] : found.inward) {
                if (property == slot.second && is_a(slot.first, concept_id)) {
                    return true;
                }
            }
        }
        // A scanned concept gains a member when one is created, and its
        // filtered members change when any of their slots do.
        for (const auto &concept_id : found.scans) {
            for (const auto &instance : touched_) {
                if (is_a(instance, concept_id)) {
                    return true;
                }
            }
            for (const auto &instance : changes_.created) {
                if (is_a(instance, concept_id)) {
                    return true;
                }
            }
        }
        return false;
    }

  private:
    bool is_a(const Uuid &instance, const Uuid &ancestor) {
        const auto key = std::pair{instance, ancestor};
        if (const auto known = is_a_.find(key); known != is_a_.end()) {
            return known->second;
        }
        bool result = false;
        try {
            result = handle_.concept_is_a(handle_.concept_of(instance), ancestor);
        } catch (const KeyError &) {
        }
        is_a_.emplace(key, result);
        return result;
    }

    BasicHandle<Traits> handle_;
    const Changes &changes_;
    std::set<Uuid> touched_;
    std::map<std::pair<Uuid, Uuid>, bool> is_a_;
};

template <class Traits> class Evaluation {
  public:
    using HandleType = BasicHandle<Traits>;

    // `prior` and `test`, when given, let nodes and projections whose read
    // sets no change meets be reused from an earlier evaluation.
    Evaluation(HandleType handle, const Selection *selection, const Parameters &parameters,
               const Tracked *prior = nullptr, ChangeTest<Traits> *test = nullptr)
        : handle_(std::move(handle)), parameters_(parameters), prior_(prior), test_(test) {
        frames_.emplace_back();
        if (selection) {
            for (const auto &rule : selection->rules) {
                if (!rule.set) {
                    throw ValueError(ValueFault::invalid_condition);
                }
                number(*rule.set);
            }
        }
        memo_.resize(index_.size());
        if (prior_ && prior_->nodes.size() != memo_.size()) {
            throw ValueError(ValueFault::invalid_condition);
        }
    }

    const HandleType &handle() const noexcept {
        return handle_;
    }

    std::size_t nodes_evaluated() const noexcept {
        return evaluated_;
    }

    std::size_t nodes_reused() const noexcept {
        return reused_;
    }

    std::vector<std::optional<NodeMemo>> take_nodes() {
        return std::move(memo_);
    }

    // What everything outside a node frame read since the last call.
    Dependencies take_frame() {
        auto top = std::move(frames_.back());
        frames_.back() = {};
        return top;
    }

    Identities set(const Node &node) {
        const auto position = index_.find(&node);
        if (position == index_.end()) {
            return compute(node);
        }
        const auto index = position->second;
        if (memo_[index]) {
            frames_.back().merge(memo_[index]->dependencies);
            return memo_[index]->result;
        }
        if (prior_ && test_ && prior_->nodes[index] &&
            !test_->affects(prior_->nodes[index]->dependencies)) {
            adopt(node);
            ++reused_;
            frames_.back().merge(memo_[index]->dependencies);
            return memo_[index]->result;
        }
        frames_.emplace_back();
        auto result = compute(node);
        auto found = std::move(frames_.back());
        frames_.pop_back();
        frames_.back().merge(found);
        memo_[index] = NodeMemo{result, std::move(found)};
        ++evaluated_;
        return result;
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
        frames_.back().reads.insert(key);
        if (const auto known = values_.find(key); known != values_.end()) {
            return known->second;
        }
        std::optional<Value> found;
        try {
            found = handle_.try_get(identity, property, Key::none());
        } catch (const KeyError &) {
        }
        return values_.emplace(std::move(key), std::move(found)).first->second;
    }

    // The last local change to `identity` at each distinct captured subview,
    // in precedence order, with repeated actual coordinates delivered once.
    // Any write to the record moves it, so the record is read as a whole.
    // A `ref` delivery carries the identity only.
    std::vector<LayerChange> changes(const Uuid &identity, Detail detail) {
        std::vector<LayerChange> found;
        if (detail == Detail::ref) {
            return found;
        }
        frames_.back().whole.insert(identity);
        const auto view = handle_.version();
        const auto &nodes = view.graph().nodes;
        std::vector<bool> visited(nodes.size());
        std::vector<std::pair<std::size_t, std::size_t>> stack;
        std::vector<Uuid> path;
        std::set<std::pair<Uuid, ChangeNumber>> coordinates;
        const auto visit = [&](std::size_t index) {
            visited[index] = true;
            stack.emplace_back(index, 0);
            try {
                auto cursor = handle_.instance_history(identity, path);
                if (const auto entry = cursor.current(); entry &&
                    coordinates.emplace(entry->source.handle, entry->source.change).second) {
                    found.push_back(entry->source);
                }
            } catch (const KeyError &error) {
                if (error.reason() != KeyFault::unknown_instance) {
                    throw;
                }
            }
        };
        visit(nodes.size() - 1);
        while (!stack.empty()) {
            auto &[index, next] = stack.back();
            const auto &links = nodes[index].links;
            if (next == links.size()) {
                stack.pop_back();
                if (!path.empty()) {
                    path.pop_back();
                }
            } else {
                const auto target = static_cast<std::size_t>(links[next++].target);
                if (!visited[target]) {
                    path.push_back(view.layer(target).handle);
                    visit(target);
                }
            }
        }
        return found;
    }

    std::vector<std::pair<std::string, Value>> fields(const Uuid &identity, Detail detail,
                                                      const Selection &selection) {
        std::vector<std::pair<std::string, Value>> values;
        if (detail == Detail::ref) {
            return values;
        }
        auto &found = frames_.back();
        const auto concept_id = concept_of(identity);
        // Reading a concept's definitions reads the concept and definition
        // records as a whole: any change to them can change the projection.
        found.whole.insert(concept_id);
        std::vector<std::string> names;
        if (detail == Detail::full) {
            for (const auto &definition : handle_.all_property_definitions(concept_id)) {
                found.whole.insert(definition.definition);
                names.push_back(definition.name);
            }
            // Inherited definitions come from ancestor concepts; a definition
            // added to an ancestor changes this projection without touching
            // this concept. Concepts that references target do not matter.
            for (const auto &ancestor : lineage(concept_id)) {
                found.whole.insert(ancestor);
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
            if (const auto &value_found = value(identity, name)) {
                values.emplace_back(name, *value_found);
            }
        }
        return values;
    }

  private:
    // Carry a reused node's memo, and those of the nodes under it, forward,
    // so the next advance can reuse them too.
    void adopt(const Node &node) {
        const auto index = index_.at(&node);
        if (memo_[index]) {
            return;
        }
        memo_[index] = prior_->nodes[index];
        if (node.source) {
            adopt(*node.source);
        }
        for (const auto &part : node.parts) {
            adopt(*part);
        }
    }

    void number(const Node &node) {
        if (!index_.emplace(&node, index_.size()).second) {
            return;
        }
        if (node.source) {
            number(*node.source);
        }
        for (const auto &part : node.parts) {
            number(required(part));
        }
    }

    Identities compute(const Node &node) {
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
            frames_.back().scans.insert(concept_id);
            return node.condition ? collect(handle_.find_ids(concept_id, *node.condition))
                                  : collect(handle_.instance_ids(concept_id));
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

    template <class T> static const T &required(const std::shared_ptr<const T> &part) {
        if (!part) {
            throw ValueError(ValueFault::invalid_condition);
        }
        return *part;
    }

    static Identities collect(const std::vector<Uuid> &identities) {
        return Identities(identities.begin(), identities.end());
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
            frames_.back().inward.emplace(concept_id, hop.property);
            reached = collect(
                handle_.find_ids(concept_id, Conditions::leaf(hop.property,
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
            frames_.back().reads.emplace(identity, std::move(property));
        }
        const auto concept_id = concept_of(identity);
        auto key = std::pair{&predicate, concept_id};
        auto known = matches_.find(key);
        if (known == matches_.end()) {
            known = matches_
                        .emplace(key, collect(handle_.find_ids(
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
    const Tracked *prior_;
    ChangeTest<Traits> *test_;
    std::vector<Dependencies> frames_;
    std::map<const Node *, std::size_t> index_;
    std::vector<std::optional<NodeMemo>> memo_;
    std::size_t evaluated_ = 0;
    std::size_t reused_ = 0;
    std::map<std::string, Uuid> concepts_;
    std::map<Uuid, Uuid> concepts_of_;
    std::map<std::pair<Uuid, std::string>, std::optional<Value>> values_;
    std::map<std::pair<const Predicate *, Uuid>, Identities> matches_;
};

template <class Traits>
Advance run(const BasicHandle<Traits> &handle, const Selection &selection,
            const Parameters &parameters, const Tracked *prior, ChangeTest<Traits> *test) {
    Evaluation<Traits> evaluation(handle, &selection, parameters, prior, test);

    struct Reached {
        Detail detail = Detail::ref;
        std::vector<std::string> rules;
    };

    std::map<Uuid, Reached> reached;
    for (const auto &rule : selection.rules) {
        for (const auto &identity : evaluation.set(*rule.set)) {
            auto [entry, inserted] = reached.emplace(identity, Reached{rule.detail, {}});
            if (!inserted && rule.detail > entry->second.detail) {
                entry->second.detail = rule.detail;
            }
            entry->second.rules.push_back(rule.name);
        }
    }
    Advance moved{{handle.version(), handle.version(), {}, {}, {}},
                  {{handle.version(), {}, {}}, {}, {}, handle.view_identity()}};
    auto &tracked = moved.tracked;
    tracked.result.dependencies = evaluation.take_frame();
    for (auto &[identity, entry] : reached) {
        const auto level = entry.detail;
        const Record *previous = nullptr;
        const Dependencies *read = nullptr;
        if (prior && test) {
            const auto record = prior->result.records.find(identity);
            const auto projection = prior->projections.find(identity);
            if (record != prior->result.records.end() && record->second.detail == level &&
                projection != prior->projections.end()) {
                previous = &record->second;
                read = &projection->second;
            }
        }
        if (previous && !test->affects(*read)) {
            auto record = *previous;
            record.rules = std::move(entry.rules);
            tracked.result.records.emplace(identity, std::move(record));
            tracked.projections.emplace(identity, *read);
            tracked.result.dependencies.merge(*read);
            ++moved.projections_reused;
            continue;
        }
        Record record{evaluation.concept_of(identity), level,
                      evaluation.fields(identity, level, selection),
                      evaluation.changes(identity, level), std::move(entry.rules)};
        auto found = evaluation.take_frame();
        tracked.result.dependencies.merge(found);
        tracked.projections.emplace(identity, std::move(found));
        tracked.result.records.emplace(identity, std::move(record));
        ++moved.projections_evaluated;
    }
    moved.nodes_evaluated = evaluation.nodes_evaluated();
    moved.nodes_reused = evaluation.nodes_reused();
    tracked.nodes = evaluation.take_nodes();
    for (const auto &memo : tracked.nodes) {
        if (memo) {
            tracked.result.dependencies.merge(memo->dependencies);
        }
    }
    return moved;
}

inline Delta diff(const std::map<Uuid, Record> &before, const std::map<Uuid, Record> &after,
                  Version from, Version to) {
    Delta delta{std::move(from), std::move(to), {}, {}, {}};
    for (const auto &[identity, record] : after) {
        const auto old = before.find(identity);
        if (old == before.end()) {
            delta.added.emplace(identity, record);
        } else if (!(old->second == record)) {
            delta.updated.emplace(identity, record);
        }
    }
    for (const auto &[identity, record] : before) {
        if (!after.contains(identity)) {
            delta.removed.insert(identity);
        }
    }
    return delta;
}

} // namespace detail

// The identities one set expression selects in `handle`'s view.
template <class Traits>
Identities evaluate_set(const BasicHandle<Traits> &handle, const Node &node,
                        const Parameters &parameters = {}) {
    detail::Evaluation<Traits> evaluation(core::detail::ReadCapture::from(handle), nullptr,
                                          parameters);
    return evaluation.set(node);
}

// Evaluate every rule in one captured view of `handle`, keeping what each node
// and projection read. A record reached by several rules is delivered once, at
// the highest detail among them.
template <class Traits>
Tracked evaluate_tracked(const BasicHandle<Traits> &handle, const Selection &selection,
                         const Parameters &parameters = {}) {
    const auto view = core::detail::ReadCapture::from(handle);
    return detail::run<Traits>(view, selection, parameters, nullptr, nullptr).tracked;
}

template <class Traits>
Result evaluate(const BasicHandle<Traits> &handle, const Selection &selection,
                const Parameters &parameters = {}) {
    return evaluate_tracked(handle, selection, parameters).result;
}

// Move a tracked selection to `handle`'s current view. Nodes and projections
// whose read sets no change between the two versions meets are reused; the
// rest are evaluated again. When nothing is met at all, nothing is evaluated.
// The result equals a fresh evaluation at the new view.
template <class Traits>
Advance advance(const BasicHandle<Traits> &handle, const Selection &selection,
                const Parameters &parameters, const Tracked &previous) {
    const auto view = core::detail::ReadCapture::from(handle);
    const auto &from = previous.result.version;
    const auto to = view.version();
    auto changes = changes_between(view, from, to);
    const auto capture = view.view_identity();
    if (previous.capture && previous.capture->pending_revision != capture.pending_revision) {
        changes.complete = false;
    }
    detail::ChangeTest<Traits> test(view, changes);
    if (changes.complete && !test.affects(previous.result.dependencies)) {
        Advance moved{{from, to, {}, {}, {}}, previous};
        moved.tracked.result.version = to;
        moved.tracked.capture = capture;
        moved.nodes_reused = static_cast<std::size_t>(
            std::count_if(previous.nodes.begin(), previous.nodes.end(),
                          [](const auto &memo) { return memo.has_value(); }));
        moved.projections_reused = previous.projections.size();
        return moved;
    }
    auto moved = detail::run<Traits>(view, selection, parameters, &previous, &test);
    moved.affected = true;
    moved.delta = detail::diff(previous.result.records, moved.tracked.result.records, from, to);
    return moved;
}

} // namespace gyldan::core::graph
