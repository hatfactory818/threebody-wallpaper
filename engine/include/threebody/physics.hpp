#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <vector>

namespace threebody {

inline constexpr double trajectory_sample_rate_hz = 24.0;

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    Vec3 operator+(const Vec3& rhs) const;
    Vec3 operator-(const Vec3& rhs) const;
    Vec3 operator*(double rhs) const;
    Vec3& operator+=(const Vec3& rhs);
};

struct BodyState {
    std::array<Vec3, 3> position{};
    std::array<Vec3, 3> velocity{};
};

struct TrajectorySample {
    double time = 0.0;
    BodyState state;
};

struct TrajectorySegment {
    double start_time = 0.0;
    double end_time = 0.0;
    std::vector<TrajectorySample> samples;
};

class Simulator {
public:
    explicit Simulator(BodyState initial_state, double gravitational_constant = 1.0,
                       double initial_time = 0.0);

    BodyState state() const;
    double time() const;
    TrajectorySegment integrate_segment(double duration, double output_interval,
                                        const std::atomic<bool>* cancellation = nullptr);
    bool last_integral_valid() const;

private:
    BodyState state_;
    double time_ = 0.0;
    double gravitational_constant_;
    bool last_integral_valid_ = true;

    BodyState derivative(const BodyState& state) const;
    bool rk45_step(double dt, double& next_dt);
};

} // namespace threebody
