#include "callbacks.h"

namespace metadata_test {
const taut::MessageDescriptor &(*mutable_accessors[])() noexcept {message, nullptr};
constexpr taut::SchemaDescriptor description{1, 4, "mutable", mutable_accessors, {}, {}, {}};
} // namespace metadata_test
