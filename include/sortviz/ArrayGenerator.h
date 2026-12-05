#pragma once

#include <cstddef>
#include <random>
#include <string>
#include <vector>

namespace sortviz {

enum class ArrayType { Random, Ascending, Descending, NearlySorted };

class ArrayGenerator {
public:
    static constexpr std::size_t kMinSize = 5;
    static constexpr std::size_t kMaxSize = 200;
    static constexpr int kMinValue = 10;
    static constexpr int kMaxValue = 500;

    // Допустимые значения при ручном вводе.
    static constexpr int kMinInputValue = 1;
    static constexpr int kMaxInputValue = 1000;

    struct ParseResult {
        bool ok = false;
        std::vector<int> values;
        std::string error;
    };

    explicit ArrayGenerator(unsigned seed = std::random_device{}());

    std::vector<int> generate(std::size_t size, ArrayType type);

    static ParseResult parse(const std::string& text);

private:
    std::mt19937 rng_;
};

}  // namespace sortviz