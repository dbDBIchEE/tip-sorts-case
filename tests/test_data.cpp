#include <iostream>
#include <stdexcept>
#include <vector>

#include "sortviz/ArrayGenerator.h"
#include "sortviz/ArrayModel.h"
#include "sortviz/Step.h"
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

static void testGenerator() {
    ArrayGenerator gen(12345);
    const ArrayType types[] = {ArrayType::Random, ArrayType::Ascending,
                               ArrayType::Descending, ArrayType::NearlySorted};
    const std::size_t sizes[] = {5, 50, 200};

    for (ArrayType t : types) {
        for (std::size_t n : sizes) {
            std::vector<int> a = gen.generate(n, t);
            CHECK(a.size() == n);
            for (int v : a) {
                CHECK(v >= ArrayGenerator::kMinValue && v <= ArrayGenerator::kMaxValue);
            }
        }
    }

    std::vector<int> asc = gen.generate(100, ArrayType::Ascending);
    std::vector<int> desc = gen.generate(100, ArrayType::Descending);
    for (std::size_t k = 1; k < asc.size(); ++k) {
        CHECK(asc[k - 1] <= asc[k]);
        CHECK(desc[k - 1] >= desc[k]);
    }

    bool thrown = false;
    try { gen.generate(4, ArrayType::Random); } catch (const std::invalid_argument&) { thrown = true; }
    CHECK(thrown);
    thrown = false;
    try { gen.generate(201, ArrayType::Random); } catch (const std::invalid_argument&) { thrown = true; }
    CHECK(thrown);
}

static void testApplyUndo() {
    ArrayModel m;
    m.setArray({5, 3, 8, 1, 9});

    StepLog log;
    log.add(makeCompare(0, 1));
    log.add(makeSwap(0, 1));
    log.add(makeWrite(2, 7, 8));
    log.add(makeMarkSorted(4));

    for (std::size_t k = 0; k < log.size(); ++k) {
        m.apply(log.at(k));
    }
    CHECK((m.current() == std::vector<int>{3, 5, 7, 1, 9}));
    CHECK(m.isSorted(4));

    for (std::size_t k = log.size(); k-- > 0;) {
        m.undo(log.at(k));
    }
    CHECK(m.current() == m.original());
    CHECK(!m.isSorted(4));
}

static void testResetAndBounds() {
    ArrayModel m;
    m.setArray({4, 2, 7, 1, 3});
    m.apply(makeSwap(0, 4));
    m.reset();
    CHECK(m.current() == m.original());

    bool thrown = false;
    try { m.apply(makeSwap(0, 99)); } catch (const std::out_of_range&) { thrown = true; }
    CHECK(thrown);
}

int main() {
    testGenerator();
    testApplyUndo();
    testResetAndBounds();
    if (failures == 0) {
        std::cout << "test_data: OK\n";
        return 0;
    }
    std::cout << "test_data: " << failures << " failure(s)\n";
    return 1;
}