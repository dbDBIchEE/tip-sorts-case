#include "sortviz/StepLog.h"

namespace sortviz {

void StepLog::add(const Step& step) { steps_.push_back(step); }

void StepLog::clear() { steps_.clear(); }

std::size_t StepLog::size() const { return steps_.size(); }

bool StepLog::empty() const { return steps_.empty(); }

const Step& StepLog::at(std::size_t index) const { return steps_.at(index); }

}  // namespace sortviz