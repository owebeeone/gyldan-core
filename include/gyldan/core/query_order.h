#pragma once
#include <string>
#include <vector>

namespace gyldan::core {
enum class SortDirection { ascending, descending };
enum class MissingPlacement { first, last };

struct SortTerm {
    std::string property;
    SortDirection direction = SortDirection::ascending;
    MissingPlacement missing = MissingPlacement::last;
};
using QueryOrder = std::vector<SortTerm>;
} // namespace gyldan::core
