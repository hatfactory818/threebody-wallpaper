#include "threebody/physics.hpp"
#include "threebody/scheduler.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    using namespace threebody;

    BodyState state;
    state.position = {{{-1.0, 0.0, 0.0}, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}}};
    state.velocity = {{{0.0, -0.5, 0.0}, {0.0, 0.5, 0.0}, {0.0, 0.0, 0.5}}};

    Simulator simulator(state);
    TrajectorySegment segment = simulator.integrate_segment(10.0, 0.5);

    assert(segment.samples.size() > 1);
    assert(segment.start_time == 0.0);
    assert(segment.end_time >= 9.99);
    assert(simulator.last_integral_valid());

    for (const TrajectorySample& sample : segment.samples) {
        for (const Vec3& position : sample.state.position) {
            assert(std::isfinite(position.x));
            assert(std::isfinite(position.y));
            assert(std::isfinite(position.z));
        }
    }

    Simulator frame_sampled_simulator(state);
    const double frame_interval = 1.0 / trajectory_sample_rate_hz;
    TrajectorySegment frame_samples = frame_sampled_simulator.integrate_segment(
        1.0, frame_interval);
    assert(frame_samples.samples.size() == 25);
    for (std::size_t frame = 0; frame < frame_samples.samples.size(); ++frame) {
        assert(std::abs(frame_samples.samples[frame].time - frame / trajectory_sample_rate_hz) < 1e-9);
    }

    Simulator continuation(segment.samples.back().state, 1.0, segment.end_time);
    TrajectorySegment next_segment = continuation.integrate_segment(1.0, 0.5);
    assert(std::abs(next_segment.start_time - segment.end_time) < 1e-12);
    assert(next_segment.samples.front().state.position[0].x ==
           segment.samples.back().state.position[0].x);

    BodyState figure_eight;
    figure_eight.position = {{
        {-0.97000436, 0.24308753, 0.0},
        {0.97000436, -0.24308753, 0.0},
        {0.0, 0.0, 0.0},
    }};
    figure_eight.velocity = {{
        {0.4662036850, 0.4323657300, 0.0},
        {0.4662036850, 0.4323657300, 0.0},
        {-0.9324073700, -0.8647314600, 0.0},
    }};
    Simulator periodic_simulator(figure_eight);
    periodic_simulator.integrate_segment(6.32591398, 1.0);
    assert(periodic_simulator.last_integral_valid());
    const BodyState periodic_end = periodic_simulator.state();
    for (std::size_t body = 0; body < 3; ++body) {
        const Vec3 position_error = periodic_end.position[body] - figure_eight.position[body];
        const Vec3 velocity_error = periodic_end.velocity[body] - figure_eight.velocity[body];
        assert(std::sqrt(position_error.x * position_error.x +
                         position_error.y * position_error.y +
                         position_error.z * position_error.z) < 1e-3);
        assert(std::sqrt(velocity_error.x * velocity_error.x +
                         velocity_error.y * velocity_error.y +
                         velocity_error.z * velocity_error.z) < 1e-3);
    }

    TrajectoryScheduler scheduler(state);
    CachedTrajectory initial_cache = scheduler.snapshot();
    assert(initial_cache.current);
    assert(initial_cache.current->samples.size() == 1);
    assert(!initial_cache.next);

    std::cout << "all physics tests passed\n";
    return 0;
}
