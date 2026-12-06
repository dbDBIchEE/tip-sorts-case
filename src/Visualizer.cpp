#include "sortviz/Visualizer.h"

#include <algorithm>
#include <cmath>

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

sf::Color barColor(const Palette& p, BarState state) {
    switch (state) {
        case BarState::Comparing: return p.barComparing;
        case BarState::Swapping:  return p.barSwapping;
        case BarState::Sorted:    return p.barSorted;
        case BarState::Normal:    break;
    }
    return p.barNormal;
}

Palette normalPalette() {
    Palette p;
    p.background = sf::Color(28, 28, 34);
    p.barNormal = sf::Color(90, 140, 210);
    p.barComparing = sf::Color(240, 200, 60);
    p.barSwapping = sf::Color(225, 80, 80);
    p.barSorted = sf::Color(90, 190, 110);
    p.buttonNormal = sf::Color(62, 65, 78);
    p.buttonHover = sf::Color(88, 92, 110);
    p.buttonSelected = sf::Color(70, 120, 200);
    p.buttonSelectedHover = sf::Color(95, 145, 225);
    p.buttonDisabled = sf::Color(45, 46, 54);
    p.buttonText = sf::Color::White;
    p.buttonTextSelected = sf::Color::White;
    p.buttonTextDisabled = sf::Color(120, 120, 130);
    p.border = sf::Color(0, 0, 0);
    p.borderThickness = 0.0f;
    p.text = sf::Color::White;
    p.textMuted = sf::Color(170, 170, 180);
    p.accent = sf::Color(120, 170, 240);
    p.good = sf::Color(110, 210, 130);
    p.error = sf::Color(240, 100, 100);
    p.panel = sf::Color(40, 42, 56);
    p.field = sf::Color(20, 20, 26);
    return p;
}

Palette contrastPalette() {
    Palette p;
    p.background = sf::Color(0, 0, 0);
    p.barNormal = sf::Color(225, 225, 225);
    p.barComparing = sf::Color(255, 235, 0);
    p.barSwapping = sf::Color(255, 60, 60);
    p.barSorted = sf::Color(0, 235, 110);
    p.buttonNormal = sf::Color(0, 0, 0);
    p.buttonHover = sf::Color(70, 70, 70);
    p.buttonSelected = sf::Color(255, 235, 0);
    p.buttonSelectedHover = sf::Color(255, 248, 140);
    p.buttonDisabled = sf::Color(18, 18, 18);
    p.buttonText = sf::Color(255, 255, 255);
    p.buttonTextSelected = sf::Color(0, 0, 0);
    p.buttonTextDisabled = sf::Color(120, 120, 120);
    p.border = sf::Color(255, 255, 255);
    p.borderThickness = 2.0f;
    p.text = sf::Color(255, 255, 255);
    p.textMuted = sf::Color(215, 215, 215);
    p.accent = sf::Color(110, 200, 255);
    p.good = sf::Color(0, 255, 130);
    p.error = sf::Color(255, 100, 100);
    p.panel = sf::Color(16, 16, 16);
    p.field = sf::Color(0, 0, 0);
    return p;
}

}  // namespace

Visualizer::Visualizer() : palette_(normalPalette()) {}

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

void Visualizer::setLarge(bool large, float scale) {
    scale_ = large ? std::max(scale, 1.0f) : 1.0f;
    palette_ = large ? contrastPalette() : normalPalette();
}

float Visualizer::scale() const { return scale_; }

const Palette& Visualizer::palette() const { return palette_; }

float Visualizer::px(float value) const { return value * scale_; }

unsigned Visualizer::scaledSize(unsigned size) const {
    return static_cast<unsigned>(std::lround(static_cast<float>(size) * scale_));
}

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
        bar.setSize(sf::Vector2f(px(slot - gap), px(h)));
        bar.setPosition(sf::Vector2f(px(region.x + slot * static_cast<float>(i)),
                                     px(region.y + region.height - h)));
        bar.setFillColor(barColor(palette_, stateOf(i, model, highlight)));
        window.draw(bar);
    }
}

void Visualizer::drawText(sf::RenderWindow& window, const std::string& utf8, float x, float y,
                          unsigned size, sf::Color color) const {
    if (!fontLoaded_) {
        return;
    }
    sf::Text text = sfcompat::makeText(font_, utf8, scaledSize(size));
    text.setFillColor(color);
    text.setPosition(sf::Vector2f(px(x), px(y)));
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
    return sfcompat::textWidth(font_, utf8, scaledSize(size)) / scale_;
}

void Visualizer::drawButton(sf::RenderWindow& window, const Region& rect,
                            const std::string& label, bool hovered, bool selected,
                            bool enabled, unsigned fontSize) const {
    sf::Color fill;
    sf::Color textColor;
    if (!enabled) {
        fill = palette_.buttonDisabled;
        textColor = palette_.buttonTextDisabled;
    } else if (selected) {
        fill = hovered ? palette_.buttonSelectedHover : palette_.buttonSelected;
        textColor = palette_.buttonTextSelected;
    } else {
        fill = hovered ? palette_.buttonHover : palette_.buttonNormal;
        textColor = palette_.buttonText;
    }

    sf::RectangleShape box(sf::Vector2f(px(rect.width), px(rect.height)));
    box.setPosition(sf::Vector2f(px(rect.x), px(rect.y)));
    box.setFillColor(fill);
    if (palette_.borderThickness > 0.0f) {
        box.setOutlineThickness(-px(palette_.borderThickness));
        box.setOutlineColor(enabled ? palette_.border : palette_.buttonTextDisabled);
    }
    window.draw(box);

    const float w = textWidth(label, fontSize);
    drawText(window, label, rect.x + (rect.width - w) / 2.0f, rect.y + 4.0f, fontSize,
             textColor);
}

void Visualizer::drawBox(sf::RenderWindow& window, const Region& rect, sf::Color fill) const {
    sf::RectangleShape box(sf::Vector2f(px(rect.width), px(rect.height)));
    box.setPosition(sf::Vector2f(px(rect.x), px(rect.y)));
    box.setFillColor(fill);
    if (palette_.borderThickness > 0.0f) {
        box.setOutlineThickness(-px(palette_.borderThickness));
        box.setOutlineColor(palette_.border);
    }
    window.draw(box);
}

}  // namespace sortviz