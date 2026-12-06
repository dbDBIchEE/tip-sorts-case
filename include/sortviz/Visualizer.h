#pragma once

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

#include "sortviz/ArrayModel.h"
#include "sortviz/Step.h"

namespace sortviz {

struct Region {
    float x;
    float y;
    float width;
    float height;
};

struct Palette {
    sf::Color background;
    sf::Color barNormal;
    sf::Color barComparing;
    sf::Color barSwapping;
    sf::Color barSorted;
    sf::Color buttonNormal;
    sf::Color buttonHover;
    sf::Color buttonSelected;
    sf::Color buttonSelectedHover;
    sf::Color buttonDisabled;
    sf::Color buttonText;
    sf::Color buttonTextSelected;
    sf::Color buttonTextDisabled;
    sf::Color border;
    float borderThickness = 0.0f;
    sf::Color text;
    sf::Color textMuted;
    sf::Color accent;
    sf::Color good;
    sf::Color error;
    sf::Color panel;
    sf::Color field;
};

class Visualizer {
public:
    Visualizer();

    bool loadFont(const std::vector<std::string>& candidates);
    bool hasFont() const;

    void setLarge(bool large, float scale);
    float scale() const;
    const Palette& palette() const;

    void draw(sf::RenderWindow& window, const ArrayModel& model, const Step* highlight,
              const Region& region) const;

    void drawText(sf::RenderWindow& window, const std::string& utf8, float x, float y,
                  unsigned size, sf::Color color = sf::Color::White) const;

    float textWidth(const std::string& utf8, unsigned size) const;

    void drawButton(sf::RenderWindow& window, const Region& rect, const std::string& label,
                    bool hovered, bool selected, bool enabled, unsigned fontSize) const;

    void drawBox(sf::RenderWindow& window, const Region& rect, sf::Color fill) const;

private:
    float px(float value) const;
    unsigned scaledSize(unsigned size) const;

    sf::Font font_;
    bool fontLoaded_ = false;
    float scale_ = 1.0f;
    Palette palette_;
};

}  // namespace sortviz