// Canonical JSON preimages for migration evidence. Typed model values keep
// their tags, and numeric payloads use text or bits instead of JSON numbers.
#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "gyldan/core/migration.h"

namespace gyldan::core::migration_encoding {
namespace detail {
inline constexpr std::string_view hex_digits = "0123456789abcdef";

inline std::string hex_bytes(base::ByteView bytes) {
    std::string result;
    result.reserve(bytes.size() * 2);
    for (const auto byte : bytes) {
        result += hex_digits[byte >> 4];
        result += hex_digits[byte & 0xfU];
    }
    return result;
}

inline void require_utf8(std::string_view input) {
    for (std::size_t index = 0; index < input.size();) {
        const auto lead = static_cast<unsigned char>(input[index]);
        if (lead < 0x80) {
            ++index;
            continue;
        }
        std::size_t length;
        std::uint32_t scalar;
        std::uint32_t minimum;
        if (lead >= 0xc2 && lead <= 0xdf) {
            length = 2;
            scalar = lead & 0x1fU;
            minimum = 0x80;
        } else if (lead >= 0xe0 && lead <= 0xef) {
            length = 3;
            scalar = lead & 0x0fU;
            minimum = 0x800;
        } else if (lead >= 0xf0 && lead <= 0xf4) {
            length = 4;
            scalar = lead & 0x07U;
            minimum = 0x10000;
        } else {
            throw ValueError(ValueFault::invalid_migration);
        }
        if (length > input.size() - index) {
            throw ValueError(ValueFault::invalid_migration);
        }
        for (std::size_t offset = 1; offset < length; ++offset) {
            const auto tail = static_cast<unsigned char>(input[index + offset]);
            if ((tail & 0xc0U) != 0x80U) {
                throw ValueError(ValueFault::invalid_migration);
            }
            scalar = (scalar << 6) | (tail & 0x3fU);
        }
        if (scalar < minimum || (scalar >= 0xd800 && scalar <= 0xdfff) || scalar > 0x10ffff) {
            throw ValueError(ValueFault::invalid_migration);
        }
        index += length;
    }
}

inline std::string array(std::span<const std::string> values) {
    std::string result("[");
    bool first = true;
    for (const auto &value : values) {
        if (!std::exchange(first, false)) {
            result += ',';
        }
        result += value;
    }
    result += ']';
    return result;
}

inline std::string array(std::initializer_list<std::string> values) {
    return array(std::span(values.begin(), values.end()));
}

inline std::string
object(std::initializer_list<std::pair<std::string_view, std::string>> sorted_fields) {
    std::string result("{");
    bool first = true;
    for (const auto &[name, value] : sorted_fields) {
        if (!std::exchange(first, false)) {
            result += ',';
        }
        // Only literal ASCII field names are passed here.
        result += '"';
        result += name;
        result += "\":";
        result += value;
    }
    result += '}';
    return result;
}

inline std::string flag(bool value) {
    return value ? "true" : "false";
}

inline std::string binary64(double value) {
    const auto bits = std::bit_cast<std::uint64_t>(value);
    std::string result(16, '0');
    for (std::size_t index = 0; index < result.size(); ++index) {
        const auto shift = (result.size() - index - 1) * 4;
        result[index] = hex_digits[(bits >> shift) & 0xfU];
    }
    return result;
}
} // namespace detail

inline std::string quoted(std::string_view text) {
    detail::require_utf8(text);
    std::string result("\"");
    for (const auto character : text) {
        switch (character) {
        case '"':
            result += "\\\"";
            break;
        case '\\':
            result += "\\\\";
            break;
        case '\b':
            result += "\\b";
            break;
        case '\t':
            result += "\\t";
            break;
        case '\n':
            result += "\\n";
            break;
        case '\f':
            result += "\\f";
            break;
        case '\r':
            result += "\\r";
            break;
        default: {
            const auto byte = static_cast<unsigned char>(character);
            if (byte < 0x20) {
                result += "\\u00";
                result += detail::hex_digits[byte >> 4];
                result += detail::hex_digits[byte & 0xfU];
            } else {
                result += character;
            }
            break;
        }
        }
    }
    result += '"';
    return result;
}

inline MigrationDigest digest(std::string_view bytes) {
    return base::Sha256::of(base::view_of(bytes));
}

inline std::string hex(const MigrationDigest &digest) {
    return detail::hex_bytes(digest);
}

inline std::string key(const Key &item) {
    using detail::array;
    switch (item.kind()) {
    case KeyKind::none:
        return "[\"none\"]";
    case KeyKind::boolean:
        return array({migration_encoding::quoted("boolean"), detail::flag(item.as_flag())});
    case KeyKind::integer:
        return array({migration_encoding::quoted("integer"),
                      migration_encoding::quoted(item.as_integer().to_string())});
    case KeyKind::real:
        return array({migration_encoding::quoted("float"),
                      migration_encoding::quoted(detail::binary64(item.as_real()))});
    case KeyKind::text:
        return array(
            {migration_encoding::quoted("text"), migration_encoding::quoted(item.as_text())});
    }
    throw ValueError(ValueFault::invalid_migration);
}

inline std::string value(const Value &item) {
    using detail::array;
    switch (item.kind()) {
    case ValueKind::text:
        return array(
            {migration_encoding::quoted("text"), migration_encoding::quoted(item.as_string())});
    case ValueKind::integer:
        return array({migration_encoding::quoted("integer"),
                      migration_encoding::quoted(
                          std::to_string(NumericCodec::to_external(item.as_integer())))});
    case ValueKind::real:
        return array({migration_encoding::quoted("real"),
                      migration_encoding::quoted(detail::binary64(item.as_real()))});
    case ValueKind::bigint:
        return array({migration_encoding::quoted("bigint"),
                      migration_encoding::quoted(item.as_bigint().to_string())});
    case ValueKind::boolean:
        return array({migration_encoding::quoted("boolean"), detail::flag(item.as_boolean())});
    case ValueKind::null:
        return "[\"null\"]";
    case ValueKind::reference:
        return array({migration_encoding::quoted("reference"),
                      item.as_reference() ? migration_encoding::quoted(item.as_reference()->text())
                                          : "null"});
    case ValueKind::bytes:
        return array({migration_encoding::quoted("bytes"),
                      migration_encoding::quoted(detail::hex_bytes(item.as_bytes()))});
    }
    throw ValueError(ValueFault::invalid_migration);
}

inline std::string version(const Version &selected) {
    std::vector<std::string> layers;
    layers.reserve(selected.layers().size());
    for (const auto &layer : selected.layers()) {
        layers.push_back(detail::array({migration_encoding::quoted(layer.handle.text()),
                                        migration_encoding::quoted(std::to_string(
                                            ChangeNumberCodec::to_external(layer.change)))}));
    }
    return detail::array(layers);
}

inline std::string definition(const PropertyDefinition &property) {
    const auto text_or_null = [](const std::optional<std::string> &text) {
        return text ? migration_encoding::quoted(*text) : "null";
    };
    return detail::object(
        {{"default_value", property.default_value ? value(*property.default_value) : "null"},
         {"definition", migration_encoding::quoted(property.definition.text())},
         {"element_type", text_or_null(property.element_type)},
         {"name", migration_encoding::quoted(property.name)},
         {"python_name", text_or_null(property.python_name)},
         {"required", detail::flag(property.required == Required::required)},
         {"shape", text_or_null(property.shape)},
         {"target_concept", property.target_concept
                                ? migration_encoding::quoted(property.target_concept->text())
                                : "null"},
         {"type", migration_encoding::quoted(type_name(property.type))},
         {"validator", text_or_null(property.validator)},
         {"value_type", text_or_null(property.value_type)}});
}

namespace detail {
inline std::string ordered_ids(std::span<const Uuid> ids) {
    std::vector<std::string> names;
    names.reserve(ids.size());
    for (const auto &id : ids) {
        names.push_back(migration_encoding::quoted(id.text()));
    }
    return array(names);
}

inline std::string id_set(std::vector<Uuid> ids) {
    std::ranges::sort(ids);
    if (std::adjacent_find(ids.begin(), ids.end()) != ids.end()) {
        throw ValueError(ValueFault::invalid_migration);
    }
    return ordered_ids(ids);
}
} // namespace detail

inline std::string graph(std::vector<ConceptDescriptor> concepts) {
    std::ranges::sort(concepts, {}, &ConceptDescriptor::concept_id);
    if (std::ranges::adjacent_find(concepts, {}, &ConceptDescriptor::concept_id) !=
        concepts.end()) {
        throw ValueError(ValueFault::invalid_migration);
    }
    std::vector<std::string> entries;
    entries.reserve(concepts.size());
    for (auto &descriptor : concepts) {
        std::ranges::sort(descriptor.properties, [](const auto &left, const auto &right) {
            if (left.name != right.name) {
                return left.name < right.name;
            }
            return left.definition < right.definition;
        });
        if (std::ranges::adjacent_find(descriptor.properties, {}, &PropertyDefinition::name) !=
            descriptor.properties.end()) {
            throw ValueError(ValueFault::invalid_migration);
        }
        std::vector<std::string> properties;
        properties.reserve(descriptor.properties.size());
        for (const auto &property : descriptor.properties) {
            properties.push_back(definition(property));
        }
        entries.push_back(detail::object(
            {{"concept_id", migration_encoding::quoted(descriptor.concept_id.text())},
             {"extends", detail::ordered_ids(descriptor.extends)},
             {"name", migration_encoding::quoted(descriptor.name)},
             {"properties", detail::array(properties)},
             {"python_name", descriptor.python_name
                                 ? migration_encoding::quoted(*descriptor.python_name)
                                 : "null"}}));
    }
    return detail::array(entries);
}

inline std::string proposal(const MigrationProposal &selected) {
    const auto script =
        selected.script
            ? detail::object(
                  {{"class_name", migration_encoding::quoted(selected.script->class_name)},
                   {"runtime_manifest",
                    migration_encoding::quoted(selected.script->runtime_manifest)},
                   {"source", migration_encoding::quoted(selected.script->source)},
                   {"source_digest",
                    migration_encoding::quoted(hex(selected.script->source_digest))}})
            : "null";
    return detail::object(
        {{"depends_on", detail::id_set(selected.depends_on)},
         {"input_definitions", detail::id_set(selected.input_definitions)},
         {"name", migration_encoding::quoted(selected.name)},
         {"output_definitions", detail::id_set(selected.output_definitions)},
         {"script", script},
         {"subject_concept", migration_encoding::quoted(selected.subject_concept.text())},
         {"target_graph", graph(selected.target_graph)},
         {"validator_policy", migration_encoding::quoted(selected.validator_policy ==
                                                                 ValidatorRetention::retain_existing
                                                             ? "retain_existing"
                                                             : "require_repair")}});
}

struct TopologyEntry {
    Uuid handle;
    std::optional<Uuid> parent;
    std::string mode;
    bool closed;
    Version version;
};

inline std::string topology(std::vector<TopologyEntry> entries) {
    std::ranges::sort(entries, {}, &TopologyEntry::handle);
    if (std::ranges::adjacent_find(entries, {}, &TopologyEntry::handle) != entries.end()) {
        throw ValueError(ValueFault::invalid_migration);
    }
    std::vector<std::string> rows;
    rows.reserve(entries.size());
    for (const auto &entry : entries) {
        rows.push_back(detail::object(
            {{"closed", detail::flag(entry.closed)},
             {"handle", migration_encoding::quoted(entry.handle.text())},
             {"mode", migration_encoding::quoted(entry.mode)},
             {"parent", entry.parent ? migration_encoding::quoted(entry.parent->text()) : "null"},
             {"version", version(entry.version)}}));
    }
    return detail::array(rows);
}

inline std::string read(std::string_view kind, std::string_view canonical_payload) {
    const auto domain = kind == "ordered_keys" ? "gyldan.migration.ordered_keys.v1"
                                                : "gyldan.migration.read.v1";
    return detail::array({migration_encoding::quoted(domain),
                          migration_encoding::quoted(kind), std::string(canonical_payload)});
}

inline std::string read_set(const std::vector<MigrationReadEvidence> &evidence) {
    std::vector<std::string> rows;
    rows.reserve(evidence.size());
    for (const auto &entry : evidence) {
        rows.push_back(detail::object(
            {{"definition",
              entry.definition ? migration_encoding::quoted(entry.definition->text()) : "null"},
             {"digest", migration_encoding::quoted(hex(entry.digest))},
             {"handle", migration_encoding::quoted(entry.handle.text())},
             {"key", key(entry.key)},
             {"kind", migration_encoding::quoted(entry.kind)},
             {"property", migration_encoding::quoted(entry.property)},
             {"record", migration_encoding::quoted(entry.record.text())},
             {"side", migration_encoding::quoted(entry.side)},
             {"step", migration_encoding::quoted(entry.step.text())},
             {"version", version(entry.version)}}));
    }
    std::ranges::sort(rows);
    rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
    return detail::array(
        {migration_encoding::quoted("gyldan.migration.read_set.v1"), detail::array(rows)});
}

namespace detail {
inline std::string counts(const MigrationCounts &counts) {
    constexpr std::array outcomes{
        MigrationOutcome::passes_unchanged, MigrationOutcome::passes_after_conversion,
        MigrationOutcome::repair_required, MigrationOutcome::conversion_failed,
        MigrationOutcome::unreadable};
    if (counts.size() != outcomes.size()) {
        throw ValueError(ValueFault::invalid_migration);
    }
    std::vector<std::string> values;
    values.reserve(outcomes.size());
    for (std::size_t index = 0; index < outcomes.size(); ++index) {
        if (counts[index].first != outcomes[index]) {
            throw ValueError(ValueFault::invalid_migration);
        }
        values.push_back(migration_encoding::quoted(std::to_string(counts[index].second)));
    }
    return array(values);
}
} // namespace detail

inline std::string scan(Uuid handle, const Version &selected, const MigrationDigest &source_graph,
                        const MigrationDigest &target_graph, const MigrationDigest &read_set,
                        const MigrationCounts &counts, std::uint64_t blocking) {
    return detail::array({migration_encoding::quoted("gyldan.migration.scan.v1"),
                          migration_encoding::quoted(handle.text()), version(selected),
                          migration_encoding::quoted(hex(source_graph)),
                          migration_encoding::quoted(hex(target_graph)),
                          migration_encoding::quoted(hex(read_set)), detail::counts(counts),
                          migration_encoding::quoted(std::to_string(blocking))});
}

inline std::string assessment(const MigrationDigest &proposal, const MigrationDigest &topology,
                              const std::optional<MigrationDigest> &runtime,
                              const MigrationDigest &read_set,
                              std::vector<std::pair<Uuid, MigrationDigest>> scans,
                              const MigrationCounts &counts, std::uint64_t blocking, bool complete,
                              bool eligible) {
    std::ranges::sort(scans, {}, &std::pair<Uuid, MigrationDigest>::first);
    if (std::ranges::adjacent_find(scans, {}, &std::pair<Uuid, MigrationDigest>::first) !=
        scans.end()) {
        throw ValueError(ValueFault::invalid_migration);
    }
    std::vector<std::string> rows;
    rows.reserve(scans.size());
    for (const auto &[handle, scan_digest] : scans) {
        rows.push_back(detail::array({migration_encoding::quoted(handle.text()),
                                      migration_encoding::quoted(hex(scan_digest))}));
    }
    return detail::array(
        {migration_encoding::quoted("gyldan.migration.assessment.v1"),
         migration_encoding::quoted(hex(proposal)), migration_encoding::quoted(hex(topology)),
         runtime ? migration_encoding::quoted(hex(*runtime)) : "null",
         migration_encoding::quoted(hex(read_set)), detail::array(rows), detail::counts(counts),
         migration_encoding::quoted(std::to_string(blocking)), detail::flag(complete),
         detail::flag(eligible)});
}
} // namespace gyldan::core::migration_encoding
