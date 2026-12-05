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

class Visualizer {
public:
    bool loadFont(const std::vector<std::string>& candidates);
    bool hasFont() const;

    void draw(sf::RenderWindow& window, const ArrayModel& model, const Step* highlight,
              const Region& region) const;

    void drawText(sf::RenderWindow& window, const std::string& utf8, float x, float y,
                  unsigned size, sf::Color color = sf::Color::White) const;

private:
    sf::Font font_;
    bool fontLoaded_ = false;
};

}  // namespace sortviz