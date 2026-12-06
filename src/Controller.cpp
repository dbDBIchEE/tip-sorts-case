#include "sortviz/Controller.h"

#include <algorithm>
#include <chrono>
#include <cmath>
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
constexpr float kRowD = 132.0f;
constexpr std::size_t kSizeStep = 5;
constexpr std::size_t kMaxInputChars = 2000;

constexpr float kLaneWidth = (kWindowWidth - 3.0f * kMargin) / 2.0f;
const Region kSingleBars{kMargin, 140.0f, kWindowWidth - 2.0f * kMargin, 380.0f};
const Region kLeftBars{kMargin, 176.0f, kLaneWidth, 344.0f};
const Region kRightBars{2.0f * kMargin + kLaneWidth, 176.0f, kLaneWidth, 344.0f};

const Region kPanelRegion{kMargin, 180.0f, kWindowWidth - 2.0f * kMargin, 190.0f};
const Region kFieldRegion{kMargin + 16.0f, 230.0f, kWindowWidth - 2.0f * kMargin - 32.0f, 36.0f};
constexpr float kPanelButtonsY = 302.0f;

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

int compareValues(double a, double b, double eps) {
    if (std::fabs(a - b) < eps) {
        return 0;
    }
    return a < b ? -1 : 1;
}

std::string sanitize(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        if (c >= 32 && c < 127) {
            out.push_back(static_cast<char>(c));
        } else if (c == '\n' || c == '\r' || c == '\t') {
            out.push_back(' ');
        } else {
            out.push_back('?');
        }
    }
    return out;
}

float largeScale() {
    unsigned width = 0;
    unsigned height = 0;
    sfcompat::desktopSize(width, height);
    const float byHeight = 0.88f * static_cast<float>(height) / static_cast<float>(kWindowHeight);
    const float byWidth = 0.95f * static_cast<float>(width) / static_cast<float>(kWindowWidth);
    return std::clamp(std::min(byHeight, byWidth), 1.0f, 1.6f);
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

    lanes_[0].algorithm = 0;
    lanes_[1].algorithm = 1;

    layoutButtons();
    newArray();
}

std::size_t Controller::laneCount() const { return compareMode_ ? 2 : 1; }

Region Controller::barsRegion(std::size_t lane) const {
    if (!compareMode_) {
        return kSingleBars;
    }
    return lane == 0 ? kLeftBars : kRightBars;
}

bool Controller::anyLaneIn(PlaybackState state) const {
    for (std::size_t i = 0; i < laneCount(); ++i) {
        if (lanes_[i].playback->state() == state) {
            return true;
        }
    }
    return false;
}

bool Controller::allLanesIn(PlaybackState state) const {
    for (std::size_t i = 0; i < laneCount(); ++i) {
        if (lanes_[i].playback->state() != state) {
            return false;
        }
    }
    return true;
}

void Controller::selectAlgorithm(std::size_t index) {
    if (index >= sorters_.size()) {
        return;
    }
    lanes_[0].algorithm = index;
    rebuild();
}

void Controller::selectRightAlgorithm(std::size_t index) {
    if (index >= sorters_.size()) {
        return;
    }
    lanes_[1].algorithm = index;
    rebuild();
}

void Controller::toggleCompare() {
    compareMode_ = !compareMode_;
    if (compareMode_ && lanes_[1].algorithm == lanes_[0].algorithm) {
        lanes_[1].algorithm = (lanes_[0].algorithm + 1) % sorters_.size();
    }
    rebuild();
}

void Controller::toggleLarge() {
    large_ = !large_;
    visualizer_.setLarge(large_, large_ ? largeScale() : 1.0f);
    layoutButtons();
    windowDirty_ = true;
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
    customArray_ = false;
    original_ = generator_.generate(arraySize_, arrayType_);
    rebuild();
}

void Controller::startPause() {
    if (anyLaneIn(PlaybackState::Playing)) {
        for (std::size_t i = 0; i < laneCount(); ++i) {
            lanes_[i].playback->pause();
        }
    } else if (allLanesIn(PlaybackState::Finished)) {
        for (std::size_t i = 0; i < laneCount(); ++i) {
            lanes_[i].playback->start();
        }
    } else {
        for (std::size_t i = 0; i < laneCount(); ++i) {
            if (lanes_[i].playback->state() != PlaybackState::Finished) {
                lanes_[i].playback->start();
            }
        }
    }
}

void Controller::stepForward() {
    for (std::size_t i = 0; i < laneCount(); ++i) {
        lanes_[i].playback->stepForward();
    }
}

void Controller::stepBackward() {
    for (std::size_t i = 0; i < laneCount(); ++i) {
        lanes_[i].playback->stepBackward();
    }
}

void Controller::reset() {
    for (std::size_t i = 0; i < laneCount(); ++i) {
        lanes_[i].playback->reset();
    }
}

void Controller::changeSpeed(int direction) {
    const int speed = lanes_[0].playback->speed();
    const int delta = direction > 0 ? (speed < 10 ? 1 : 5) : (speed <= 10 ? 1 : 5);
    const int next = speed + direction * delta;
    for (std::size_t i = 0; i < laneCount(); ++i) {
        lanes_[i].playback->setSpeed(next);
    }
}

void Controller::openInput() {
    for (std::size_t i = 0; i < laneCount(); ++i) {
        lanes_[i].playback->pause();
    }
    inputMode_ = true;
    inputText_.clear();
    inputError_.clear();
}

void Controller::applyInput() {
    const ArrayGenerator::ParseResult parsed = ArrayGenerator::parse(inputText_);
    if (!parsed.ok) {
        inputError_ = parsed.error;
        return;
    }
    original_ = parsed.values;
    arraySize_ = parsed.values.size();
    customArray_ = true;
    inputMode_ = false;
    inputError_.clear();
    rebuild();
}

void Controller::cancelInput() {
    inputMode_ = false;
    inputError_.clear();
}

void Controller::rebuild() {
    const int speed = lanes_[0].playback ? lanes_[0].playback->speed()
                                         : PlaybackController::kDefaultSpeed;
    for (Lane& lane : lanes_) {
        lane.playback.reset();
    }

    for (std::size_t i = 0; i < laneCount(); ++i) {
        Lane& lane = lanes_[i];
        Sorter& sorter = *sorters_[lane.algorithm];

        std::vector<int> work = original_;
        const auto t0 = std::chrono::steady_clock::now();
        sorter.sort(work, lane.log);
        const auto t1 = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

        lane.model.setArray(original_);
        lane.playback = std::make_unique<PlaybackController>(lane.log, lane.model);
        lane.playback->setSpeed(speed);
        lane.playback->statistics().setElapsedMs(ms);

        lane.descriptionLines = wrap(sorter.description(), kWindowWidth - 2.0f * kMargin,
                                     kFontSize);
        const Complexity c = sorter.complexity();
        lane.complexityLine = "Сложность: лучший случай — " + c.best + ", средний — " +
                              c.average + ", худший — " + c.worst;
    }
}

void Controller::layoutButtons() {
    buttons_.clear();
    rightButtons_.clear();
    inputButtons_.clear();
    labels_.clear();

    std::vector<Button>* target = &buttons_;
    float x = kMargin;
    auto addLabel = [&](float y, const std::string& text,
                        Visibility visibility = Visibility::Always) {
        labels_.push_back(Label{x, y + 6.0f, text, visibility});
        x += visualizer_.textWidth(text, kFontSize) + kGap + 4.0f;
    };
    auto addButton = [&](float y, const std::string& label, Action action, int arg,
                         const std::string& widthSample = std::string()) {
        const std::string& sample = widthSample.empty() ? label : widthSample;
        const float w = visualizer_.textWidth(sample, kFontSize) + 2.0f * kButtonPadding;
        target->push_back(Button{Region{x, y, w, kButtonHeight}, label, action, arg});
        x += w + kGap;
    };

    addLabel(kRowA, "Алгоритм:", Visibility::SingleOnly);
    const float algorithmX = x;
    labels_.push_back(Label{kMargin, kRowA + 6.0f, "Слева:", Visibility::CompareOnly});
    for (std::size_t i = 0; i < sorters_.size(); ++i) {
        addButton(kRowA, sorters_[i]->name(), Action::SelectAlgorithm, static_cast<int>(i));
    }
    x += 12.0f;
    addButton(kRowA, "Сравнение: выкл", Action::ToggleCompare, 0);
    addButton(kRowA, "Крупный режим", Action::ToggleLarge, 0);

    target = &rightButtons_;
    labels_.push_back(Label{kMargin, kRowD + 6.0f, "Справа:", Visibility::CompareOnly});
    x = algorithmX;
    for (std::size_t i = 0; i < sorters_.size(); ++i) {
        addButton(kRowD, sorters_[i]->name(), Action::SelectRightAlgorithm,
                  static_cast<int>(i));
    }
    target = &buttons_;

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

    x = kMargin;
    addButton(kRowC, "Старт", Action::StartPause, 0, "Продолжить");
    addButton(kRowC, "Шаг назад", Action::StepBack, 0);
    addButton(kRowC, "Шаг вперёд", Action::StepForward, 0);
    addButton(kRowC, "Сброс", Action::Reset, 0);
    addButton(kRowC, "Новый массив", Action::NewArray, 0);
    addButton(kRowC, "Свой массив", Action::OpenInput, 0);
    x += 12.0f;
    addLabel(kRowC, "Скорость:");
    addButton(kRowC, "-", Action::SpeedDown, 0);
    speedTextX_ = x;
    x += 96.0f;
    addButton(kRowC, "+", Action::SpeedUp, 0);

    target = &inputButtons_;
    x = kPanelRegion.x + 16.0f;
    addButton(kPanelButtonsY, "Применить", Action::ApplyInput, 0);
    addButton(kPanelButtonsY, "Отмена", Action::CancelInput, 0);
}

bool Controller::clickIn(const std::vector<Button>& list, int x, int y) {
    for (const Button& b : list) {
        if (isEnabled(b) && contains(b.rect, x, y)) {
            execute(b);
            return true;
        }
    }
    return false;
}

void Controller::onClick(int x, int y) {
    if (inputMode_) {
        clickIn(inputButtons_, x, y);
        return;
    }
    if (clickIn(buttons_, x, y)) {
        return;
    }
    if (compareMode_) {
        clickIn(rightButtons_, x, y);
    }
}

void Controller::execute(const Button& button) {
    switch (button.action) {
        case Action::SelectAlgorithm:
            selectAlgorithm(static_cast<std::size_t>(button.arg));
            break;
        case Action::SelectRightAlgorithm:
            selectRightAlgorithm(static_cast<std::size_t>(button.arg));
            break;
        case Action::ToggleCompare:   toggleCompare(); break;
        case Action::ToggleLarge:     toggleLarge(); break;
        case Action::SetType:         setArrayType(static_cast<ArrayType>(button.arg)); break;
        case Action::SizeDown:        changeArraySize(-1); break;
        case Action::SizeUp:          changeArraySize(+1); break;
        case Action::StartPause:      startPause(); break;
        case Action::StepBack:        stepBackward(); break;
        case Action::StepForward:     stepForward(); break;
        case Action::Reset:           reset(); break;
        case Action::NewArray:        newArray(); break;
        case Action::OpenInput:       openInput(); break;
        case Action::SpeedDown:       changeSpeed(-1); break;
        case Action::SpeedUp:         changeSpeed(+1); break;
        case Action::ApplyInput:      applyInput(); break;
        case Action::CancelInput:     cancelInput(); break;
    }
}

bool Controller::isSelected(const Button& button) const {
    switch (button.action) {
        case Action::SelectAlgorithm:
            return button.arg == static_cast<int>(lanes_[0].algorithm);
        case Action::SelectRightAlgorithm:
            return button.arg == static_cast<int>(lanes_[1].algorithm);
        case Action::ToggleCompare:
            return compareMode_;
        case Action::ToggleLarge:
            return large_;
        case Action::SetType:
            return !customArray_ && button.arg == static_cast<int>(arrayType_);
        default:
            return false;
    }
}

bool Controller::isEnabled(const Button& button) const {
    switch (button.action) {
        case Action::StepBack:
            for (std::size_t i = 0; i < laneCount(); ++i) {
                if (lanes_[i].playback->position() > 0) {
                    return true;
                }
            }
            return false;
        case Action::StepForward:
            for (std::size_t i = 0; i < laneCount(); ++i) {
                if (lanes_[i].playback->position() < lanes_[i].playback->totalSteps()) {
                    return true;
                }
            }
            return false;
        default:
            return true;
    }
}

std::string Controller::labelFor(const Button& button) const {
    if (button.action == Action::ToggleCompare) {
        return compareMode_ ? "Сравнение: вкл" : "Сравнение: выкл";
    }
    if (button.action != Action::StartPause) {
        return button.label;
    }
    if (anyLaneIn(PlaybackState::Playing)) {
        return "Пауза";
    }
    if (allLanesIn(PlaybackState::Finished)) {
        return "Заново";
    }
    if (anyLaneIn(PlaybackState::Paused)) {
        return "Продолжить";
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

void Controller::handleText(unsigned code) {
    if (!inputMode_) {
        return;
    }
    if (code == 8 || code == 127) {
        if (!inputText_.empty()) {
            inputText_.pop_back();
        }
        inputError_.clear();
    } else if (code == 13 || code == 10) {
        applyInput();
    } else if (code >= 32 && code < 127 && inputText_.size() < kMaxInputChars) {
        inputText_.push_back(static_cast<char>(code));
        inputError_.clear();
    }
}

void Controller::pasteText() {
    if (!inputMode_) {
        return;
    }
    inputText_ += sanitize(sfcompat::clipboardText());
    if (inputText_.size() > kMaxInputChars) {
        inputText_.resize(kMaxInputChars);
    }
    inputError_.clear();
}

int Controller::run() {
    const std::string title = "Визуализатор алгоритмов сортировки";
    auto openWindow = [&](sf::RenderWindow& target) {
        const float scale = visualizer_.scale();
        sfcompat::createWindow(target,
                               static_cast<unsigned>(std::lround(kWindowWidth * scale)),
                               static_cast<unsigned>(std::lround(kWindowHeight * scale)), title);
    };

    sf::RenderWindow window;
    openWindow(window);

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
                case sfcompat::AppEvent::Type::MouseClicked: {
                    const float scale = visualizer_.scale();
                    onClick(static_cast<int>(static_cast<float>(event.x) / scale),
                            static_cast<int>(static_cast<float>(event.y) / scale));
                    break;
                }
                case sfcompat::AppEvent::Type::TextEntered:
                    handleText(event.text);
                    break;
                case sfcompat::AppEvent::Type::KeyPressed:
                    if (inputMode_) {
                        if (event.key == sfcompat::Key::Escape) {
                            cancelInput();
                        } else if (event.key == sfcompat::Key::V && event.ctrl) {
                            pasteText();
                        }
                        break;
                    }
                    switch (event.key) {
                        case sfcompat::Key::Space:  startPause(); break;
                        case sfcompat::Key::Right:  stepForward(); break;
                        case sfcompat::Key::Left:   stepBackward(); break;
                        case sfcompat::Key::Up:     changeSpeed(+1); break;
                        case sfcompat::Key::Down:   changeSpeed(-1); break;
                        case sfcompat::Key::R:      reset(); break;
                        case sfcompat::Key::N:      newArray(); break;
                        case sfcompat::Key::C:      toggleCompare(); break;
                        case sfcompat::Key::L:      toggleLarge(); break;
                        case sfcompat::Key::Num1:   selectAlgorithm(0); break;
                        case sfcompat::Key::Num2:   selectAlgorithm(1); break;
                        case sfcompat::Key::Num3:   selectAlgorithm(2); break;
                        case sfcompat::Key::Escape: window.close(); break;
                        case sfcompat::Key::V:      break;
                        case sfcompat::Key::Other:  break;
                    }
                    break;
            }
        }

        if (windowDirty_) {
            windowDirty_ = false;
            openWindow(window);
            clock.restart();
        }

        const double dt = clock.restart().asSeconds();
        uiTime_ += dt;
        fpsTimer += dt;
        ++frames;
        if (fpsTimer >= 0.5) {
            fps = static_cast<int>(frames / fpsTimer + 0.5);
            frames = 0;
            fpsTimer = 0.0;
        }

        for (std::size_t i = 0; i < laneCount(); ++i) {
            lanes_[i].playback->update(std::min(dt, 0.25));
        }
        render(window, fps);
    }
    return 0;
}

void Controller::render(sf::RenderWindow& window, int fps) {
    const Palette& p = visualizer_.palette();
    const float scale = visualizer_.scale();
    const sf::Vector2i pixel = sf::Mouse::getPosition(window);
    const int mouseX = static_cast<int>(static_cast<float>(pixel.x) / scale);
    const int mouseY = static_cast<int>(static_cast<float>(pixel.y) / scale);

    window.clear(p.background);

    for (const Label& l : labels_) {
        if ((l.visibility == Visibility::SingleOnly && compareMode_) ||
            (l.visibility == Visibility::CompareOnly && !compareMode_)) {
            continue;
        }
        visualizer_.drawText(window, l.text, l.x, l.y, kFontSize, p.text);
    }

    auto drawList = [&](const std::vector<Button>& list) {
        for (const Button& b : list) {
            const bool enabled = !inputMode_ && isEnabled(b);
            const bool hovered = enabled && contains(b.rect, mouseX, mouseY);
            visualizer_.drawButton(window, b.rect, labelFor(b), hovered, isSelected(b), enabled,
                                   kFontSize);
        }
    };
    drawList(buttons_);
    if (compareMode_) {
        drawList(rightButtons_);
    }

    visualizer_.drawText(window, std::to_string(arraySize_), sizeTextX_, kRowB + 6.0f, kFontSize,
                         p.text);
    visualizer_.drawText(window, std::to_string(lanes_[0].playback->speed()) + " шаг/с",
                         speedTextX_, kRowC + 6.0f, kFontSize, p.text);

    for (std::size_t i = 0; i < laneCount(); ++i) {
        visualizer_.draw(window, lanes_[i].model, lanes_[i].playback->lastStep(), barsRegion(i));
    }

    if (compareMode_) {
        drawCompareInfo(window);
    } else {
        drawSingleInfo(window);
    }

    const float hintY = compareMode_ ? 692.0f : 686.0f;
    visualizer_.drawText(window,
                         "Пробел — старт/пауза   ←/→ — шаг   ↑/↓ — скорость   R — сброс   "
                         "N — новый массив   1/2/3 — алгоритм   C — сравнение   L — крупный   "
                         "Esc — выход",
                         kMargin, hintY, 13, p.textMuted);
    visualizer_.drawText(window, "FPS: " + std::to_string(fps), kWindowWidth - 80.0f, hintY, 13,
                         p.textMuted);

    if (inputMode_) {
        visualizer_.drawBox(window, kPanelRegion, p.panel);
        visualizer_.drawText(
            window,
            "Ввод массива: от 5 до 200 целых чисел от 1 до 1000 через пробел или запятую",
            kPanelRegion.x + 16.0f, kPanelRegion.y + 12.0f, 16, p.text);

        visualizer_.drawBox(window, kFieldRegion, p.field);
        std::string shown = inputText_;
        if (shown.size() > 100) {
            shown = "…" + shown.substr(shown.size() - 100);
        }
        const bool caret = (static_cast<int>(uiTime_ * 2.0) % 2) == 0;
        visualizer_.drawText(window, shown + (caret ? "|" : ""), kFieldRegion.x + 8.0f,
                             kFieldRegion.y + 8.0f, kFontSize, p.text);

        if (!inputError_.empty()) {
            visualizer_.drawText(window, inputError_, kFieldRegion.x, kFieldRegion.y + 46.0f,
                                 kFontSize, p.error);
        }

        for (const Button& b : inputButtons_) {
            const bool hovered = contains(b.rect, mouseX, mouseY);
            visualizer_.drawButton(window, b.rect, b.label, hovered, false, true, kFontSize);
        }
        visualizer_.drawText(window,
                             "Enter — применить, Esc — отмена, Ctrl+V — вставить из буфера обмена",
                             kPanelRegion.x + 16.0f, kPanelRegion.y + 160.0f, 13, p.textMuted);
    }

    window.display();
}

void Controller::drawSingleInfo(sf::RenderWindow& window) {
    const Palette& p = visualizer_.palette();
    const Lane& lane = lanes_[0];
    const PlaybackController& pb = *lane.playback;

    float y = 534.0f;
    visualizer_.drawText(window, sorters_[lane.algorithm]->name(), kMargin, y, 17, p.accent);
    y += 26.0f;
    for (const std::string& line : lane.descriptionLines) {
        visualizer_.drawText(window, line, kMargin, y, kFontSize, p.text);
        y += 20.0f;
    }
    visualizer_.drawText(window, lane.complexityLine, kMargin, y + 4.0f, kFontSize, p.textMuted);
    y += 28.0f;

    visualizer_.drawText(
        window,
        "Шаг: " + std::to_string(pb.position()) + " / " + std::to_string(pb.totalSteps()) +
            "    Сравнений: " + std::to_string(pb.statistics().comparisons()) +
            "    Перестановок: " + std::to_string(pb.statistics().swaps()) +
            "    Время алгоритма: " + formatMs(pb.statistics().elapsedMs()) + " мс" +
            "    Состояние: " + stateName(pb.state()),
        kMargin, y, kFontSize, p.text);
    y += 24.0f;

    if (pb.state() == PlaybackState::Finished) {
        visualizer_.drawText(
            window,
            "Сортировка завершена: сравнений " + std::to_string(pb.statistics().comparisons()) +
                ", перестановок " + std::to_string(pb.statistics().swaps()) + ", время " +
                formatMs(pb.statistics().elapsedMs()) + " мс",
            kMargin, y, kFontSize, p.good);
    }
}

void Controller::drawCompareInfo(sf::RenderWindow& window) {
    const Palette& p = visualizer_.palette();
    for (std::size_t i = 0; i < 2; ++i) {
        const Lane& lane = lanes_[i];
        const PlaybackController& pb = *lane.playback;
        const float x = barsRegion(i).x;

        visualizer_.drawText(window, sorters_[lane.algorithm]->name(), x, 530.0f, 17, p.accent);
        visualizer_.drawText(window,
                             "Шаг: " + std::to_string(pb.position()) + " / " +
                                 std::to_string(pb.totalSteps()) +
                                 "    Состояние: " + stateName(pb.state()),
                             x, 554.0f, kFontSize, p.text);
        visualizer_.drawText(window,
                             "Сравнений: " + std::to_string(pb.statistics().comparisons()) +
                                 "  Перестановок: " + std::to_string(pb.statistics().swaps()) +
                                 "  Время: " + formatMs(pb.statistics().elapsedMs()) + " мс",
                             x, 576.0f, kFontSize, p.text);
    }

    if (allLanesIn(PlaybackState::Finished)) {
        drawCompareTable(window);
    }
}

void Controller::drawCompareTable(sf::RenderWindow& window) {
    const Palette& p = visualizer_.palette();
    const Statistics& a = lanes_[0].playback->statistics();
    const Statistics& b = lanes_[1].playback->statistics();

    const float x0 = kMargin;
    const float x1 = 230.0f;
    const float x2 = 560.0f;
    const float x3 = 900.0f;
    const float y0 = 602.0f;

    visualizer_.drawBox(window, Region{kMargin, y0, kWindowWidth - 2.0f * kMargin, 22.0f},
                        p.panel);
    visualizer_.drawText(window, "Показатель", x0 + 6.0f, y0 + 2.0f, kFontSize, p.accent);
    visualizer_.drawText(window, sorters_[lanes_[0].algorithm]->name(), x1, y0 + 2.0f, kFontSize,
                         p.accent);
    visualizer_.drawText(window, sorters_[lanes_[1].algorithm]->name(), x2, y0 + 2.0f, kFontSize,
                         p.accent);
    visualizer_.drawText(window, "Меньше у", x3, y0 + 2.0f, kFontSize, p.accent);

    auto row = [&](int index, const std::string& title, const std::string& left,
                   const std::string& right, int better) {
        const float y = y0 + 26.0f + 22.0f * static_cast<float>(index);
        visualizer_.drawText(window, title, x0 + 6.0f, y, kFontSize, p.text);
        visualizer_.drawText(window, left, x1, y, kFontSize, better < 0 ? p.good : p.text);
        visualizer_.drawText(window, right, x2, y, kFontSize, better > 0 ? p.good : p.text);
        visualizer_.drawText(window, better < 0 ? "слева" : (better > 0 ? "справа" : "поровну"),
                             x3, y, kFontSize, p.text);
    };

    row(0, "Сравнения", std::to_string(a.comparisons()), std::to_string(b.comparisons()),
        compareValues(static_cast<double>(a.comparisons()),
                      static_cast<double>(b.comparisons()), 0.5));
    row(1, "Перестановки", std::to_string(a.swaps()), std::to_string(b.swaps()),
        compareValues(static_cast<double>(a.swaps()), static_cast<double>(b.swaps()), 0.5));
    row(2, "Время, мс", formatMs(a.elapsedMs()), formatMs(b.elapsedMs()),
        compareValues(a.elapsedMs(), b.elapsedMs(), 0.0005));
}

}  // namespace sortviz