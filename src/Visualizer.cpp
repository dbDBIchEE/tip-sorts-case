#include "sortviz/Visualizer.h"

#include <algorithm>

#include "SfmlCompat.h"

namespace sortviz {

namespace {

enum class BarState { Normal, Comparing, Swapping, Sorted };

BarState stateOf(std::size_t i, const ArrayModel& model, const Step* step) {
    if (step != nullptr) {
        switch (step->type) {
            case StepType::Compare:
                if (i == step->i || i == step->j) {
                    return BarState::Comparing;
                }
                break;
            case StepType::Swap:
                if (i == step->i || i == step->j) {
                    return BarState::Swapping;
                }
                break;
            case StepType::Write:
                if (i == step->i) {
                    return BarState::Swapping;
                }
                break;
            case StepType::MarkSorted:
                break;
        }
    }
    return model.isSorted(i) ? BarState::Sorted : BarState::Normal;
}

sf::Color colorOf(BarState state) {
    switch (state) {
        case BarState::Comparing: return sf::Color(240, 200, 60);
        case BarState::Swapping:  return sf::Color(225, 80, 80);
        case BarState::Sorted:    return sf::Color(90, 190, 110);
        case BarState::Normal:    break;
    }
    return sf::Color(90, 140, 210);
}

}  // namespace

bool Visualizer::loadFont(const std::vector<std::string>& candidates) {
    for (const std::string& path : candidates) {
        if (sfcompat::loadFont(font_, path)) {
            fontLoaded_ = true;
            return true;
        }
    }
    return false;
}

bool Visualizer::hasFont() const { return fontLoaded_; }

void Visualizer::draw(sf::RenderWindow& window, const ArrayModel& model, const Step* highlight,
                      const Region& region) const {
    const std::vector<int>& data = model.current();
    const std::vector<int>& original = model.original();
    if (data.empty() || original.empty()) {
        return;
    }

    int maxValue = *std::max_element(original.begin(), original.end());
    if (maxValue <= 0) {
        maxValue = 1;
    }

    const float slot = region.width / static_cast<float>(data.size());
    const float gap = slot > 4.0f ? 1.0f : 0.0f;

    sf::RectangleShape bar;
    for (std::size_t i = 0; i < data.size(); ++i) {
        float h = region.height * 0.95f * static_cast<float>(data[i]) /
                  static_cast<float>(maxValue);
        if (h < 0.0f) {
            h = 0.0f;
        }
        bar.setSize(sf::Vector2f(slot - gap, h));
        bar.setPosition(sf::Vector2f(region.x + slot * static_cast<float>(i),
                                     region.y + region.height - h));
        bar.setFillColor(colorOf(stateOf(i, model, highlight)));
        window.draw(bar);
    }
}

void Visualizer::drawText(sf::RenderWindow& window, const std::string& utf8, float x, float y,
                          unsigned size, sf::Color color) const {
    if (!fontLoaded_) {
        return;
    }
    sf::Text text = sfcompat::makeText(font_, utf8, size);
    text.setFillColor(color);
    text.setPosition(sf::Vector2f(x, y));
    window.draw(text);
}

float Visualizer::textWidth(const std::string& utf8, unsigned size) const {
    if (!fontLoaded_) {
        std::size_t chars = 0;
        for (unsigned char c : utf8) {
            if ((c & 0xC0) != 0x80) {
                ++chars;
            }
        }
        return 0.6f * static_cast<float>(size) * static_cast<float>(chars);
    }
    return sfcompat::textWidth(font_, utf8, size);
}

void Visualizer::drawButton(sf::RenderWindow& window, const Region& rect,
                            const std::string& label, bool hovered, bool selected,
                            bool enabled, unsigned fontSize) const {
    sf::Color fill;
    if (!enabled) {
        fill = sf::Color(45, 46, 54);
    } else if (selected) {
        fill = hovered ? sf::Color(95, 145, 225) : sf::Color(70, 120, 200);
    } else {
        fill = hovered ? sf::Color(88, 92, 110) : sf::Color(62, 65, 78);
    }

    sf::RectangleShape box(sf::Vector2f(rect.width, rect.height));
    box.setPosition(sf::Vector2f(rect.x, rect.y));
    box.setFillColor(fill);
    window.draw(box);

    const float w = textWidth(label, fontSize);
    drawText(window, label, rect.x + (rect.width - w) / 2.0f, rect.y + 4.0f, fontSize,
             enabled ? sf::Color::White : sf::Color(120, 120, 130));
}

void Visualizer::drawBox(sf::RenderWindow& window, const Region& rect, sf::Color fill) const {
    sf::RectangleShape box(sf::Vector2f(rect.width, rect.height));
    box.setPosition(sf::Vector2f(rect.x, rect.y));
    box.setFillColor(fill);
    window.draw(box);
}

}  // namespace sortviz