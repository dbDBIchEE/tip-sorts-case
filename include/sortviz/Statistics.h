#pragma once

#include <cstddef>
#include <string>

#include "sortviz/Step.h"

namespace sortviz {

class Statistics {
public:
    void resetCounters();
    void reset();

    void apply(const Step& step);
    void undo(const Step& step);

    void setElapsedMs(double ms);

    std::size_t comparisons() const;
    std::size_t swaps() const;
    double elapsedMs() const;

    std::string report() const;

private:
    std::size_t comparisons_ = 0;
    std::size_t swaps_ = 0;
    double elapsedMs_ = 0.0;
};

}  // namespace sortviz