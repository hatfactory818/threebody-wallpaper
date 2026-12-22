#pragma once

#include "physics.hpp"
#include "scheduler.hpp"

namespace threebody {

struct RuntimeOptions {
    bool start_paused = false;
    bool fullscreen = true;
    double playback_speed = 1.0;
};

class Renderer {
public:
    explicit Renderer(TrajectoryScheduler& scheduler);
    ~Renderer();

    int run(const RuntimeOptions& options);

private:
    TrajectoryScheduler& scheduler_;
};

} // namespace threebody
