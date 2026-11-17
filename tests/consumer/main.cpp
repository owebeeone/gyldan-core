#include <gyldan/core/core.h>
namespace c = gyldan::core;
bool other();

struct Reader {
    const c::Value &value;

    const c::Value *single(std::string_view property) const {
        return property == "x" ? &value : nullptr;
    }

    const c::Value *entry(std::string_view, const c::Key &) const {
        return nullptr;
    }

    template <class Predicate> bool any_entry(std::string_view, const Predicate &) const {
        return false;
    }
};

int main() {
    const auto instances = c::builtins::instances();
    const auto value = c::Value::bigint(c::BigInt::from_int64(5));
    const auto condition = c::Conditions::all_of({c::Conditions::leaf(
        "x", c::Conditions::equals(c::Value::integer(c::NumericCodec::integer(5))))});
    const auto record = c::Records::root(c::builtins::concept_id, "main");
    const auto decoded = c::decode_record(c::encode(record));
    return decoded.wire().kind != c::RecordKind::Root || instances.empty() || !other() ||
           !c::evaluate_condition(condition, Reader{value});
}
