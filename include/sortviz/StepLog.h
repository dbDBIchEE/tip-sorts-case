#pragma once

#include <cstddef>
#include <vector>

#include "sortviz/Step.h"

namespace sortviz {

class StepLog {
public:
    void add(const Step& step);
    void clear();
    std::size_t size() const;
    bool empty() const;
    const Step& at(std::size_t index) const;

private:
    std::vector<Step> steps_;
};

}  // namespace sortviz