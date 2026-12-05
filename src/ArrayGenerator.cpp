#include "sortviz/ArrayGenerator.h"

#include <stdexcept>
#include <utility>

namespace sortviz {

ArrayGenerator::ArrayGenerator(unsigned seed) : rng_(seed) {}

std::vector<int> ArrayGenerator::generate(std::size_t size, ArrayType type) {
    if (size < kMinSize || size > kMaxSize) {
        throw std::invalid_argument("Размер массива должен быть от 5 до 200");
    }

    std::vector<int> data(size);

    if (type == ArrayType::Random) {
        std::uniform_int_distribution<int> dist(kMinValue, kMaxValue);
        for (int& v : data) {
            v = dist(rng_);
        }
        return data;
    }

    const long long span = kMaxValue - kMinValue;
    for (std::size_t k = 0; k < size; ++k) {
        data[k] = kMinValue +
                  static_cast<int>(span * static_cast<long long>(k) /
                                   static_cast<long long>(size - 1));
    }

    if (type == ArrayType::Descending) {
        for (std::size_t k = 0; k < size / 2; ++k) {
            std::swap(data[k], data[size - 1 - k]);
        }
    } else if (type == ArrayType::NearlySorted) {
        std::size_t swaps = size / 10;
        if (swaps < 1) {
            swaps = 1;
        }
        std::uniform_int_distribution<std::size_t> idx(0, size - 1);
        for (std::size_t s = 0; s < swaps; ++s) {
            const std::size_t a = idx(rng_);
            const std::size_t b = idx(rng_);
            std::swap(data[a], data[b]);
        }
    }
    return data;
}

}  // namespace sortviz