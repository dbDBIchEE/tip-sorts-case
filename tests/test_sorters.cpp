#include <algorithm>
#include <iostream>
#include <memory>
#include <random>
#include <vector>

#include "sortviz/ArrayGenerator.h"
#include "sortviz/ArrayModel.h"
#include "sortviz/BubbleSorter.h"
#include "sortviz/MergeSorter.h"
#include "sortviz/QuickSorter.h"
#include "sortviz/Sorter.h"
#include "sortviz/StepLog.h"

using namespace sortviz;

static int failures = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::cerr << "FAIL: " #cond " (line " << __LINE__ << ")\n";  \
            ++failures;                                                  \
        }                                                                \
    } while (0)

static void verify(Sorter& sorter, const std::vector<int>& original) {
    std::vector<int> expected = original;
    std::sort(expected.begin(), expected.end());

    std::vector<int> data = original;
    StepLog log;
    sorter.sort(data, log);

    CHECK(data == expected);
    CHECK(!log.empty());

    ArrayModel model;
    model.setArray(original);
    for (std::size_t k = 0; k < log.size(); ++k) {
        model.apply(log.at(k));
    }
    CHECK(model.current() == expected);

    bool allSorted = true;
    for (std::size_t i = 0; i < model.size(); ++i) {
        if (!model.isSorted(i)) {
            allSorted = false;
        }
    }
    CHECK(allSorted);

    for (std::size_t k = log.size(); k-- > 0;) {
        model.undo(log.at(k));
    }
    CHECK(model.current() == original);

    bool noneSorted = true;
    for (std::size_t i = 0; i < model.size(); ++i) {
        if (model.isSorted(i)) {
            noneSorted = false;
        }
    }
    CHECK(noneSorted);
}

static void testSorter(Sorter& sorter) {
    std::cout << "  " << sorter.name() << "\n";

    ArrayGenerator gen(2024);
    std::mt19937 rng(7);
    const ArrayType types[] = {ArrayType::Random, ArrayType::Ascending,
                               ArrayType::Descending, ArrayType::NearlySorted};

    for (int iter = 0; iter < 150; ++iter) {
        const std::size_t n = 5 + rng() % 196;  // 5..200
        verify(sorter, gen.generate(n, types[iter % 4]));
    }

    verify(sorter, {7, 7, 7, 7, 7});
    verify(sorter, {1, 2, 3, 4, 5});
    verify(sorter, {5, 1});
    verify(sorter, {42});
}

int main() {
    std::vector<std::unique_ptr<Sorter>> sorters;
    sorters.push_back(std::make_unique<BubbleSorter>());
    sorters.push_back(std::make_unique<QuickSorter>());
    sorters.push_back(std::make_unique<MergeSorter>());

    for (auto& s : sorters) {
        testSorter(*s);
    }

    if (failures == 0) {
        std::cout << "test_sorters: OK\n";
        return 0;
    }
    std::cout << "test_sorters: " << failures << " failure(s)\n";
    return 1;
}