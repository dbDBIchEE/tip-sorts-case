#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "SfmlCompat.h"
#include "sortviz/ArrayGenerator.h"
#include "sortviz/ArrayModel.h"
#include "sortviz/BubbleSorter.h"
#include "sortviz/MergeSorter.h"
#include "sortviz/PlaybackController.h"
#include "sortviz/QuickSorter.h"
#include "sortviz/Sorter.h"
#include "sortviz/StepLog.h"
#include "sortviz/Visualizer.h"

using namespace sortviz;

namespace {

constexpr std::size_t kArraySize = 50;

class Session {
public:
    Session() : generator_(std::random_device{}()) {
        sorters_.push_back(std::make_unique<BubbleSorter>());
        sorters_.push_back(std::make_unique<QuickSorter>());
        sorters_.push_back(std::make_unique<MergeSorter>());
        newArray();
    }

    void newArray() {
        original_ = generator_.generate(kArraySize, ArrayType::Random);
        rebuild();
    }

    void selectAlgorithm(std::size_t index) {
        if (index < sorters_.size()) {
            current_ = index;
            rebuild();
        }
    }

    PlaybackController& playback() { return *playback_; }
    const ArrayModel& model() const { return model_; }
    const Sorter& sorter() const { return *sorters_[current_]; }

private:
    void rebuild() {
        const int speed = playback_ ? playback_->speed() : PlaybackController::kDefaultSpeed;
        playback_.reset();

        std::vector<int> work = original_;
        const auto t0 = std::chrono::steady_clock::now();
        sorters_[current_]->sort(work, log_);
        const auto t1 = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

        model_.setArray(original_);
        playback_ = std::make_unique<PlaybackController>(log_, model_);
        playback_->setSpeed(speed);
        playback_->statistics().setElapsedMs(ms);
    }

    ArrayGenerator generator_;
    std::vector<std::unique_ptr<Sorter>> sorters_;
    std::size_t current_ = 0;
    std::vector<int> original_;
    StepLog log_;
    ArrayModel model_;
    std::unique_ptr<PlaybackController> playback_;
};

std::string stateName(PlaybackState state) {
    switch (state) {
        case PlaybackState::Idle:     return "ожидание";
        case PlaybackState::Playing:  return "воспроизведение";
        case PlaybackState::Paused:   return "пауза";
        case PlaybackState::Finished: return "завершено";
    }
    return "";
}

void handleKey(sfcompat::Key key, Session& session, sf::RenderWindow& window) {
    PlaybackController& pb = session.playback();
    switch (key) {
        case sfcompat::Key::Space:
            if (pb.state() == PlaybackState::Playing) {
                pb.pause();
            } else {
                pb.start();
            }
            break;
        case sfcompat::Key::Right: pb.stepForward(); break;
        case sfcompat::Key::Left:  pb.stepBackward(); break;
        case sfcompat::Key::Up:
            pb.setSpeed(pb.speed() + (pb.speed() < 10 ? 1 : 5));
            break;
        case sfcompat::Key::Down:
            pb.setSpeed(pb.speed() - (pb.speed() <= 10 ? 1 : 5));
            break;
        case sfcompat::Key::R:    pb.reset(); break;
        case sfcompat::Key::N:    session.newArray(); break;
        case sfcompat::Key::Num1: session.selectAlgorithm(0); break;
        case sfcompat::Key::Num2: session.selectAlgorithm(1); break;
        case sfcompat::Key::Num3: session.selectAlgorithm(2); break;
        case sfcompat::Key::Escape: window.close(); break;
        case sfcompat::Key::Other: break;
    }
}

}  // namespace

int main() {
    Visualizer visualizer;
    const std::vector<std::string> fontPaths = {
        "assets/DejaVuSans.ttf",
#ifdef SORTVIZ_ASSETS_DIR
        SORTVIZ_ASSETS_DIR "/DejaVuSans.ttf",
#endif
    };
    if (!visualizer.loadFont(fontPaths)) {
        std::cerr << "Warning: assets/DejaVuSans.ttf not found, text will not be shown\n";
    }

    sf::RenderWindow window;
    sfcompat::createWindow(window, 1000, 600, "Визуализатор алгоритмов сортировки");

    Session session;
    const Region region{20.0f, 140.0f, 960.0f, 440.0f};

    sf::Clock clock;
    double fpsTimer = 0.0;
    int frames = 0;
    int fps = 0;

    while (window.isOpen()) {
        sfcompat::AppEvent event;
        while (sfcompat::pollEvent(window, event)) {
            if (event.type == sfcompat::AppEvent::Type::Closed) {
                window.close();
            } else {
                handleKey(event.key, session, window);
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

        PlaybackController& pb = session.playback();
        pb.update(std::min(dt, 0.25));

        window.clear(sf::Color(28, 28, 34));
        visualizer.draw(window, session.model(), pb.lastStep(), region);

        std::ostringstream ms;
        ms << std::fixed << std::setprecision(3) << pb.statistics().elapsedMs();

        visualizer.drawText(window, session.sorter().name() + " — " + stateName(pb.state()),
                            20.0f, 10.0f, 20);
        visualizer.drawText(window,
                            "Шаг: " + std::to_string(pb.position()) + " / " +
                                std::to_string(pb.totalSteps()) +
                                "    Сравнений: " + std::to_string(pb.statistics().comparisons()) +
                                "    Перестановок: " + std::to_string(pb.statistics().swaps()) +
                                "    Время алгоритма: " + ms.str() + " мс",
                            20.0f, 40.0f, 16);
        visualizer.drawText(window,
                            "Скорость: " + std::to_string(pb.speed()) + " шаг/с    Элементов: " +
                                std::to_string(session.model().size()) +
                                "    FPS: " + std::to_string(fps),
                            20.0f, 64.0f, 16);
        visualizer.drawText(window,
                            "Пробел — старт/пауза   ←/→ — шаг   ↑/↓ — скорость   R — сброс   "
                            "N — новый массив   1/2/3 — алгоритм   Esc — выход",
                            20.0f, 100.0f, 14, sf::Color(170, 170, 180));

        window.display();
    }
    return 0;
}