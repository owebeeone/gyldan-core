// An immutable, canonical DAG. Generated records borrow byte strings from State::bytes.
#pragma once
#include <cpp/api.hpp>
#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <tuple>
#include <utility>
#include <vector>
#include "gyldan/base/bytes.h"
#include "gyldan/core/numbers.h"
#include "gyldan/core/types.h"

namespace gyldan::core {
using base::Uuid;

struct LayerChange {
    Uuid handle;
    ChangeNumber change;
    friend bool operator==(const LayerChange &, const LayerChange &) noexcept = default;
};

struct Branch {
    std::vector<Uuid> path;
    LayerChange layer;
    std::optional<HandleMode> mode;
};

class AmbiguousBranch : public KeyError {
  public:
    explicit AmbiguousBranch(std::vector<Branch> candidates)
        : KeyError(KeyFault::ambiguous_branch), candidates_(std::move(candidates)) {}

    const auto &candidates() const & noexcept {
        return candidates_;
    }

    std::vector<Branch> candidates() const && { return candidates_; }

  private:
    std::vector<Branch> candidates_;
};

class Version {
    struct State {
        base::Bytes bytes;
        taut::CaptureGraph graph;
        std::vector<LayerChange> coordinates;
        std::vector<LayerChange> precedence;
    };

    static void invalid() {
        throw ValueError(ValueFault::invalid_version);
    }

    template <class T> static base::Bytes encode(const T &message) {
        taut::Buf buffer;
        message.to_cbor(buffer);
        return buffer.encoded_bytes();
    }

    // A first-encounter DFS has two uses: precedence on entry and canonical
    // node order on exit. An explicit stack also supports deep handle chains.
    template <class Enter, class Leave>
    static void walk(const taut::CaptureGraph &graph, size_t root, Enter enter, Leave leave) {
        std::vector<bool> visited(graph.nodes.size());
        std::vector<std::pair<size_t, size_t>> stack;
        auto visit = [&](size_t i) {
            visited[i] = true;
            stack.emplace_back(i, 0);
            enter(i);
        };
        visit(root);
        while (!stack.empty()) {
            auto &[index, next] = stack.back();
            const auto &links = graph.nodes[index].links;
            if (next == links.size()) {
                leave(index);
                stack.pop_back();
            } else {
                const auto target = static_cast<size_t>(links[next++].target);
                if (!visited[target]) {
                    visit(target);
                }
            }
        }
    }

    static std::shared_ptr<const State> decode(base::Bytes bytes) {
        auto state = std::make_shared<State>();
        state->bytes = std::move(bytes);
        const auto raw = std::string_view(reinterpret_cast<const char *>(state->bytes.data()),
                                          state->bytes.size());
        auto decoded = taut::CaptureGraph::try_decode(raw);
        if (!decoded || decoded.value.nodes.empty() || encode(decoded.value) != state->bytes) {
            invalid();
        }
        state->graph = std::move(decoded.value);
        const auto &graph = state->graph;
        // Avoid GCC 14's stringop-overread diagnostic in vector's synthesized <=>.
        const auto bytes_less = [](base::ByteView a, base::ByteView b) {
            return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(),
                                                [](auto x, auto y) { return x < y; });
        };
        std::set<base::Bytes, decltype(bytes_less)> unique(bytes_less);
        for (const auto &node : graph.nodes) {
            if (node.handle.size() != 16 || node.change.is_negative() ||
                node.change.argument().size() > 8 || !unique.insert(encode(node)).second) {
                invalid();
            }
            Uuid::Bytes id{};
            std::ranges::copy(node.handle, id.begin());
            std::uint64_t change{};
            for (auto byte : node.change.argument()) {
                change = (change << 8U) | byte;
            }
            std::set<Uuid> parents;
            for (const auto &link : node.links) {
                if ((link.mode != 0 && link.mode != 1) || link.target < 0 ||
                    static_cast<size_t>(link.target) >= state->coordinates.size() ||
                    !parents.insert(state->coordinates[static_cast<size_t>(link.target)].handle)
                         .second) {
                    invalid();
                }
            }
            state->coordinates.push_back(
                {Uuid::from_bytes(id), ChangeNumberCodec::from_external(change)});
        }
        size_t completed = 0;
        walk(
            graph, graph.nodes.size() - 1,
            [&](size_t i) { state->precedence.push_back(state->coordinates[i]); },
            [&](size_t i) {
                if (i != completed++) {
                    invalid();
                }
            });
        if (completed != graph.nodes.size()) {
            invalid();
        }
        return state;
    }

    explicit Version(std::shared_ptr<const State> state) : state_(std::move(state)) {}

    std::shared_ptr<const State> state_;

    static constexpr std::string_view alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

  public:
    explicit Version(const taut::CaptureGraph &graph) : Version(decode(encode(graph))) {}

    static Version from_bytes(base::ByteView bytes) {
        return Version(decode({bytes.begin(), bytes.end()}));
    }

    // Graph records borrow State::bytes, so the Version must outlive them.
    const taut::CaptureGraph &graph() const & noexcept {
        return state_->graph;
    }

    const taut::CaptureGraph &graph() const && = delete;

    const base::Bytes &bytes() const & noexcept {
        return state_->bytes;
    }

    base::Bytes bytes() const && { return state_->bytes; }

    const std::vector<LayerChange> &layers() const & noexcept {
        return state_->precedence;
    }

    std::vector<LayerChange> layers() const && { return state_->precedence; }

    LayerChange layer(size_t index) const {
        return state_->coordinates.at(index);
    }

    static Version compose(LayerChange root,
                           const std::vector<std::pair<HandleMode, Version>> &parents = {});

    Version subview(size_t index) const {
        if (index >= graph().nodes.size()) {
            throw KeyError(KeyFault::unknown_branch);
        }
        if (index + 1 == graph().nodes.size()) {
            return *this;
        }
        taut::CaptureGraph projection;
        std::vector<size_t> targets(graph().nodes.size());
        walk(
            graph(), index, [](size_t) {},
            [&](size_t i) {
                auto node = graph().nodes[i];
                for (auto &link : node.links) {
                    link.target = static_cast<long long>(targets[static_cast<size_t>(link.target)]);
                }
                targets[i] = projection.nodes.size();
                projection.nodes.push_back(std::move(node));
            });
        return Version(projection);
    }

    Version ancestor(const std::vector<Uuid> &path) const {
        size_t index = graph().nodes.size() - 1;
        for (const auto &id : path) {
            const auto &links = graph().nodes[index].links;
            auto found = std::ranges::find_if(links, [&](auto link) {
                return layer(static_cast<size_t>(link.target)).handle == id;
            });
            if (found == links.end()) {
                throw KeyError(KeyFault::unknown_branch);
            }
            index = static_cast<size_t>(found->target);
        }
        return subview(index);
    }

  private:
    std::vector<Branch> paths_to(std::optional<Uuid> selected) const {
        std::vector<Branch> result;
        // Explicit listing is path-sized. For an ambiguity diagnostic, skip
        // whole subgraphs that cannot supply a matching candidate.
        std::vector<bool> reaches;
        if (selected) {
            reaches.reserve(graph().nodes.size());
            for (std::size_t i = 0; i < graph().nodes.size(); ++i) {
                reaches.push_back(layer(i).handle == *selected ||
                                  std::ranges::any_of(graph().nodes[i].links, [&](auto edge) {
                                      return static_cast<bool>(
                                          reaches[static_cast<std::size_t>(edge.target)]);
                                  }));
            }
        }

        struct Visit {
            size_t index;
            size_t next;
        };

        std::vector<Uuid> path;
        size_t root = graph().nodes.size() - 1;
        if (!selected || layer(root).handle == *selected) {
            result.push_back({{}, layer(root), std::nullopt});
        }
        std::vector<Visit> stack{{root, 0}};
        while (!stack.empty()) {
            auto &[index, next] = stack.back();
            const auto &links = graph().nodes[index].links;
            if (next == links.size()) {
                stack.pop_back();
                if (!path.empty()) {
                    path.pop_back();
                }
                continue;
            }
            const auto link = links[next++];
            const auto target = static_cast<size_t>(link.target);
            if (selected && !reaches[target]) {
                continue;
            }
            const auto coordinate = layer(target);
            path.push_back(coordinate.handle);
            if (!selected || coordinate.handle == *selected) {
                result.push_back({path, coordinate, static_cast<HandleMode>(link.mode)});
            }
            stack.push_back({target, 0});
        }
        return result;
    }

  public:
    std::vector<Branch> branches() const {
        return paths_to(std::nullopt);
    }

    Version ancestor(const Uuid &id) const {
        std::optional<size_t> found;
        for (size_t i = 0; i < graph().nodes.size(); ++i) {
            if (layer(i).handle != id) {
                continue;
            }
            if (found) {
                throw AmbiguousBranch(paths_to(id));
            }
            found = i;
        }
        if (!found) {
            throw KeyError(KeyFault::unknown_branch);
        }
        return subview(*found);
    }

    std::string to_text() const {
        std::string text;
        unsigned buffer = 0, bits = 0;
        for (auto byte : bytes()) {
            buffer = (buffer << 8U) | byte;
            bits += 8;
            while (bits >= 6) {
                bits -= 6;
                text.push_back(alphabet[(buffer >> bits) & 63U]);
            }
        }
        if (bits) {
            text.push_back(alphabet[(buffer << (6U - bits)) & 63U]);
        }
        return text;
    }

    static Version from_text(std::string_view text) {
        base::Bytes result;
        unsigned buffer = 0, bits = 0;
        for (char c : text) {
            const auto digit = alphabet.find(c);
            if (digit == alphabet.npos) {
                invalid();
            }
            buffer = (buffer << 6U) | static_cast<unsigned>(digit);
            bits += 6;
            if (bits >= 8) {
                bits -= 8;
                result.push_back(static_cast<std::uint8_t>(buffer >> bits));
            }
        }
        if (bits >= 6 || (buffer & ((1U << bits) - 1U))) {
            invalid();
        }
        return from_bytes(result);
    }

    friend bool operator==(const Version &a, const Version &b) noexcept {
        return a.bytes() == b.bytes();
    }
};

// Build a capture incrementally. Each call receives already-interned parents,
// so a repeated diamond needs one addition per distinct live subview.
class VersionBuilder {
  public:
    using Edge = std::pair<HandleMode, std::size_t>;

    std::size_t node(LayerChange coordinate, const std::vector<Edge> &parents = {}) {
        std::set<Uuid> handles;
        for (const auto &[mode, target] : parents) {
            if (target >= nodes_.size() || (mode != HandleMode::overlay && mode != HandleMode::cow)
                || !handles.insert(nodes_[target].first.handle).second) {
                throw ValueError(ValueFault::invalid_version);
            }
        }
        auto [found, added] = index_.emplace(
            Key{coordinate.handle, coordinate.change, parents}, nodes_.size());
        if (added) {
            try {
                nodes_.emplace_back(coordinate, parents);
            } catch (...) {
                index_.erase(found);
                throw;
            }
        }
        return found->second;
    }

    std::size_t import_version(const Version &version) {
        std::vector<std::size_t> targets;
        targets.reserve(version.graph().nodes.size());
        for (const auto &source : version.graph().nodes) {
            std::vector<Edge> parents;
            for (const auto &link : source.links) {
                parents.emplace_back(static_cast<HandleMode>(link.mode),
                                     targets[static_cast<std::size_t>(link.target)]);
            }
            targets.push_back(node(version.layer(targets.size()), parents));
        }
        return targets.back();
    }

    Version finish(std::size_t root) const {
        if (root >= nodes_.size()) {
            throw ValueError(ValueFault::invalid_version);
        }
        // Interner insertion order can differ from the selected root's
        // link-order DFS. Emit only its reachable subviews in canonical order.
        taut::CaptureGraph graph;
        std::vector<std::optional<std::size_t>> completed(nodes_.size());
        std::vector<std::pair<std::size_t, std::size_t>> stack{{root, 0}};
        while (!stack.empty()) {
            auto &[i, next] = stack.back();
            const auto &parents = nodes_[i].second;
            if (next < parents.size()) {
                const auto target = parents[next++].second;
                if (!completed[target]) {
                    stack.emplace_back(target, 0);
                }
                continue;
            }
            std::vector<taut::CaptureLink> links;
            for (const auto &[mode, target] : parents) {
                links.push_back({static_cast<long long>(mode),
                                 static_cast<long long>(*completed[target])});
            }
            const auto &[handle, change] = nodes_[i].first;
            auto number = ChangeNumberCodec::to_external(change);
            base::Bytes magnitude;
            while (number != 0) {
                magnitude.push_back(static_cast<std::uint8_t>(number));
                number >>= 8U;
            }
            std::ranges::reverse(magnitude);
            completed[i] = graph.nodes.size();
            graph.nodes.push_back({
                std::string_view(reinterpret_cast<const char *>(handle.bytes().data()), 16),
                taut::BigIntValue::from_magnitude(false, std::move(magnitude)), std::move(links)});
            stack.pop_back();
        }
        return Version(graph);
    }

  private:
    using Key = std::tuple<Uuid, ChangeNumber, std::vector<Edge>>;
    std::map<Key, std::size_t> index_;
    std::vector<std::pair<LayerChange, std::vector<Edge>>> nodes_;
};

inline Version Version::compose(LayerChange root, const std::vector<std::pair<HandleMode, Version>> &parents) {
    VersionBuilder builder;
    std::vector<VersionBuilder::Edge> links;
    for (const auto &[mode, capture] : parents) {
        links.emplace_back(mode, builder.import_version(capture));
    }
    return builder.finish(builder.node(root, links));
}

struct ParentLink {
    Uuid parent;
    HandleMode mode;
    Version capture;
    friend bool operator==(const ParentLink &, const ParentLink &) = default;
};
} // namespace gyldan::core

template <> struct std::hash<gyldan::core::Version> {
    size_t operator()(const gyldan::core::Version &version) const noexcept {
        const auto &bytes = version.bytes();
        return std::hash<std::string_view>{}(
            {reinterpret_cast<const char *>(bytes.data()), bytes.size()});
    }
};
