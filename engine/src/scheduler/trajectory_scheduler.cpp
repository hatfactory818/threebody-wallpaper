#include "threebody/scheduler.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>

namespace threebody {

TrajectoryScheduler::TrajectoryScheduler(BodyState initial_state, double segment_duration,
                                         double playback_speed)
    : initial_state_(initial_state), segment_duration_(segment_duration),
      playback_speed_(playback_speed) {
    auto initial = std::make_shared<TrajectorySegment>();
    initial->samples.push_back({0.0, initial_state_});
    current_ = initial;
}

TrajectoryScheduler::~TrajectoryScheduler() {
    stop();
}

CachedTrajectory TrajectoryScheduler::snapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return {current_, next_};
}

void TrajectoryScheduler::start() {
    if (running_.exchange(true)) return;
    stop_requested_ = false;
    worker_ = std::thread(&TrajectoryScheduler::worker_loop, this);
}

void TrajectoryScheduler::stop() {
    stop_requested_ = true;
    running_ = false;
    if (worker_.joinable()) worker_.join();
}

void TrajectoryScheduler::set_paused(bool paused) {
    paused_ = paused;
}

bool TrajectoryScheduler::is_paused() const {
    return paused_.load();
}

bool TrajectoryScheduler::precompute_segment(Simulator& simulator, bool publish_as_current) {
    constexpr double chunk_duration = 30.0;
    auto accumulated = std::make_shared<TrajectorySegment>();
    accumulated->start_time = simulator.time();
    accumulated->end_time = simulator.time();
    accumulated->samples.push_back({simulator.time(), simulator.state()});

    while (simulator.time() < accumulated->start_time + segment_duration_ && running_) {
        const double chunk = std::min(
            chunk_duration, accumulated->start_time + segment_duration_ - simulator.time());
        TrajectorySegment part = simulator.integrate_segment(
            chunk, 1.0 / trajectory_sample_rate_hz, &stop_requested_);
        if (!running_) return false;
        if (!simulator.last_integral_valid()) {
            std::cerr << "Trajectory integrator failed near t=" << simulator.time() << '\n';
            running_ = false;
            return false;
        }
        if (part.end_time <= accumulated->end_time) {
            std::cerr << "Trajectory integrator made no progress near t="
                      << simulator.time() << " (segment end " << part.end_time
                      << ", prior end " << accumulated->end_time << ")\n";
            running_ = false;
            return false;
        }

        accumulated->samples.insert(accumulated->samples.end(),
            part.samples.begin() + 1, part.samples.end());
        accumulated->end_time = part.end_time;
        auto published = std::make_shared<const TrajectorySegment>(*accumulated);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (publish_as_current) current_ = std::move(published);
            else next_ = std::move(published);
        }
    }
    return running_;
}

void TrajectoryScheduler::worker_loop() {
    Simulator simulator(initial_state_);
    if (!precompute_segment(simulator, true)) return;

    while (running_) {
        Simulator upcoming(simulator.state(), 1.0, simulator.time());
        if (!precompute_segment(upcoming, false)) return;

        double elapsed = 0.0;
        constexpr double tick_seconds = 0.1;
        const double segment_wall_duration = segment_duration_ / playback_speed_;
        while (running_ && elapsed < segment_wall_duration) {
            if (paused_) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            elapsed = std::min(elapsed + tick_seconds, segment_wall_duration);
        }

        if (!running_) return;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!next_ || next_->end_time < upcoming.time() - 1e-9) {
                std::cerr << "Next trajectory segment is incomplete\n";
                running_ = false;
                return;
            }
            current_ = next_;
            next_.reset();
        }
        simulator = std::move(upcoming);
    }
}

} // namespace threebody
