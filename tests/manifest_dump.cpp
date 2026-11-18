// Test-only exporter proves the portable fixture matches the C++ tables.
#include <gyldan/core/builtins.h>
#include <iomanip>
#include <iostream>
namespace b = gyldan::core::builtins;

int main() {
    std::cout << "{\"manifest_version\":"
              << gyldan::core::NumericCodec::to_external(b::manifest_version)
              << ",\"namespace\":" << std::quoted(b::namespace_id.text()) << ",\"concepts\":[";
    bool comma = false;
    for (const auto &item : b::concepts) {
        if (comma) {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"uuid\":" << std::quoted(item.identity.text())
                  << ",\"name\":" << std::quoted(std::string(item.name))
                  << ",\"python_name\":" << std::quoted(std::string(item.python_name)) << '}';
    }
    std::cout << "],\"definitions\":[";
    comma = false;
    for (const auto &item : b::definitions) {
        if (comma) {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"uuid\":" << std::quoted(item.identity.text())
                  << ",\"name\":" << std::quoted(std::string(item.name)) << ",\"on\":[";
        bool owner_comma = false;
        for (const auto &concept_item : b::concepts) {
            if (item.applies_to(concept_item.identity)) {
                if (owner_comma) {
                    std::cout << ',';
                }
                owner_comma = true;
                std::cout << std::quoted(std::string(concept_item.name));
            }
        }
        std::cout << "],\"type\":" << std::quoted(std::string(gyldan::core::type_name(item.type)))
                  << ",\"required\":"
                  << (item.required == gyldan::core::Required::required ? "true" : "false")
                  << ",\"shape\":";
        if (item.shape) {
            std::cout << std::quoted(std::string(*item.shape));
        } else {
            std::cout << "null";
        }
        std::cout << ",\"target\":";
        if (item.target) {
            std::cout << std::quoted(*item.target == b::concept_id ? "concept" : "property");
        } else {
            std::cout << "null";
        }
        if (item.validator) {
            std::cout << ",\"validator\":" << std::quoted(std::string(*item.validator));
        }
        std::cout << '}';
    }
    std::cout << "]}\n";
}
