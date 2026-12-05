#pragma once

#include <cstddef>

#include "sortviz/ArrayModel.h"
#include "sortviz/Statistics.h"
#include "sortviz/Step.h"
#include "sortviz/StepLog.h"

namespace sortviz {

enum class PlaybackState { Idle, Playing, Paused, Finished };

class PlaybackController {
public:
    static constexpr int kMinSpeed = 1;
    static constexpr int kMaxSpeed = 100;
    static constexpr int kDefaultSpeed = 20;

    PlaybackController(const StepLog& log, ArrayModel& model);

    void start();
    void pause();
    void resume();
    void stepForward();
    void stepBackward();
    void reset();

    void setSpeed(int stepsPerSecond);
    int speed() const;

    void update(double dtSeconds);

    PlaybackState state() const;
    std::size_t position() const;
    std::size_t totalSteps() const;
    const Step* lastStep() const;

    Statistics& statistics();
    const Statistics& statistics() const;

private:
    void applyForward();
    void applyBackward();

    const StepLog& log_;
    ArrayModel& model_;
    Statistics statistics_;
    PlaybackState state_ = PlaybackState::Idle;
    std::size_t position_ = 0;
    int speed_ = kDefaultSpeed;
    double accumulator_ = 0.0;
};

}  // namespace sortviz