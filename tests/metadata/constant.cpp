#include "callbacks.h"

namespace metadata_test {
constexpr taut::FieldBinding accessors[]{{read}, {nullptr}};
constexpr const taut::MessageDescriptor &(*messages[])() noexcept {message, nullptr};
constexpr const taut::EnumDescriptor &(*enums[])() noexcept {enumeration, nullptr};
constexpr taut::SchemaBinding binding{message, accessors, schema};
constexpr taut::SchemaDescriptor description{1, 4, "constant", messages, enums, {}, {}};
static_assert(binding.fields.size() == 2);
static_assert(description.messages.size() == 2);
static_assert(description.enums.size() == 2);

// Definitions deliberately follow publication, matching generated API ordering.
const taut::MessageDescriptor &message() noexcept {
    static constexpr taut::MessageDescriptor value{"m", "m", {}, {}, {}, {}, {}, {}, {}, {}, "m"};
    return value;
}

const taut::EnumDescriptor &enumeration() noexcept {
    static constexpr taut::EnumDescriptor value{"e", "e", {}, {}, "e"};
    return value;
}

const taut::SchemaDescriptor &schema() noexcept {
    return description;
}

const taut::ValueRef read(const void *input) noexcept {
    return taut::ValueRef::borrow(*static_cast<const long long *>(input));
}
} // namespace metadata_test
