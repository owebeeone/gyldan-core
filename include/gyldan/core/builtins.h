// Finite logical bootstrap fixtures (CORE-92/93); no storage or change numbering.
#pragma once
#include <array>
#include <optional>
#include <string_view>
#include <vector>
#include "gyldan/core/definition.h"
#include "gyldan/core/identities.h"

namespace gyldan::core::builtins {
inline constexpr Uuid namespace_id = Uuid::parse("56f5715e-1c28-51b0-9d9a-bc13c4544663");
inline constexpr Uuid concept_id = Uuid::parse("92bf4a45-2d96-5038-868e-e92ccefc6052");
inline constexpr Uuid property_id = Uuid::parse("0a99b202-ba30-5448-937c-34fd2983fb63");
inline constexpr Uuid name_id = Uuid::parse("e3cffd5e-dfe4-5611-adf1-a8bce63a5eb6");
inline constexpr Uuid python_name_id = Uuid::parse("5e829a95-8801-5c50-9123-a1505d8c44e2");
inline constexpr Uuid properties_id = Uuid::parse("f3f25d2f-3419-5585-a4d2-3f6641f632e9");
inline constexpr Uuid extends_id = Uuid::parse("f3876d77-9599-53f7-9f40-a8ae3022697e");
inline constexpr Uuid property_type_id = Uuid::parse("3b650e6c-8467-543d-9771-ce9113cac802");
inline constexpr Uuid required_id = Uuid::parse("9def06b4-4e4e-5edf-8033-83e667f95a0e");
inline constexpr Uuid default_id = Uuid::parse("de459e6c-f541-56ae-a09b-4041d4637ca0");
inline constexpr Uuid shape_id = Uuid::parse("730dfd35-5027-5b06-b70d-189adc16e666");
inline constexpr Uuid element_type_id = Uuid::parse("987953db-2d6c-50d9-9675-07bce176a9d0");
inline constexpr Uuid value_type_id = Uuid::parse("4229c350-b547-58b5-90ca-1f163f853645");
inline constexpr Uuid target_concept_id = Uuid::parse("bb61bdfb-580f-5566-801a-a8c3bcae1686");
inline constexpr Uuid validator_id = Uuid::parse("e470b9aa-3089-5cf8-a103-06d497f91c29");
inline constexpr std::string_view name_validator =
    R"({"op":"is_identifier","operand":{"kind":"$self"}})";

inline constexpr BuiltinManifestVersion manifest_version = BuiltinManifestVersion::first();
enum class Owner { concept_only, property_only, both };

struct Concept {
    Uuid identity;
    std::string_view name;
    std::string_view python_name;
};

struct Definition {
    Uuid identity;
    std::string_view name;
    PropertyType type;
    Required required;
    Owner owner;
    std::optional<std::string_view> shape;
    std::optional<Uuid> target;
    std::optional<std::string_view> validator = std::nullopt;

    constexpr bool applies_to(Uuid concept_identity) const noexcept {
        return (concept_identity == concept_id && owner != Owner::property_only) ||
               (concept_identity == property_id && owner != Owner::concept_only);
    }
};

inline constexpr std::array concepts{Concept{concept_id, "concept", "Concept"},
                                     Concept{property_id, "property", "Property"}};
inline constexpr std::array definitions{
    Definition{name_id, "name", PropertyType::string, Required::required, Owner::both, std::nullopt,
               std::nullopt, name_validator},
    Definition{python_name_id, "python_name", PropertyType::string, Required::optional, Owner::both,
               std::nullopt, std::nullopt},
    Definition{properties_id, "properties", PropertyType::concept_instance, Required::optional,
               Owner::concept_only, "map", property_id},
    Definition{extends_id, "extends", PropertyType::concept_instance, Required::optional,
               Owner::concept_only, "map", concept_id},
    Definition{property_type_id, "property_type", PropertyType::string, Required::required,
               Owner::property_only, std::nullopt, std::nullopt},
    Definition{required_id, "required", PropertyType::boolean, Required::required,
               Owner::property_only, std::nullopt, std::nullopt},
    Definition{default_id, "default", PropertyType::unknown, Required::optional,
               Owner::property_only, "scalar", std::nullopt},
    Definition{shape_id, "shape", PropertyType::string, Required::optional, Owner::property_only,
               std::nullopt, std::nullopt},
    Definition{element_type_id, "element_type", PropertyType::string, Required::optional,
               Owner::property_only, std::nullopt, std::nullopt},
    Definition{value_type_id, "value_type", PropertyType::string, Required::optional,
               Owner::property_only, std::nullopt, std::nullopt},
    Definition{target_concept_id, "target_concept", PropertyType::concept_instance,
               Required::optional, Owner::property_only, std::nullopt, std::nullopt},
    Definition{validator_id, "validator", PropertyType::string, Required::optional,
               Owner::property_only, std::nullopt, std::nullopt}};

struct Instance {
    Uuid identity;
    Uuid concept_identity;
    std::vector<InitialProperty> properties;
};

inline std::vector<Instance> instances() {
    std::vector<Instance> result;
    for (const auto &item : concepts) {
        Instance instance{item.identity, concept_id, {}};
        instance.properties.push_back({"name", Key::none(), Value::string(std::string(item.name))});
        instance.properties.push_back(
            {"python_name", Key::none(), Value::string(std::string(item.python_name))});
        for (const auto &definition : definitions) {
            if (definition.applies_to(item.identity)) {
                instance.properties.push_back({"properties",
                                               Key::text(std::string(definition.name)),
                                               Value::reference(definition.identity)});
            }
        }
        result.push_back(std::move(instance));
    }
    for (const auto &item : definitions) {
        Instance instance{item.identity, property_id, {}};
        instance.properties.push_back({"name", Key::none(), Value::string(std::string(item.name))});
        instance.properties.push_back(
            {"property_type", Key::none(), Value::string(std::string(type_name(item.type)))});
        instance.properties.push_back(
            {"required", Key::none(), Value::boolean(item.required == Required::required)});
        if (item.shape.has_value()) {
            instance.properties.push_back(
                {"shape", Key::none(), Value::string(std::string(*item.shape))});
        }
        if (item.target.has_value()) {
            instance.properties.push_back(
                {"target_concept", Key::none(), Value::reference(*item.target)});
        }
        if (item.validator) {
            instance.properties.push_back(
                {"validator", Key::none(), Value::string(std::string(*item.validator))});
        }
        result.push_back(std::move(instance));
    }
    return result;
}
} // namespace gyldan::core::builtins
