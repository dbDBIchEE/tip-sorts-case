#include "sortviz/MergeSorter.h"

namespace sortviz {

namespace {

void mergeRange(std::vector<int>& a, std::size_t lo, std::size_t mid, std::size_t hi,
                StepLog& log) {
    const bool finalPass = (lo == 0 && hi + 1 == a.size());
    const std::vector<int> tmp(a.begin() + static_cast<std::ptrdiff_t>(lo),
                               a.begin() + static_cast<std::ptrdiff_t>(hi) + 1);

    std::size_t k = lo;
    auto put = [&](int value) {
        log.add(makeWrite(k, value, a[k]));
        a[k] = value;
        if (finalPass) {
            log.add(makeMarkSorted(k));
        }
        ++k;
    };

    std::size_t l = lo;
    std::size_t r = mid + 1;
    while (l <= mid && r <= hi) {
        log.add(makeCompare(l, r));
        const int lv = tmp[l - lo];
        const int rv = tmp[r - lo];
        if (lv <= rv) {
            put(lv);
            ++l;
        } else {
            put(rv);
            ++r;
        }
    }
    while (l <= mid) {
        put(tmp[l - lo]);
        ++l;
    }
    while (r <= hi) {
        put(tmp[r - lo]);
        ++r;
    }
}

void mergeRec(std::vector<int>& a, std::size_t lo, std::size_t hi, StepLog& log) {
    if (lo >= hi) {
        return;
    }
    const std::size_t mid = lo + (hi - lo) / 2;
    mergeRec(a, lo, mid, log);
    mergeRec(a, mid + 1, hi, log);
    mergeRange(a, lo, mid, hi, log);
}

}  // namespace

std::string MergeSorter::name() const { return "Сортировка слиянием"; }

std::string MergeSorter::description() const {
    return "Делит массив пополам, рекурсивно сортирует половины и сливает их "
           "в один упорядоченный массив.";
}

Complexity MergeSorter::complexity() const {
    return Complexity{"O(n log n)", "O(n log n)", "O(n log n)"};
}

void MergeSorter::doSort(std::vector<int>& a, StepLog& log) {
    if (a.size() == 1) {
        log.add(makeMarkSorted(0));
        return;
    }
    if (a.size() > 1) {
        mergeRec(a, 0, a.size() - 1, log);
    }
}

}  // namespace sortviz