#include "sortviz/ArrayModel.h"

#include <stdexcept>
#include <utility>

namespace sortviz {

namespace {
void checkIndex(std::size_t index, std::size_t size) {
    if (index >= size) {
        throw std::out_of_range("ArrayModel: индекс вне диапазона");
    }
}
}  // namespace

void ArrayModel::setArray(const std::vector<int>& data) {
    original_ = data;
    current_ = data;
    sorted_.assign(data.size(), false);
}

void ArrayModel::reset() {
    current_ = original_;
    sorted_.assign(original_.size(), false);
}

const std::vector<int>& ArrayModel::original() const { return original_; }

const std::vector<int>& ArrayModel::current() const { return current_; }

std::size_t ArrayModel::size() const { return current_.size(); }

bool ArrayModel::isSorted(std::size_t index) const {
    checkIndex(index, sorted_.size());
    return sorted_[index];
}

void ArrayModel::apply(const Step& step) {
    switch (step.type) {
        case StepType::Compare:
            checkIndex(step.i, current_.size());
            checkIndex(step.j, current_.size());
            break;
        case StepType::Swap:
            checkIndex(step.i, current_.size());
            checkIndex(step.j, current_.size());
            std::swap(current_[step.i], current_[step.j]);
            break;
        case StepType::Write:
            checkIndex(step.i, current_.size());
            current_[step.i] = step.value;
            break;
        case StepType::MarkSorted:
            checkIndex(step.i, current_.size());
            sorted_[step.i] = true;
            break;
    }
}

void ArrayModel::undo(const Step& step) {
    switch (step.type) {
        case StepType::Compare:
            checkIndex(step.i, current_.size());
            checkIndex(step.j, current_.size());
            break;
        case StepType::Swap:
            checkIndex(step.i, current_.size());
            checkIndex(step.j, current_.size());
            std::swap(current_[step.i], current_[step.j]);
            break;
        case StepType::Write:
            checkIndex(step.i, current_.size());
            current_[step.i] = step.oldValue;
            break;
        case StepType::MarkSorted:
            checkIndex(step.i, current_.size());
            sorted_[step.i] = false;
            break;
    }
}

}  // namespace sortviz