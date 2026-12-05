#include <chrono>
#include <iostream>
#include <vector>

#include "sortviz/ArrayGenerator.h"
#include "sortviz/ArrayModel.h"
#include "sortviz/BubbleSorter.h"
#include "sortviz/MergeSorter.h"
#include "sortviz/PlaybackController.h"
#include "sortviz/QuickSorter.h"
#include "sortviz/Sorter.h"
#include "sortviz/StepLog.h"

using namespace sortviz;

static void printArray(const char* title, const std::vector<int>& a) {
    std::cout << title;
    for (int v : a) {
        std::cout << ' ' << v;
    }
    std::cout << '\n';
}

static void run(Sorter& sorter, const std::vector<int>& original) {
    std::vector<int> work = original;
    StepLog log;

    const auto t0 = std::chrono::steady_clock::now();
    sorter.sort(work, log);
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    ArrayModel model;
    model.setArray(original);
    PlaybackController playback(log, model);
    playback.statistics().setElapsedMs(ms);
    playback.setSpeed(PlaybackController::kMaxSpeed);

    playback.start();
    while (playback.state() == PlaybackState::Playing) {
        playback.update(0.01);
    }

    std::cout << "---- " << sorter.name() << " ----n";
    std::cout << "Шагов в журнале: " << playback.totalSteps() << "\n";
    std::cout << playback.statistics().report() << "\n";
    printArray("Результат:", model.current());
    std::cout << '\n';
}

int main() {
    ArrayGenerator generator(42);
    const std::vector<int> original = generator.generate(10, ArrayType::Random);
    printArray("Исходный массив:", original);
    std::cout << '\n';

    BubbleSorter bubble;
    QuickSorter quick;
    MergeSorter merge;
    run(bubble, original);
    run(quick, original);
    run(merge, original);
    return 0;
}