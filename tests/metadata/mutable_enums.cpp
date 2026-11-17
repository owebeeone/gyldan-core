#include "callbacks.h"

namespace metadata_test {
const taut::EnumDescriptor &(*mutable_accessors[])() noexcept {enumeration, nullptr};
constexpr taut::SchemaDescriptor description{1, 4, "mutable", {}, mutable_accessors, {}, {}};
} // namespace metadata_test
