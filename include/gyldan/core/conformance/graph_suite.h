// Graph selection operator conformance (gyldan/core/graph.h). Include only in
// provider tests; GoogleTest is not a production dependency.
//
// These pin each operator on a small chain, a -> b -> c -> d through `next`,
// with a Tag on b and c. They mirror gyldan-test-py/tests/test_graph_selection.py
// for the Core Py reference evaluator; the whole-lens cases live in Core Py's
// lens conformance (gyldan_core.conformance.lens_cases).
#pragma once
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <gtest/gtest.h>
#include "gyldan/core/builtins.h"
#include "gyldan/core/conformance/suite.h"
#include "gyldan/core/graph.h"

namespace gyldan::core::conformance {

struct Chain {
    Uuid node;
    Uuid tag;
    std::map<std::string, Uuid> ids;
    std::map<Uuid, std::string> names;
};

inline Uuid define(Handle &h, const Uuid &concept_id, const std::string &name,
                   std::string_view type, std::optional<Uuid> target = std::nullopt) {
    std::vector<InitialProperty> initial{
        {"property_type", Key::none(), Value::string(std::string(type))},
        {"required", Key::none(), Value::boolean(false)}};
    if (target) {
        initial.push_back({"target_concept", Key::none(), Value::reference(*target)});
    }
    const auto definition = h.create_instance(builtins::property_id, name, initial);
    h.set(concept_id, "properties", Key::text(name), Value::reference(definition));
    return definition;
}

inline Chain populate_chain(Handle &h) {
    Chain chain;
    h.start_transaction();
    chain.node = h.create_instance(builtins::concept_id, "Node");
    chain.tag = h.create_instance(builtins::concept_id, "Tag");
    define(h, chain.node, "label", "string");
    define(h, chain.node, "next", "concept_instance", chain.node);
    define(h, chain.tag, "on", "concept_instance", chain.node);
    for (const char *name : {"a", "b", "c", "d"}) {
        const auto id = h.create_instance(chain.node, "");
        h.set(id, "label", Key::none(), Value::string(name));
        chain.ids[name] = id;
        chain.names[id] = name;
    }
    const std::pair<const char *, const char *> links[] = {{"a", "b"}, {"b", "c"}, {"c", "d"}};
    for (const auto &[first, second] : links) {
        h.set(chain.ids[first], "next", Key::none(), Value::reference(chain.ids[second]));
    }
    for (const char *name : {"b", "c"}) {
        const auto tagged = h.create_instance(chain.tag, "");
        h.set(tagged, "on", Key::none(), Value::reference(chain.ids[name]));
    }
    (void)h.commit();
    return chain;
}

namespace graph_cases {
namespace g = graph;

inline g::NodePtr ids(std::initializer_list<Uuid> items) {
    auto node = std::make_shared<g::Node>();
    node->kind = g::NodeKind::ids;
    for (const auto &id : items) {
        node->items.push_back({id, {}});
    }
    return node;
}

inline g::NodePtr param(std::string name) {
    auto node = std::make_shared<g::Node>();
    node->kind = g::NodeKind::ids;
    node->items.push_back({std::nullopt, std::move(name)});
    return node;
}

inline g::NodePtr scan(std::string concept_name) {
    auto node = std::make_shared<g::Node>();
    node->kind = g::NodeKind::scan;
    node->concept_name = std::move(concept_name);
    return node;
}

inline g::NodePtr follow(g::NodePtr source, g::Path steps, std::size_t min_repeat = 1,
                         std::optional<std::size_t> max_repeat = 1, bool include_source = false,
                         std::optional<std::size_t> fanout = std::nullopt) {
    auto node = std::make_shared<g::Node>();
    node->kind = g::NodeKind::follow;
    node->source = std::move(source);
    node->steps = std::move(steps);
    node->min_repeat = min_repeat;
    node->max_repeat = max_repeat;
    node->include_source = include_source;
    node->fanout = fanout;
    return node;
}

inline g::NodePtr combine(g::NodeKind kind, std::vector<g::NodePtr> parts) {
    auto node = std::make_shared<g::Node>();
    node->kind = kind;
    node->parts = std::move(parts);
    return node;
}

inline g::NodePtr where(g::NodePtr source, g::PredicatePtr predicate) {
    auto node = std::make_shared<g::Node>();
    node->kind = g::NodeKind::where;
    node->source = std::move(source);
    node->predicate = std::move(predicate);
    return node;
}

inline g::PredicatePtr exists(g::Path steps, bool negate = false) {
    auto predicate = std::make_shared<g::Predicate>();
    predicate->kind = g::PredicateKind::exists;
    predicate->left = std::move(steps);
    predicate->negate = negate;
    return predicate;
}

inline g::PredicatePtr compare(g::Path left, g::Path right, bool equal) {
    auto predicate = std::make_shared<g::Predicate>();
    predicate->kind = g::PredicateKind::compare;
    predicate->left = std::move(left);
    predicate->right = std::move(right);
    predicate->equal = equal;
    return predicate;
}

inline g::PredicatePtr label_is(const char *label) {
    auto predicate = std::make_shared<g::Predicate>();
    predicate->kind = g::PredicateKind::condition;
    predicate->condition = Conditions::leaf("label", Conditions::equals(Value::string(label)));
    return predicate;
}

inline g::Step next() {
    return {"next", g::Direction::out, {}, nullptr};
}

inline g::Step previous() {
    return {"next", g::Direction::in, "Node", nullptr};
}

inline std::set<std::string> labels(const Chain &chain, const g::Identities &found) {
    std::set<std::string> result;
    for (const auto &id : found) {
        result.insert(chain.names.at(id));
    }
    return result;
}

using Labels = std::set<std::string>;
} // namespace graph_cases

template <ConformanceWorld World> class GraphConformance : public ::testing::Test {
  protected:
    World world;
};

TYPED_TEST_SUITE_P(GraphConformance);

TYPED_TEST_P(GraphConformance, FollowRepeatsBetweenBounds) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    const auto a = ids({chain.ids.at("a")});
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *follow(a, {next()}))), (Labels{"b"}));
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *follow(a, {next()}, 1, 2))), (Labels{"b", "c"}));
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *follow(a, {next()}, 2, 3))), (Labels{"c", "d"}));
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *follow(a, {next()}, 1, std::nullopt, true))),
              (Labels{"a", "b", "c", "d"}));
}

TYPED_TEST_P(GraphConformance, InwardStepsAndFanoutInIdentityOrder) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    const auto d = ids({chain.ids.at("d")});
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *follow(d, {previous()}, 1, std::nullopt))),
              (Labels{"a", "b", "c"}));
    std::set<Uuid> upstream{chain.ids.at("a"), chain.ids.at("b"), chain.ids.at("c")};
    upstream.erase(std::prev(upstream.end()));
    EXPECT_EQ(g::evaluate_set(h, *follow(d, {previous()}, 1, std::nullopt, false, 2)), upstream);
}

TYPED_TEST_P(GraphConformance, SetAlgebraAndParameters) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    const auto every = scan("Node");
    const auto start = param("start");
    const auto after = follow(start, {next()}, 1, std::nullopt);
    const g::Parameters parameters{{"start", {chain.ids.at("b")}}};
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *combine(g::NodeKind::set_except, {every, after}),
                                            parameters)),
              (Labels{"a", "b"}));
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *combine(g::NodeKind::set_intersect, {every, after}),
                                            parameters)),
              (Labels{"c", "d"}));
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *combine(g::NodeKind::set_union, {start, after}),
                                            parameters)),
              (Labels{"b", "c", "d"}));
    EXPECT_THROW((void)g::evaluate_set(h, *start), KeyError);
}

TYPED_TEST_P(GraphConformance, Predicates) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    const auto every = scan("Node");
    const g::Step tag_on{"on", g::Direction::in, "Tag", nullptr};
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *where(every, exists({tag_on})))),
              (Labels{"b", "c"}));
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *where(every, exists({tag_on}, true)))),
              (Labels{"a", "d"}));
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *where(every, label_is("c")))), (Labels{"c"}));
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *where(every, compare({next(), next()},
                                                                     {next(), next()}, true)))),
              (Labels{"a", "b", "c", "d"}));
    EXPECT_TRUE(
        g::evaluate_set(h, *where(every, compare({next(), next()}, {next(), next()}, false)))
            .empty());
}

TYPED_TEST_P(GraphConformance, StepFiltersReachedRecords) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    const g::Step to_c{"next", g::Direction::out, {}, label_is("c")};
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *follow(scan("Node"), {to_c}))), (Labels{"c"}));
}

TYPED_TEST_P(GraphConformance, DetailMergesToHighestAndProjects) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    g::Selection selection;
    selection.rules = {{"all", scan("Node"), g::Detail::ref},
                       {"b", ids({chain.ids.at("b")}), g::Detail::summary},
                       {"c", ids({chain.ids.at("c")}), g::Detail::full}};
    selection.summaries["Node"] = {"label"};
    const auto result = g::evaluate(h, selection);
    EXPECT_EQ(result.version, h.version());
    std::map<std::string, g::Detail> levels;
    for (const auto &[id, record] : result.records) {
        levels[chain.names.at(id)] = record.detail;
        EXPECT_EQ(record.concept_id, chain.node);
    }
    EXPECT_EQ(levels, (std::map<std::string, g::Detail>{{"a", g::Detail::ref},
                                                        {"b", g::Detail::summary},
                                                        {"c", g::Detail::full},
                                                        {"d", g::Detail::ref}}));
    EXPECT_TRUE(result.records.at(chain.ids.at("a")).values.empty());
    const auto &b = result.records.at(chain.ids.at("b")).values;
    ASSERT_EQ(b.size(), 1U);
    EXPECT_EQ(b.front().first, "label");
    EXPECT_EQ(b.front().second, Value::string("b"));
    const auto &c = result.records.at(chain.ids.at("c")).values;
    ASSERT_EQ(c.size(), 2U);
    EXPECT_EQ(c[0].first, "label");
    EXPECT_EQ(c[1].first, "next");
    EXPECT_EQ(c[1].second, Value::reference(chain.ids.at("d")));
}

TYPED_TEST_P(GraphConformance, ReadSetCoversWhatTheEvaluationRead) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    g::Selection selection;
    selection.rules = {
        {"after_a", follow(ids({chain.ids.at("a")}), {next()}, 1, std::nullopt),
         g::Detail::summary},
        {"tagged", follow(scan("Tag"), {{"on", g::Direction::out, {}, nullptr}}), g::Detail::full}};
    selection.summaries["Node"] = {"label"};
    const auto result = g::evaluate(h, selection);
    const auto &found = result.dependencies;
    EXPECT_TRUE(found.reads.contains({chain.ids.at("a"), "next"}));
    EXPECT_TRUE(found.reads.contains({chain.ids.at("d"), "next"}));
    EXPECT_TRUE(found.reads.contains({chain.ids.at("d"), "label"}));
    EXPECT_TRUE(found.scans.contains(chain.tag));
    EXPECT_TRUE(found.whole.contains(chain.node));
    // A delivered record carries its latest change, so it is read as a whole;
    // a `ref` delivery is not.
    EXPECT_TRUE(found.whole.contains(chain.ids.at("b")));
    EXPECT_TRUE(found.whole.contains(chain.ids.at("c")));
    EXPECT_TRUE(found.inward.empty());
    const auto inward = g::evaluate(
        h,
        g::Selection{{{"up", follow(ids({chain.ids.at("b")}), {previous()}), g::Detail::ref}}, {}});
    EXPECT_EQ(inward.dependencies.inward,
              (std::set<std::pair<Uuid, std::string>>{{chain.node, "next"}}));
    EXPECT_TRUE(inward.dependencies.whole.empty());
}

TYPED_TEST_P(GraphConformance, RecordsCarryTheirLatestChangeAndRules) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    const auto populated = h.version().layers().front();
    const auto layer = populated.handle;
    const auto &a = chain.ids.at("a");
    const auto &b = chain.ids.at("b");
    const auto &c = chain.ids.at("c");
    const auto &d = chain.ids.at("d");
    h.start_transaction();
    h.set(c, "label", Key::none(), Value::string("C"));
    const auto retitled = h.commit();
    g::Selection selection;
    selection.rules = {{"all", scan("Node"), g::Detail::ref},
                       {"bcd", ids({b, c, d}), g::Detail::summary},
                       {"after_c", follow(ids({c}), {next()}), g::Detail::summary}};
    selection.summaries["Node"] = {"label"};
    using Rules = std::vector<std::string>;
    using Changes = std::vector<LayerChange>;
    auto tracked = g::evaluate_tracked(h, selection);
    const auto &records = tracked.result.records;
    EXPECT_TRUE(records.at(a).changes.empty());
    EXPECT_EQ(records.at(a).rules, (Rules{"all"}));
    EXPECT_EQ(records.at(b).rules, (Rules{"all", "bcd"}));
    EXPECT_EQ(records.at(b).changes, (Changes{populated}));
    EXPECT_EQ(records.at(c).changes, (Changes{{layer, retitled}}));
    EXPECT_EQ(records.at(d).rules, (Rules{"all", "bcd", "after_c"}));

    // A write to a field the summary leaves out still moves the latest change.
    h.start_transaction();
    h.set(b, "next", Key::none(), Value::reference(d));
    const auto relinked = h.commit();
    auto moved = g::advance(h, selection, {}, tracked);
    EXPECT_TRUE(moved.affected);
    ASSERT_EQ(moved.delta.updated.size(), 1U);
    EXPECT_EQ(moved.delta.updated.at(b).values, records.at(b).values);
    EXPECT_EQ(moved.delta.updated.at(b).changes, (Changes{{layer, relinked}}));
    EXPECT_EQ(moved.tracked.result.records, g::evaluate(h, selection).records);
    tracked = moved.tracked;

    // d leaves one rule and keeps its detail through another: it is updated,
    // and its projection is reused with the new rule list.
    h.start_transaction();
    h.remove(c, "next");
    (void)h.commit();
    moved = g::advance(h, selection, {}, tracked);
    EXPECT_TRUE(moved.delta.removed.empty());
    ASSERT_TRUE(moved.delta.updated.contains(d));
    EXPECT_EQ(moved.delta.updated.at(d).rules, (Rules{"all", "bcd"}));
    EXPECT_EQ(moved.delta.updated.at(d).changes, records.at(d).changes);
    EXPECT_EQ(moved.tracked.result.records, g::evaluate(h, selection).records);
}

TYPED_TEST_P(GraphConformance, EachVersionStaysQueryable) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    const auto before = h.version();
    const auto query = follow(ids({chain.ids.at("a")}), {next()}, 1, std::nullopt);
    h.start_transaction();
    h.set(chain.ids.at("b"), "next", Key::none(), Value::reference(chain.ids.at("d")));
    (void)h.commit();
    EXPECT_EQ(labels(chain, g::evaluate_set(h, *query)), (Labels{"b", "d"}));
    EXPECT_EQ(labels(chain, g::evaluate_set(h.at(before), *query)), (Labels{"b", "c", "d"}));
    EXPECT_EQ(g::evaluate(h.at(before), g::Selection{{{"q", query, g::Detail::ref}}, {}}).version,
              before);
}

TYPED_TEST_P(GraphConformance, AdvanceReusesUntouchedNodesAndProjections) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    g::Selection selection;
    selection.rules = {{"after_b", follow(ids({chain.ids.at("b")}), {next()}, 1, std::nullopt),
                        g::Detail::summary}};
    selection.summaries["Node"] = {"label"};
    auto tracked = g::evaluate_tracked(h, selection);
    const auto check = [&](const g::Advance &moved) {
        const auto fresh = g::evaluate_tracked(h, selection);
        EXPECT_EQ(moved.tracked.result.version, h.version());
        EXPECT_EQ(moved.tracked.result.records, fresh.result.records);
        EXPECT_EQ(moved.tracked.result.dependencies, fresh.result.dependencies);
        tracked = moved.tracked;
    };
    const auto commit = [&](const char *name, const char *property, std::optional<Value> value) {
        h.start_transaction();
        if (value) {
            h.set(chain.ids.at(name), property, Key::none(), *value);
        } else {
            h.remove(chain.ids.at(name), property);
        }
        (void)h.commit();
    };

    // a is outside the selection: nothing it holds was read.
    commit("a", "label", Value::string("A"));
    auto moved = g::advance(h, selection, {}, tracked);
    EXPECT_FALSE(moved.affected);
    EXPECT_TRUE(moved.delta.empty());
    EXPECT_EQ(moved.nodes_evaluated, 0U);
    check(moved);

    // d's label is projected, not walked: the walk is reused.
    commit("d", "label", Value::string("D"));
    moved = g::advance(h, selection, {}, tracked);
    EXPECT_TRUE(moved.affected);
    EXPECT_EQ(labels(chain, {moved.delta.updated.begin()->first}), (Labels{"d"}));
    EXPECT_EQ(moved.delta.updated.size(), 1U);
    EXPECT_EQ(moved.nodes_evaluated, 0U);
    EXPECT_EQ(moved.nodes_reused, 1U); // the walk; the identities under it come with it
    EXPECT_EQ(moved.projections_evaluated, 1U);
    EXPECT_EQ(moved.projections_reused, 1U);
    check(moved);

    // c's next is walked: the walk is evaluated again and d leaves.
    commit("c", "next", std::nullopt);
    moved = g::advance(h, selection, {}, tracked);
    EXPECT_TRUE(moved.affected);
    EXPECT_EQ(labels(chain, moved.delta.removed), (Labels{"d"}));
    EXPECT_TRUE(moved.delta.added.empty());
    EXPECT_EQ(moved.nodes_evaluated, 1U);
    EXPECT_EQ(moved.nodes_reused, 1U);
    check(moved);
}

TYPED_TEST_P(GraphConformance, AdvanceSeesARecordCreatedWithNoValues) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    g::Selection selection;
    selection.rules = {{"tags", scan("Tag"), g::Detail::ref}};
    const auto tracked = g::evaluate_tracked(h, selection);
    h.start_transaction();
    const auto bare = h.create_instance(chain.tag, "");
    (void)h.commit();
    const auto moved = g::advance(h, selection, {}, tracked);
    EXPECT_TRUE(moved.affected);
    ASSERT_EQ(moved.delta.added.size(), 1U);
    EXPECT_EQ(moved.delta.added.begin()->first, bare);
    EXPECT_EQ(moved.tracked.result.records, g::evaluate(h, selection).records);
}

TYPED_TEST_P(GraphConformance, AdvanceToAnOlderViewEvaluatesAgain) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    const auto before = h.version();
    g::Selection selection;
    selection.rules = {
        {"after_a", follow(ids({chain.ids.at("a")}), {next()}, 1, std::nullopt), g::Detail::ref}};
    h.start_transaction();
    h.remove(chain.ids.at("b"), "next");
    (void)h.commit();
    const auto tracked = g::evaluate_tracked(h, selection);
    const auto moved = g::advance(h.at(before), selection, {}, tracked);
    EXPECT_TRUE(moved.affected);
    g::Identities added;
    for (const auto &[id, record] : moved.delta.added) {
        added.insert(id);
    }
    EXPECT_EQ(labels(chain, added), (Labels{"c", "d"}));
    EXPECT_EQ(moved.tracked.result.records, g::evaluate(h.at(before), selection).records);
}

// The evaluator reads instance_ids and find_ids, not the cursors. They must
// return what the cursors return, in order, including instances of derived
// concepts and a transaction's pending creations, and refuse what find refuses.
TYPED_TEST_P(GraphConformance, IdentityQueriesMatchTheCursors) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    h.start_transaction();
    const auto special = h.create_instance(builtins::concept_id, "SpecialNode");
    h.set(special, "extends", Key::text(chain.node.text()), Value::reference(chain.node));
    const auto e = h.create_instance(special, "");
    h.set(e, "label", Key::none(), Value::string("b"));
    (void)h.commit();

    const auto cursor_ids = [](InstanceCursor cursor) {
        std::vector<Uuid> found;
        while (const auto row = cursor.next()) {
            found.push_back(row->instance_uuid());
        }
        return found;
    };
    const auto label_b = Conditions::leaf("label", Conditions::equals(Value::string("b")));
    const auto check = [&] {
        EXPECT_EQ(h.instance_ids(chain.node), cursor_ids(h.instances_of(chain.node)));
        EXPECT_EQ(h.instance_ids(chain.tag), cursor_ids(h.instances_of(chain.tag)));
        EXPECT_EQ(h.find_ids(chain.node, label_b), cursor_ids(h.find(chain.node, label_b)));
    };
    check();
    EXPECT_EQ(h.find_ids(chain.node, label_b), (std::vector<Uuid>{chain.ids.at("b"), e}));
    EXPECT_EQ(h.instance_ids(chain.node).size(), 5U);

    h.start_transaction();
    const auto pending = h.create_instance(chain.node, "");
    h.set(pending, "label", Key::none(), Value::string("b"));
    check();
    EXPECT_EQ(h.find_ids(chain.node, label_b).size(), 3U);
    h.rollback();

    const auto undeclared = Conditions::leaf("missing", Conditions::equals(Value::string("x")));
    EXPECT_ANY_THROW((void)h.find(chain.node, undeclared));
    EXPECT_ANY_THROW((void)h.find_ids(chain.node, undeclared));
}

// A provider may remember derived concepts between listings. A listing must
// still follow each schema change: concepts created or removed by a pending
// transaction, a rollback, and a commit. A captured read keeps listing the
// view it captured while its source moves on.
TYPED_TEST_P(GraphConformance, ListingsFollowSchemaChanges) {
    using namespace graph_cases;
    auto storage = this->world.create();
    auto h = storage->get_handle("main");
    const auto chain = populate_chain(h);
    const auto label_b = Conditions::leaf("label", Conditions::equals(Value::string("b")));
    const auto derive = [&](Uuid parent, std::string_view name) {
        const auto concept_id = h.create_instance(builtins::concept_id, std::string(name));
        h.set(concept_id, "extends", Key::text(parent.text()), Value::reference(parent));
        return concept_id;
    };
    const auto labelled_b = [&](Uuid concept_id) {
        const auto instance = h.create_instance(concept_id, "");
        h.set(instance, "label", Key::none(), Value::string("b"));
        return instance;
    };
    const auto before = h.instance_ids(chain.node);
    const auto found_before = h.find_ids(chain.node, label_b);
    ASSERT_EQ(before.size(), 4U);
    const auto captured = ::gyldan::core::detail::ReadCapture::from(h);

    h.start_transaction();
    const auto special = derive(chain.node, "SpecialNode");
    const auto special_b = labelled_b(special);
    EXPECT_EQ(h.instance_ids(chain.node).size(), 5U);
    EXPECT_EQ(captured.instance_ids(chain.node), before);
    EXPECT_EQ(h.instance_ids(chain.node).size(), 5U);
    const auto deeper = derive(special, "DeeperNode");
    const auto deeper_b = labelled_b(deeper);
    auto with_both = found_before;
    with_both.push_back(special_b);
    with_both.push_back(deeper_b);
    EXPECT_EQ(h.find_ids(chain.node, label_b), with_both);
    EXPECT_EQ(h.instance_ids(special), (std::vector<Uuid>{special_b, deeper_b}));
    h.rollback();
    EXPECT_EQ(h.instance_ids(chain.node), before);
    EXPECT_EQ(h.find_ids(chain.node, label_b), found_before);

    h.start_transaction();
    const auto kept = labelled_b(derive(chain.node, "KeptNode"));
    (void)h.commit();
    auto with_kept = found_before;
    with_kept.push_back(kept);
    EXPECT_EQ(h.find_ids(chain.node, label_b), with_kept);
    EXPECT_EQ(captured.find_ids(chain.node, label_b), found_before);
    EXPECT_EQ(h.instance_ids(chain.node).size(), 5U);
}

REGISTER_TYPED_TEST_SUITE_P(GraphConformance, FollowRepeatsBetweenBounds,
                            InwardStepsAndFanoutInIdentityOrder, SetAlgebraAndParameters,
                            Predicates, StepFiltersReachedRecords, DetailMergesToHighestAndProjects,
                            ReadSetCoversWhatTheEvaluationRead,
                            RecordsCarryTheirLatestChangeAndRules, EachVersionStaysQueryable,
                            AdvanceReusesUntouchedNodesAndProjections,
                            AdvanceSeesARecordCreatedWithNoValues,
                            AdvanceToAnOlderViewEvaluatesAgain, IdentityQueriesMatchTheCursors,
                            ListingsFollowSchemaChanges);
GTEST_ALLOW_UNINSTANTIATED_PARAMETERIZED_TEST(GraphConformance);
} // namespace gyldan::core::conformance
