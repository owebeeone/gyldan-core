#include <gyldan/core/core.h>
bool other();
int main() {
    const auto instances = gyldan::core::builtins::instances();
    return instances.empty() || !other();
}
