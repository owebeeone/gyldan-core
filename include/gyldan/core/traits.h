// Value collaborators can be substituted independently of a storage backend.
#pragma once
#include <string>
#include "gyldan/base/uuid.h"
#include "gyldan/bigint/bigint.h"
#include "gyldan/core/numbers.h"

namespace gyldan::core {
struct FoundationTraits {
    using uuid_type = base::Uuid;
    using bigint_type = bigint::BigInt;
    using integer_type = IntegerValue;
    using text_type = std::string;
};
} // namespace gyldan::core
