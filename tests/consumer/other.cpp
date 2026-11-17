#include <gyldan/core/core.h>

bool other() {
    const auto integer = gyldan::core::Value::integer(gyldan::core::NumericCodec::integer(7));
    return integer.is_integer() &&
           gyldan::core::Value::null() != gyldan::core::Value::null_reference();
}
