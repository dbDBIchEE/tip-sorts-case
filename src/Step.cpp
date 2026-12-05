#include "sortviz/Step.h"

namespace sortviz {

Step makeCompare(std::size_t i, std::size_t j) {
    return Step{StepType::Compare, i, j, 0, 0};
}

Step makeSwap(std::size_t i, std::size_t j) {
    return Step{StepType::Swap, i, j, 0, 0};
}

Step makeWrite(std::size_t i, int value, int oldValue) {
    return Step{StepType::Write, i, i, value, oldValue};
}

Step makeMarkSorted(std::size_t i) {
    return Step{StepType::MarkSorted, i, i, 0, 0};
}

}  // namespace sortviz