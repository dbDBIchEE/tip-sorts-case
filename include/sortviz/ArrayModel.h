#pragma once

#include <cstddef>
#include <vector>

#include "sortviz/Step.h"

namespace sortviz {

class ArrayModel {
public:
    void setArray(const std::vector<int>& data);
    void reset();

    const std::vector<int>& original() const;
    const std::vector<int>& current() const;
    std::size_t size() const;
    bool isSorted(std::size_t index) const;

    void apply(const Step& step);
    void undo(const Step& step);

private:
    std::vector<int> original_;
    std::vector<int> current_;
    std::vector<bool> sorted_;
};

}  // namespace sortviz