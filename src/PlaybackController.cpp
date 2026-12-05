#include "sortviz/PlaybackController.h"

#include <algorithm>

namespace sortviz {

PlaybackController::PlaybackController(const StepLog& log, ArrayModel& model)
    : log_(log), model_(model) {}

void PlaybackController::start() {
    if (log_.empty()) {
        state_ = PlaybackState::Finished;
        return;
    }
    if (state_ == PlaybackState::Finished) {
        reset();
    }
    if (state_ == PlaybackState::Idle || state_ == PlaybackState::Paused) {
        state_ = PlaybackState::Playing;
        accumulator_ = 0.0;
    }
}

void PlaybackController::pause() {
    if (state_ == PlaybackState::Playing) {
        state_ = PlaybackState::Paused;
    }
}

void PlaybackController::resume() {
    if (state_ == PlaybackState::Paused) {
        state_ = PlaybackState::Playing;
        accumulator_ = 0.0;
    }
}

void PlaybackController::stepForward() {
    if (position_ >= log_.size()) {
        return;
    }
    applyForward();
    accumulator_ = 0.0;
    state_ = (position_ == log_.size()) ? PlaybackState::Finished : PlaybackState::Paused;
}

void PlaybackController::stepBackward() {
    if (position_ == 0) {
        return;
    }
    applyBackward();
    accumulator_ = 0.0;
    state_ = (position_ == 0) ? PlaybackState::Idle : PlaybackState::Paused;
}

void PlaybackController::reset() {
    model_.reset();
    statistics_.resetCounters();
    position_ = 0;
    accumulator_ = 0.0;
    state_ = PlaybackState::Idle;
}

void PlaybackController::setSpeed(int stepsPerSecond) {
    speed_ = std::clamp(stepsPerSecond, kMinSpeed, kMaxSpeed);
}

int PlaybackController::speed() const { return speed_; }

void PlaybackController::update(double dtSeconds) {
    if (state_ != PlaybackState::Playing || dtSeconds <= 0.0) {
        return;
    }
    accumulator_ += dtSeconds;
    const double interval = 1.0 / static_cast<double>(speed_);
    while (accumulator_ >= interval && position_ < log_.size()) {
        applyForward();
        accumulator_ -= interval;
    }
    if (position_ == log_.size()) {
        state_ = PlaybackState::Finished;
        accumulator_ = 0.0;
    }
}

PlaybackState PlaybackController::state() const { return state_; }

std::size_t PlaybackController::position() const { return position_; }

std::size_t PlaybackController::totalSteps() const { return log_.size(); }

const Step* PlaybackController::lastStep() const {
    return position_ == 0 ? nullptr : &log_.at(position_ - 1);
}

Statistics& PlaybackController::statistics() { return statistics_; }

const Statistics& PlaybackController::statistics() const { return statistics_; }

void PlaybackController::applyForward() {
    const Step& step = log_.at(position_);
    model_.apply(step);
    statistics_.apply(step);
    ++position_;
}

void PlaybackController::applyBackward() {
    --position_;
    const Step& step = log_.at(position_);
    model_.undo(step);
    statistics_.undo(step);
}

}  // namespace sortviz