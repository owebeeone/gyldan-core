#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <gyldan/core/definition.h>
#include <gyldan/core/identities.h>

namespace gyldan::core {
struct PlacementToken {
    std::uint64_t rank;
    Uuid origin;
    friend auto operator<=>(const PlacementToken &, const PlacementToken &) = default;
};

using PlacementRecipe = std::array<std::uint8_t, 32>;

struct MapPlacement {
    PlacementToken token;
    std::optional<PlacementRecipe> recipe;
    friend bool operator==(const MapPlacement &, const MapPlacement &) = default;
};

struct KeyedPlacement {
    PlacementToken incarnation;
    std::optional<MapPlacement> authored;
    friend bool operator==(const KeyedPlacement &, const KeyedPlacement &) = default;
};

struct BindingSource {
    PropertyRef slot;
    LayerChange supplied_by;
    friend bool operator==(const BindingSource &, const BindingSource &) = default;
};

struct MapBinding {
    Uuid concept_id;
    Uuid definition;
    std::vector<BindingSource> sources;
    friend bool operator==(const MapBinding &, const MapBinding &) = default;
};

struct MapActivationEntry {
    Key key;
    PlacementToken incarnation;
    MapPlacement placement;
};

struct MapActivation {
    LayerChange owner;
    Uuid scope;
    Version before;
    Uuid instance;
    MapBinding binding;
    std::string property;
    std::vector<MapActivationEntry> entries;
};
} // namespace gyldan::core
