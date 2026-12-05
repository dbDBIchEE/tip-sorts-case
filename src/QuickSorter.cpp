#include "sortviz/QuickSorter.h"

#include <utility>

namespace sortviz {

namespace {

void quickRec(std::vector<int>& a, std::size_t lo, std::size_t hi, StepLog& log) {
    if (hi <= lo) {
        return;
    }
    if (hi - lo == 1) {
        log.add(makeMarkSorted(lo));
        return;
    }

    const std::size_t pivot = hi - 1;
    std::size_t i = lo;
    for (std::size_t j = lo; j < pivot; ++j) {
        log.add(makeCompare(j, pivot));
        if (a[j] < a[pivot]) {
            if (i != j) {
                std::swap(a[i], a[j]);
                log.add(makeSwap(i, j));
            }
            ++i;
        }
    }
    if (i != pivot) {
        std::swap(a[i], a[pivot]);
        log.add(makeSwap(i, pivot));
    }
    log.add(makeMarkSorted(i));

    quickRec(a, lo, i, log);
    quickRec(a, i + 1, hi, log);
}

}  // namespace

std::string QuickSorter::name() const { return "Быстрая сортировка"; }

std::string QuickSorter::description() const {
    return "Выбирает опорный элемент, переносит меньшие элементы влево от него, "
           "большие — вправо, затем рекурсивно сортирует обе части.";
}

Complexity QuickSorter::complexity() const {
    return Complexity{"O(n log n)", "O(n log n)", "O(n^2)"};
}

void QuickSorter::doSort(std::vector<int>& a, StepLog& log) {
    quickRec(a, 0, a.size(), log);
}

}  // namespace sortviz