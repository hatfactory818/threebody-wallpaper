#pragma once

#include "physics.hpp"

#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

namespace threebody {

struct CachedTrajectory {
    std::shared_ptr<const TrajectorySegment> current;
    std::shared_ptr<const TrajectorySegment> next;
};

class TrajectoryScheduler {
public:
    explicit TrajectoryScheduler(BodyState initial_state, double segment_duration = 3600.0,
                                 double playback_speed = 1.0);
    ~TrajectoryScheduler();

    TrajectoryScheduler(const TrajectoryScheduler&) = delete;
    TrajectoryScheduler& operator=(const TrajectoryScheduler&) = delete;

    CachedTrajectory snapshot() const;
    void start();
    void stop();
    void set_paused(bool paused);
    bool is_paused() const;

private:
    mutable std::mutex mutex_;
    std::shared_ptr<const TrajectorySegment> current_;
    std::shared_ptr<const TrajectorySegment> next_;
    std::atomic<bool> running_{false};
    std::atomic<bool> paused_{false};
    std::atomic<bool> stop_requested_{false};
    BodyState initial_state_;
    double segment_duration_;
    double playback_speed_;
    std::thread worker_;

    bool precompute_segment(Simulator& simulator, bool publish_as_current);
    void worker_loop();
};

} // namespace threebody
