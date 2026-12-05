#include "sortviz/Sorter.h"

namespace sortviz {

Sorter::~Sorter() = default;

void Sorter::sort(std::vector<int>& data, StepLog& log) {
    log.clear();
    doSort(data, log);
}

}  // namespace sortviz