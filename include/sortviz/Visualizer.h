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

    float textWidth(const std::string& utf8, unsigned size) const;
    
    void drawButton(sf::RenderWindow& window, const Region& rect, const std::string& label,
                    bool hovered, bool selected, bool enabled, unsigned fontSize) const;
    
    void drawBox(sf::RenderWindow& window, const Region& rect, sf::Color fill) const;

    void draw(sf::RenderWindow& window, const ArrayModel& model, const Step* highlight,
              const Region& region) const;

    void drawText(sf::RenderWindow& window, const std::string& utf8, float x, float y,
                  unsigned size, sf::Color color = sf::Color::White) const;

private:
    sf::Font font_;
    bool fontLoaded_ = false;
};

}  // namespace sortviz