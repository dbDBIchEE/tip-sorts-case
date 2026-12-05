#pragma once

#include <cstddef>
#include <random>
#include <vector>

namespace sortviz {

enum class ArrayType { Random, Ascending, Descending, NearlySorted };

class ArrayGenerator {
public:
    static constexpr std::size_t kMinSize = 5;
    static constexpr std::size_t kMaxSize = 200;
    static constexpr int kMinValue = 10;
    static constexpr int kMaxValue = 500;

    explicit ArrayGenerator(unsigned seed = std::random_device{}());

    std::vector<int> generate(std::size_t size, ArrayType type);

private:
    std::mt19937 rng_;
};

}  // namespace sortviz