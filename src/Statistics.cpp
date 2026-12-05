#include "sortviz/Statistics.h"

#include <iomanip>
#include <sstream>

namespace sortviz {

void Statistics::resetCounters() {
    comparisons_ = 0;
    swaps_ = 0;
}

void Statistics::reset() {
    resetCounters();
    elapsedMs_ = 0.0;
}

void Statistics::apply(const Step& step) {
    switch (step.type) {
        case StepType::Compare:
            ++comparisons_;
            break;
        case StepType::Swap:
        case StepType::Write:
            ++swaps_;
            break;
        case StepType::MarkSorted:
            break;
    }
}

void Statistics::undo(const Step& step) {
    switch (step.type) {
        case StepType::Compare:
            if (comparisons_ > 0) {
                --comparisons_;
            }
            break;
        case StepType::Swap:
        case StepType::Write:
            if (swaps_ > 0) {
                --swaps_;
            }
            break;
        case StepType::MarkSorted:
            break;
    }
}

void Statistics::setElapsedMs(double ms) { elapsedMs_ = ms; }

std::size_t Statistics::comparisons() const { return comparisons_; }

std::size_t Statistics::swaps() const { return swaps_; }

double Statistics::elapsedMs() const { return elapsedMs_; }

std::string Statistics::report() const {
    std::ostringstream out;
    out << "Сравнений: " << comparisons_ << "\n"
        << "Перестановок: " << swaps_ << "\n"
        << "Время: " << std::fixed << std::setprecision(3) << elapsedMs_ << " мс";
    return out.str();
}

}  // namespace sortviz