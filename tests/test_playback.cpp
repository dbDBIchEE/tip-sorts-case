#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "sortviz/ArrayModel.h"
#include "sortviz/BubbleSorter.h"
#include "sortviz/PlaybackController.h"
#include "sortviz/Statistics.h"
#include "sortviz/Step.h"
#include "sortviz/StepLog.h"

using namespace sortviz;

static int failures = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::cerr << "FAIL: " #cond " (line " << __LINE__ << ")\n";  \
            ++failures;                                                  \
        }                                                                \
    } while (0)

struct Fixture {
    std::vector<int> original{5, 3, 8, 1, 9, 2, 7};
    StepLog log;
    ArrayModel model;

    Fixture() {
        std::vector<int> work = original;
        BubbleSorter sorter;
        sorter.sort(work, log);
        model.setArray(original);
    }
};

static void countPrefix(const StepLog& log, std::size_t n, std::size_t& cmp, std::size_t& swp) {
    cmp = 0;
    swp = 0;
    for (std::size_t k = 0; k < n; ++k) {
        const Step& s = log.at(k);
        if (s.type == StepType::Compare) {
            ++cmp;
        } else if (s.type == StepType::Swap || s.type == StepType::Write) {
            ++swp;
        }
    }
}

static std::vector<int> replay(const Fixture& f, std::size_t n) {
    ArrayModel m;
    m.setArray(f.original);
    for (std::size_t k = 0; k < n; ++k) {
        m.apply(f.log.at(k));
    }
    return m.current();
}

static void checkStats(const Fixture& f, const PlaybackController& pb) {
    std::size_t cmp = 0;
    std::size_t swp = 0;
    countPrefix(f.log, pb.position(), cmp, swp);
    CHECK(pb.statistics().comparisons() == cmp);
    CHECK(pb.statistics().swaps() == swp);
    CHECK(f.model.current() == replay(f, pb.position()));
}

static void testTimedPlayback() {
    Fixture f;
    PlaybackController pb(f.log, f.model);
    CHECK(pb.totalSteps() > 6);

    pb.setSpeed(4);  // интервал 0.25 с
    pb.start();
    CHECK(pb.state() == PlaybackState::Playing);

    pb.update(0.125);
    CHECK(pb.position() == 0);
    pb.update(0.125);
    CHECK(pb.position() == 1);
    pb.update(0.5);
    CHECK(pb.position() == 3);

    pb.pause();
    CHECK(pb.state() == PlaybackState::Paused);
    pb.update(10.0);
    CHECK(pb.position() == 3);

    pb.resume();
    CHECK(pb.state() == PlaybackState::Playing);
    pb.update(0.25);
    CHECK(pb.position() == 4);
    checkStats(f, pb);
}

static void testStepping() {
    Fixture f;
    PlaybackController pb(f.log, f.model);

    for (int k = 0; k < 5; ++k) {
        pb.stepForward();
    }
    CHECK(pb.position() == 5);
    CHECK(pb.state() == PlaybackState::Paused);
    checkStats(f, pb);

    pb.stepBackward();
    pb.stepBackward();
    CHECK(pb.position() == 3);
    checkStats(f, pb);

    while (pb.position() > 0) {
        pb.stepBackward();
    }
    CHECK(pb.state() == PlaybackState::Idle);
    CHECK(f.model.current() == f.original);
    CHECK(pb.statistics().comparisons() == 0);
    CHECK(pb.statistics().swaps() == 0);
    CHECK(pb.lastStep() == nullptr);
}

static void testRunToEnd() {
    Fixture f;
    PlaybackController pb(f.log, f.model);
    pb.setSpeed(100);
    pb.start();
    pb.update(1e6);

    CHECK(pb.state() == PlaybackState::Finished);
    CHECK(pb.position() == pb.totalSteps());
    std::vector<int> expected = f.original;
    std::sort(expected.begin(), expected.end());
    CHECK(f.model.current() == expected);
    checkStats(f, pb);

    pb.stepBackward();
    CHECK(pb.state() == PlaybackState::Paused);
    CHECK(pb.position() == pb.totalSteps() - 1);
    checkStats(f, pb);

    pb.start();  // из паузы продолжает
    CHECK(pb.state() == PlaybackState::Playing);
    pb.update(1e6);
    CHECK(pb.state() == PlaybackState::Finished);

    pb.start();  // из Finished начинает сначала
    CHECK(pb.state() == PlaybackState::Playing);
    CHECK(pb.position() == 0);
    CHECK(f.model.current() == f.original);
}

static void testReset() {
    Fixture f;
    PlaybackController pb(f.log, f.model);
    pb.stepForward();
    pb.stepForward();
    pb.stepForward();
    pb.reset();

    CHECK(pb.state() == PlaybackState::Idle);
    CHECK(pb.position() == 0);
    CHECK(f.model.current() == f.original);
    CHECK(pb.statistics().comparisons() == 0);
    CHECK(pb.statistics().swaps() == 0);
}

static void testSpeedClamp() {
    Fixture f;
    PlaybackController pb(f.log, f.model);
    pb.setSpeed(0);
    CHECK(pb.speed() == PlaybackController::kMinSpeed);
    pb.setSpeed(1000);
    CHECK(pb.speed() == PlaybackController::kMaxSpeed);
    pb.setSpeed(50);
    CHECK(pb.speed() == 50);
}

static void testEmptyLog() {
    StepLog log;
    ArrayModel m;
    m.setArray({1, 2, 3, 4, 5});
    PlaybackController pb(log, m);
    pb.start();
    CHECK(pb.state() == PlaybackState::Finished);
}

static void testStatistics() {
    Statistics s;
    s.apply(makeCompare(0, 1));
    s.apply(makeSwap(0, 1));
    s.apply(makeWrite(2, 5, 3));
    CHECK(s.comparisons() == 1);
    CHECK(s.swaps() == 2);

    s.undo(makeSwap(0, 1));
    CHECK(s.swaps() == 1);

    s.setElapsedMs(1.5);
    const std::string r = s.report();
    CHECK(r.find("Сравнений: 1") != std::string::npos);
    CHECK(r.find("Перестановок: 1") != std::string::npos);
    CHECK(r.find("1.500") != std::string::npos);

    s.resetCounters();
    CHECK(s.comparisons() == 0 && s.elapsedMs() == 1.5);
}

int main() {
    testTimedPlayback();
    testStepping();
    testRunToEnd();
    testReset();
    testSpeedClamp();
    testEmptyLog();
    testStatistics();

    if (failures == 0) {
        std::cout << "test_playback: OK\n";
        return 0;
    }
    std::cout << "test_playback: " << failures << " failure(s)\n";
    return 1;
}