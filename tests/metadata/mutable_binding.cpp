#include "callbacks.h"

namespace metadata_test {
taut::FieldBinding mutable_accessors[]{{read}, {nullptr}};
constexpr taut::SchemaBinding binding{message, mutable_accessors, schema};
} // namespace metadata_test
