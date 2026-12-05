#pragma once

#include "sortviz/Sorter.h"

namespace sortviz {

class BubbleSorter : public Sorter {
public:
    std::string name() const override;
    std::string description() const override;
    Complexity complexity() const override;

private:
    void doSort(std::vector<int>& data, StepLog& log) override;
};

}  // namespace sortviz