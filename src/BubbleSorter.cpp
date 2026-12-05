#include "sortviz/BubbleSorter.h"

#include <utility>

namespace sortviz {

std::string BubbleSorter::name() const { return "Сортировка пузырьком"; }

std::string BubbleSorter::description() const {
    return "Последовательно сравнивает соседние элементы и меняет их местами, "
           "если они стоят в неверном порядке. После каждого прохода наибольший "
           "элемент «всплывает» в конец.";
}

Complexity BubbleSorter::complexity() const {
    return Complexity{"O(n)", "O(n^2)", "O(n^2)"};
}

void BubbleSorter::doSort(std::vector<int>& a, StepLog& log) {
    const std::size_t n = a.size();
    if (n == 0) {
        return;
    }

    for (std::size_t pass = 0; pass + 1 < n; ++pass) {
        bool swapped = false;
        const std::size_t last = n - 1 - pass;

        for (std::size_t j = 0; j < last; ++j) {
            log.add(makeCompare(j, j + 1));
            if (a[j] > a[j + 1]) {
                std::swap(a[j], a[j + 1]);
                log.add(makeSwap(j, j + 1));
                swapped = true;
            }
        }
        log.add(makeMarkSorted(last));

        if (!swapped) {
            for (std::size_t k = 0; k < last; ++k) {
                log.add(makeMarkSorted(k));
            }
            return;
        }
    }
    log.add(makeMarkSorted(0));
}

}  // namespace sortviz