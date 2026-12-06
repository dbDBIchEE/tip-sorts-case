#pragma once


#include <SFML/Config.hpp>
#include <SFML/Graphics.hpp>

#include <optional>
#include <string>

namespace sortviz::sfcompat {

inline sf::String utf8(const std::string& s) {
    return sf::String::fromUtf8(s.begin(), s.end());
}

inline bool loadFont(sf::Font& font, const std::string& path) {
#if SFML_VERSION_MAJOR >= 3
    return font.openFromFile(path);
#else
    return font.loadFromFile(path);
#endif
}

inline sf::Text makeText(const sf::Font& font, const std::string& text, unsigned size) {
#if SFML_VERSION_MAJOR >= 3
    return sf::Text(font, utf8(text), size);
#else
    return sf::Text(utf8(text), font, size);
#endif
}

inline float textWidth(const sf::Font& font, const std::string& text, unsigned size) {
    const sf::Text t = makeText(font, text, size);
#if SFML_VERSION_MAJOR >= 3
    return t.getLocalBounds().size.x;
#else
    return t.getLocalBounds().width;
#endif
}

inline void createWindow(sf::RenderWindow& window, unsigned width, unsigned height,
                         const std::string& title) {
#if SFML_VERSION_MAJOR >= 3
    window.create(sf::VideoMode({width, height}), utf8(title));
#else
    window.create(sf::VideoMode(width, height), utf8(title));
#endif
    window.setFramerateLimit(60);
}

inline std::string clipboardText() {
    return sf::Clipboard::getString().toAnsiString();
}

inline void desktopSize(unsigned& width, unsigned& height) {
    const sf::VideoMode mode = sf::VideoMode::getDesktopMode();
#if SFML_VERSION_MAJOR >= 3
    width = mode.size.x;
    height = mode.size.y;
#else
    width = mode.width;
    height = mode.height;
#endif
}


enum class Key { Space, Left, Right, Up, Down, R, N, V, C, L, Num1, Num2, Num3, Escape, Other };

struct AppEvent {
    enum class Type { Closed, KeyPressed, MouseClicked, TextEntered };
    Type type = Type::Closed;
    Key key = Key::Other;
    bool ctrl = false;
    unsigned text = 0;
    int x = 0;
    int y = 0;
};

inline Key mapKey(sf::Keyboard::Key code) {
    using K = sf::Keyboard::Key;
    switch (code) {
        case K::Space:  return Key::Space;
        case K::Left:   return Key::Left;
        case K::Right:  return Key::Right;
        case K::Up:     return Key::Up;
        case K::Down:   return Key::Down;
        case K::R:      return Key::R;
        case K::N:      return Key::N;
        case K::V:      return Key::V;
        case K::C:      return Key::C;
        case K::L:      return Key::L;
        case K::Num1:   return Key::Num1;
        case K::Num2:   return Key::Num2;
        case K::Num3:   return Key::Num3;
        case K::Escape: return Key::Escape;
        default:        return Key::Other;
    }
}

inline bool pollEvent(sf::RenderWindow& window, AppEvent& out) {
    out = AppEvent{};
#if SFML_VERSION_MAJOR >= 3
    while (const std::optional<sf::Event> event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            out.type = AppEvent::Type::Closed;
            return true;
        }
        if (const auto* pressed = event->getIf<sf::Event::KeyPressed>()) {
            out.type = AppEvent::Type::KeyPressed;
            out.key = mapKey(pressed->code);
            out.ctrl = pressed->control;
            return true;
        }
        if (const auto* typed = event->getIf<sf::Event::TextEntered>()) {
            out.type = AppEvent::Type::TextEntered;
            out.text = static_cast<unsigned>(typed->unicode);
            return true;
        }
        if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (click->button == sf::Mouse::Button::Left) {
                out.type = AppEvent::Type::MouseClicked;
                out.x = click->position.x;
                out.y = click->position.y;
                return true;
            }
        }
    }
    return false;
#else
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            out.type = AppEvent::Type::Closed;
            return true;
        }
        if (event.type == sf::Event::KeyPressed) {
            out.type = AppEvent::Type::KeyPressed;
            out.key = mapKey(event.key.code);
            out.ctrl = event.key.control;
            return true;
        }
        if (event.type == sf::Event::TextEntered) {
            out.type = AppEvent::Type::TextEntered;
            out.text = static_cast<unsigned>(event.text.unicode);
            return true;
        }
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Button::Left) {
            out.type = AppEvent::Type::MouseClicked;
            out.x = event.mouseButton.x;
            out.y = event.mouseButton.y;
            return true;
        }
    }
    return false;
#endif
}

}  // namespace sortviz::sfcompat