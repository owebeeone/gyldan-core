#pragma once
#include <taut/descriptors.hpp>

namespace metadata_test {
const taut::MessageDescriptor &message() noexcept;
const taut::EnumDescriptor &enumeration() noexcept;
const taut::SchemaDescriptor &schema() noexcept;
const taut::ValueRef read(const void *) noexcept;
} // namespace metadata_test
