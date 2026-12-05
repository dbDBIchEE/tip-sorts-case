#pragma once

#include <cstddef>

namespace sortviz {

enum class StepType { Compare, Swap, Write, MarkSorted };

struct Step {
    StepType type;
    std::size_t i;
    std::size_t j;
    int value;
    int oldValue;
};

Step makeCompare(std::size_t i, std::size_t j);
Step makeSwap(std::size_t i, std::size_t j);
Step makeWrite(std::size_t i, int value, int oldValue);
Step makeMarkSorted(std::size_t i);

}  // namespace sortviz