#include "sortviz/Controller.h"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>

#include "SfmlCompat.h"
#include "sortviz/BubbleSorter.h"
#include "sortviz/MergeSorter.h"
#include "sortviz/QuickSorter.h"

namespace sortviz {

namespace {

constexpr unsigned kWindowWidth = 1100;
constexpr unsigned kWindowHeight = 710;
constexpr unsigned kFontSize = 15;
constexpr float kMargin = 16.0f;
constexpr float kButtonHeight = 30.0f;
constexpr float kButtonPadding = 12.0f;
constexpr float kGap = 8.0f;
constexpr float kRowA = 12.0f;
constexpr float kRowB = 52.0f;
constexpr float kRowC = 92.0f;
constexpr std::size_t kSizeStep = 5;

const Region kBarsRegion{kMargin, 140.0f, kWindowWidth - 2.0f * kMargin, 380.0f};

bool contains(const Region& r, int px, int py) {
    const float x = static_cast<float>(px);
    const float y = static_cast<float>(py);
    return x >= r.x && x <= r.x + r.width && y >= r.y && y <= r.y + r.height;
}

std::string stateName(PlaybackState state) {
    switch (state) {
        case PlaybackState::Idle:     return "ожидание";
        case PlaybackState::Playing:  return "воспроизведение";
        case PlaybackState::Paused:   return "пауза";
        case PlaybackState::Finished: return "завершено";
    }
    return "";
}

std::string formatMs(double ms) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(3) << ms;
    return out.str();
}

}  // namespace

Controller::Controller() : generator_(std::random_device{}()) {
    std::vector<std::string> fontPaths = {"assets/DejaVuSans.ttf"};
#ifdef SORTVIZ_ASSETS_DIR
    fontPaths.push_back(SORTVIZ_ASSETS_DIR "/DejaVuSans.ttf");
#endif
    if (!visualizer_.loadFont(fontPaths)) {
        std::cerr << "Warning: assets/DejaVuSans.ttf not found, text will not be shown\n";
    }

    sorters_.push_back(std::make_unique<BubbleSorter>());
    sorters_.push_back(std::make_unique<QuickSorter>());
    sorters_.push_back(std::make_unique<MergeSorter>());

    layoutButtons();
    newArray();
}


void Controller::selectAlgorithm(std::size_t index) {
    if (index >= sorters_.size()) {
        return;
    }
    algorithm_ = index;
    rebuild();
}

void Controller::setArrayType(ArrayType type) {
    arrayType_ = type;
    newArray();
}

void Controller::changeArraySize(int direction) {
    const long target = static_cast<long>(arraySize_) + direction * static_cast<long>(kSizeStep);
    arraySize_ = static_cast<std::size_t>(
        std::clamp<long>(target, static_cast<long>(ArrayGenerator::kMinSize),
                         static_cast<long>(ArrayGenerator::kMaxSize)));
    newArray();
}

void Controller::newArray() {
    original_ = generator_.generate(arraySize_, arrayType_);
    rebuild();
}

void Controller::startPause() {
    if (playback_->state() == PlaybackState::Playing) {
        playback_->pause();
    } else {
        playback_->start();
    }
}

void Controller::stepForward() { playback_->stepForward(); }

void Controller::stepBackward() { playback_->stepBackward(); }

void Controller::reset() { playback_->reset(); }

void Controller::changeSpeed(int direction) {
    const int speed = playback_->speed();
    const int delta = direction > 0 ? (speed < 10 ? 1 : 5) : (speed <= 10 ? 1 : 5);
    playback_->setSpeed(speed + direction * delta);
}


void Controller::rebuild() {
    const int speed = playback_ ? playback_->speed() : PlaybackController::kDefaultSpeed;
    playback_.reset();

    std::vector<int> work = original_;
    const auto t0 = std::chrono::steady_clock::now();
    sorters_[algorithm_]->sort(work, log_);
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    model_.setArray(original_);
    playback_ = std::make_unique<PlaybackController>(log_, model_);
    playback_->setSpeed(speed);
    playback_->statistics().setElapsedMs(ms);

    const Sorter& sorter = *sorters_[algorithm_];
    descriptionLines_ = wrap(sorter.description(), kWindowWidth - 2.0f * kMargin, kFontSize);
    const Complexity c = sorter.complexity();
    complexityLine_ = "Сложность: лучший случай — " + c.best + ", средний — " + c.average +
                      ", худший — " + c.worst;
}

void Controller::layoutButtons() {
    buttons_.clear();
    labels_.clear();

    float x = kMargin;
    auto addLabel = [&](float y, const std::string& text) {
        labels_.push_back(Label{x, y + 6.0f, text});
        x += visualizer_.textWidth(text, kFontSize) + kGap + 4.0f;
    };
    auto addButton = [&](float y, const std::string& label, Action action, int arg,
                         const std::string& widthSample = std::string()) {
        const std::string& sample = widthSample.empty() ? label : widthSample;
        const float w = visualizer_.textWidth(sample, kFontSize) + 2.0f * kButtonPadding;
        buttons_.push_back(Button{Region{x, y, w, kButtonHeight}, label, action, arg});
        x += w + kGap;
    };

    addLabel(kRowA, "Алгоритм:");
    for (std::size_t i = 0; i < sorters_.size(); ++i) {
        addButton(kRowA, sorters_[i]->name(), Action::SelectAlgorithm, static_cast<int>(i));
    }

    x = kMargin;
    addLabel(kRowB, "Массив:");
    addButton(kRowB, "Случайный", Action::SetType, static_cast<int>(ArrayType::Random));
    addButton(kRowB, "По возрастанию", Action::SetType, static_cast<int>(ArrayType::Ascending));
    addButton(kRowB, "По убыванию", Action::SetType, static_cast<int>(ArrayType::Descending));
    addButton(kRowB, "Почти отсортирован", Action::SetType,
              static_cast<int>(ArrayType::NearlySorted));
    x += 12.0f;
    addLabel(kRowB, "Размер:");
    addButton(kRowB, "-", Action::SizeDown, 0);
    sizeTextX_ = x;
    x += 48.0f;
    addButton(kRowB, "+", Action::SizeUp, 0);

    // Строка 3: управление
    x = kMargin;
    addButton(kRowC, "Старт", Action::StartPause, 0, "Продолжить");
    addButton(kRowC, "Шаг назад", Action::StepBack, 0);
    addButton(kRowC, "Шаг вперёд", Action::StepForward, 0);
    addButton(kRowC, "Сброс", Action::Reset, 0);
    addButton(kRowC, "Новый массив", Action::NewArray, 0);
    x += 12.0f;
    addLabel(kRowC, "Скорость:");
    addButton(kRowC, "-", Action::SpeedDown, 0);
    speedTextX_ = x;
    x += 96.0f;
    addButton(kRowC, "+", Action::SpeedUp, 0);
}

void Controller::onClick(int x, int y) {
    for (const Button& b : buttons_) {
        if (isEnabled(b) && contains(b.rect, x, y)) {
            execute(b);
            return;
        }
    }
}

void Controller::execute(const Button& button) {
    switch (button.action) {
        case Action::SelectAlgorithm: selectAlgorithm(static_cast<std::size_t>(button.arg)); break;
        case Action::SetType:         setArrayType(static_cast<ArrayType>(button.arg)); break;
        case Action::SizeDown:        changeArraySize(-1); break;
        case Action::SizeUp:          changeArraySize(+1); break;
        case Action::StartPause:      startPause(); break;
        case Action::StepBack:        stepBackward(); break;
        case Action::StepForward:     stepForward(); break;
        case Action::Reset:           reset(); break;
        case Action::NewArray:        newArray(); break;
        case Action::SpeedDown:       changeSpeed(-1); break;
        case Action::SpeedUp:         changeSpeed(+1); break;
    }
}

bool Controller::isSelected(const Button& button) const {
    switch (button.action) {
        case Action::SelectAlgorithm: return button.arg == static_cast<int>(algorithm_);
        case Action::SetType:         return button.arg == static_cast<int>(arrayType_);
        default:                      return false;
    }
}

bool Controller::isEnabled(const Button& button) const {
    switch (button.action) {
        case Action::StepBack:    return playback_->position() > 0;
        case Action::StepForward: return playback_->position() < playback_->totalSteps();
        default:                  return true;
    }
}

std::string Controller::labelFor(const Button& button) const {
    if (button.action != Action::StartPause) {
        return button.label;
    }
    switch (playback_->state()) {
        case PlaybackState::Playing:  return "Пауза";
        case PlaybackState::Paused:   return "Продолжить";
        case PlaybackState::Finished: return "Заново";
        case PlaybackState::Idle:     break;
    }
    return "Старт";
}

std::vector<std::string> Controller::wrap(const std::string& text, float maxWidth,
                                          unsigned size) const {
    std::vector<std::string> lines;
    std::string line;
    std::istringstream words(text);
    std::string word;
    while (words >> word) {
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && visualizer_.textWidth(candidate, size) > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}


int Controller::run() {
    sf::RenderWindow window;
    sfcompat::createWindow(window, kWindowWidth, kWindowHeight,
                           "Визуализатор алгоритмов сортировки");

    sf::Clock clock;
    double fpsTimer = 0.0;
    int frames = 0;
    int fps = 0;

    while (window.isOpen()) {
        sfcompat::AppEvent event;
        while (sfcompat::pollEvent(window, event)) {
            switch (event.type) {
                case sfcompat::AppEvent::Type::Closed:
                    window.close();
                    break;
                case sfcompat::AppEvent::Type::MouseClicked:
                    onClick(event.x, event.y);
                    break;
                case sfcompat::AppEvent::Type::KeyPressed:
                    switch (event.key) {
                        case sfcompat::Key::Space:  startPause(); break;
                        case sfcompat::Key::Right:  stepForward(); break;
                        case sfcompat::Key::Left:   stepBackward(); break;
                        case sfcompat::Key::Up:     changeSpeed(+1); break;
                        case sfcompat::Key::Down:   changeSpeed(-1); break;
                        case sfcompat::Key::R:      reset(); break;
                        case sfcompat::Key::N:      newArray(); break;
                        case sfcompat::Key::Num1:   selectAlgorithm(0); break;
                        case sfcompat::Key::Num2:   selectAlgorithm(1); break;
                        case sfcompat::Key::Num3:   selectAlgorithm(2); break;
                        case sfcompat::Key::Escape: window.close(); break;
                        case sfcompat::Key::Other:  break;
                    }
                    break;
            }
        }

        const double dt = clock.restart().asSeconds();
        fpsTimer += dt;
        ++frames;
        if (fpsTimer >= 0.5) {
            fps = static_cast<int>(frames / fpsTimer + 0.5);
            frames = 0;
            fpsTimer = 0.0;
        }

        playback_->update(std::min(dt, 0.25));
        render(window, fps);
    }
    return 0;
}

void Controller::render(sf::RenderWindow& window, int fps) {
    const PlaybackController& pb = *playback_;
    const sf::Color gray(170, 170, 180);

    window.clear(sf::Color(28, 28, 34));

    for (const Label& l : labels_) {
        visualizer_.drawText(window, l.text, l.x, l.y, kFontSize, sf::Color(190, 190, 200));
    }

    const sf::Vector2i mouse = sf::Mouse::getPosition(window);
    for (const Button& b : buttons_) {
        const bool enabled = isEnabled(b);
        const bool hovered = enabled && contains(b.rect, mouse.x, mouse.y);
        visualizer_.drawButton(window, b.rect, labelFor(b), hovered, isSelected(b), enabled,
                               kFontSize);
    }

    visualizer_.drawText(window, std::to_string(arraySize_), sizeTextX_, kRowB + 6.0f, kFontSize);
    visualizer_.drawText(window, std::to_string(pb.speed()) + " шаг/с", speedTextX_,
                         kRowC + 6.0f, kFontSize);
    visualizer_.drawText(window, "FPS: " + std::to_string(fps), kWindowWidth - 100.0f,
                         kRowA + 6.0f, 14, gray);

    visualizer_.draw(window, model_, pb.lastStep(), kBarsRegion);

    // Нижняя панель: описание, сложность, статистика
    float y = 534.0f;
    visualizer_.drawText(window, sorters_[algorithm_]->name(), kMargin, y, 17,
                         sf::Color(120, 170, 240));
    y += 26.0f;
    for (const std::string& line : descriptionLines_) {
        visualizer_.drawText(window, line, kMargin, y, kFontSize);
        y += 20.0f;
    }
    visualizer_.drawText(window, complexityLine_, kMargin, y + 4.0f, kFontSize, gray);
    y += 28.0f;

    visualizer_.drawText(
        window,
        "Шаг: " + std::to_string(pb.position()) + " / " + std::to_string(pb.totalSteps()) +
            "    Сравнений: " + std::to_string(pb.statistics().comparisons()) +
            "    Перестановок: " + std::to_string(pb.statistics().swaps()) +
            "    Время алгоритма: " + formatMs(pb.statistics().elapsedMs()) + " мс" +
            "    Состояние: " + stateName(pb.state()),
        kMargin, y, kFontSize);
    y += 24.0f;

    if (pb.state() == PlaybackState::Finished) {
        visualizer_.drawText(
            window,
            "Сортировка завершена: сравнений " + std::to_string(pb.statistics().comparisons()) +
                ", перестановок " + std::to_string(pb.statistics().swaps()) + ", время " +
                formatMs(pb.statistics().elapsedMs()) + " мс",
            kMargin, y, kFontSize, sf::Color(110, 210, 130));
    }

    visualizer_.drawText(window,
                         "Пробел — старт/пауза   ←/→ — шаг   ↑/↓ — скорость   R — сброс   "
                         "N — новый массив   1/2/3 — алгоритм   Esc — выход",
                         kMargin, 686.0f, 13, sf::Color(130, 130, 140));

    window.display();
}

}  // namespace sortviz