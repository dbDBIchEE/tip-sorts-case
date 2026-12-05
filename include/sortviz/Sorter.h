#pragma once

#include <string>
#include <vector>

#include "sortviz/StepLog.h"

namespace sortviz {

struct Complexity {
    std::string best;
    std::string average;
    std::string worst;
};

class Sorter {
public:
    virtual ~Sorter();

    virtual std::string name() const = 0;
    virtual std::string description() const = 0;
    virtual Complexity complexity() const = 0;

    void sort(std::vector<int>& data, StepLog& log);

private:
    virtual void doSort(std::vector<int>& data, StepLog& log) = 0;
};

}  // namespace sortviz