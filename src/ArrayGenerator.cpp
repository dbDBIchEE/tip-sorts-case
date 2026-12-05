#include "sortviz/ArrayGenerator.h"

#include <stdexcept>
#include <utility>
#include <algorithm>
#include <sstream>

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

namespace {

    std::string quoted(const std::string& token) {
        return token.size() <= 20 ? "«" + token + "»" : std::string("слишком длинное значение");
    }
    
    }  // namespace
    
    ArrayGenerator::ParseResult ArrayGenerator::parse(const std::string& text) {
        ParseResult result;
        auto fail = [&result](const std::string& message) {
            result.ok = false;
            result.values.clear();
            result.error = message;
            return result;
        };
    
        std::string normalized = text;
        std::replace(normalized.begin(), normalized.end(), ',', ' ');
    
        std::istringstream in(normalized);
        std::string token;
        while (in >> token) {
            const bool negative = (token[0] == '-');
            const std::size_t first = negative ? 1 : 0;
    
            bool isNumber = first < token.size();
            for (std::size_t k = first; k < token.size() && isNumber; ++k) {
                isNumber = (token[k] >= '0' && token[k] <= '9');
            }
            if (!isNumber) {
                return fail("Это не целое число: " + quoted(token));
            }
    
            long long value = 0;
            for (std::size_t k = first; k < token.size() && value <= 1000000; ++k) {
                value = value * 10 + (token[k] - '0');  // остановка защищает от переполнения
            }
            if (negative) {
                value = -value;
            }
            if (value < kMinInputValue || value > kMaxInputValue) {
                return fail("Число " + quoted(token) + " вне диапазона от 1 до 1000");
            }
            result.values.push_back(static_cast<int>(value));
        }
    
        if (result.values.empty()) {
            return fail("Поле пустое: введите числа через пробел или запятую");
        }
        if (result.values.size() < kMinSize || result.values.size() > kMaxSize) {
            return fail("Нужно ввести от 5 до 200 чисел, а введено: " +
                        std::to_string(result.values.size()));
        }
    
        result.ok = true;
        return result;
    }

}  // namespace sortviz