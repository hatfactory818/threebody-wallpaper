#include "threebody/physics.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace threebody {

Vec3 Vec3::operator+(const Vec3& rhs) const {
    return {x + rhs.x, y + rhs.y, z + rhs.z};
}

Vec3 Vec3::operator-(const Vec3& rhs) const {
    return {x - rhs.x, y - rhs.y, z - rhs.z};
}

Vec3 Vec3::operator*(double rhs) const {
    return {x * rhs, y * rhs, z * rhs};
}

Vec3& Vec3::operator+=(const Vec3& rhs) {
    x += rhs.x;
    y += rhs.y;
    z += rhs.z;
    return *this;
}

namespace {

BodyState add(const BodyState& lhs, const BodyState& rhs, double scale) {
    BodyState out;
    for (std::size_t i = 0; i < 3; ++i) {
        out.position[i] = lhs.position[i] + rhs.position[i] * scale;
        out.velocity[i] = lhs.velocity[i] + rhs.velocity[i] * scale;
    }
    return out;
}

BodyState combine(const std::array<BodyState, 7>& k, const std::array<double, 7>& position_scale,
                  const std::array<double, 7>& velocity_scale) {
    BodyState out;
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t stage = 0; stage < 7; ++stage) {
            out.position[i] += k[stage].position[i] * position_scale[stage];
            out.velocity[i] += k[stage].velocity[i] * velocity_scale[stage];
        }
    }
    return out;
}

bool finite(const BodyState& state) {
    for (std::size_t i = 0; i < 3; ++i) {
        for (double value : {state.position[i].x, state.position[i].y, state.position[i].z,
                             state.velocity[i].x, state.velocity[i].y, state.velocity[i].z}) {
            if (!std::isfinite(value)) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

Simulator::Simulator(BodyState initial_state, double gravitational_constant, double initial_time)
    : state_(initial_state), time_(initial_time), gravitational_constant_(gravitational_constant) {}

BodyState Simulator::state() const { return state_; }
double Simulator::time() const { return time_; }
bool Simulator::last_integral_valid() const { return last_integral_valid_; }

BodyState Simulator::derivative(const BodyState& state) const {
    BodyState result;
    result.position = state.velocity;

    for (std::size_t i = 0; i < 3; ++i) {
        result.velocity[i] = {};
        for (std::size_t j = 0; j < 3; ++j) {
            if (i == j) continue;
            Vec3 delta = state.position[j] - state.position[i];
            double distance_squared = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
            if (distance_squared < 1e-12) {
                distance_squared = 1e-12;
            }
            double distance = std::sqrt(distance_squared);
            result.velocity[i] = result.velocity[i] + delta * (gravitational_constant_ / (distance_squared * distance));
        }
    }
    return result;
}

bool Simulator::rk45_step(double dt, double& next_dt) {
    const double b21 = 1.0 / 5.0;
    const double b31 = 3.0 / 40.0, b32 = 9.0 / 40.0;
    const double b41 = 44.0 / 45.0, b42 = -56.0 / 15.0, b43 = 32.0 / 9.0;
    const double b51 = 19372.0 / 6561.0, b52 = -25360.0 / 2187.0, b53 = 64448.0 / 6561.0, b54 = -212.0 / 729.0;
    const double b61 = 9017.0 / 3168.0, b62 = -355.0 / 33.0, b63 = 46732.0 / 5247.0, b64 = 49.0 / 176.0, b65 = -5103.0 / 18656.0;
    const double c1 = 35.0 / 384.0, c3 = 500.0 / 1113.0, c4 = 125.0 / 192.0, c5 = -2187.0 / 6784.0, c6 = 11.0 / 84.0;

    std::array<BodyState, 7> k{};
    k[0] = derivative(state_);
    k[1] = derivative(add(state_, k[0], dt * b21));
    k[2] = derivative(add(add(state_, k[0], dt * b31), k[1], dt * b32));
    k[3] = derivative(add(add(add(state_, k[0], dt * b41), k[1], dt * b42), k[2], dt * b43));
    k[4] = derivative(add(add(add(add(state_, k[0], dt * b51), k[1], dt * b52), k[2], dt * b53), k[3], dt * b54));
    k[5] = derivative(add(add(add(add(add(state_, k[0], dt * b61), k[1], dt * b62), k[2], dt * b63),
                                       k[3], dt * b64), k[4], dt * b65));

    BodyState fifth = state_;
    for (std::size_t i = 0; i < 3; ++i) {
        fifth.position[i] = fifth.position[i] + k[0].position[i] * (dt * c1)
            + k[2].position[i] * (dt * c3) + k[3].position[i] * (dt * c4)
            + k[4].position[i] * (dt * c5) + k[5].position[i] * (dt * c6);
        fifth.velocity[i] = fifth.velocity[i] + k[0].velocity[i] * (dt * c1)
            + k[2].velocity[i] * (dt * c3) + k[3].velocity[i] * (dt * c4)
            + k[4].velocity[i] * (dt * c5) + k[5].velocity[i] * (dt * c6);
    }

    k[6] = derivative(fifth);
    last_integral_valid_ = finite(fifth);
    if (!last_integral_valid_) {
        next_dt = std::max(dt * 0.2, 1e-8);
        return false;
    }

    constexpr double z1 = 5179.0 / 57600.0;
    constexpr double z3 = 7571.0 / 16695.0;
    constexpr double z4 = 393.0 / 640.0;
    constexpr double z5 = -92097.0 / 339200.0;
    constexpr double z6 = 187.0 / 2100.0;
    constexpr double z7 = 1.0 / 40.0;

    double error = 0.0;
    for (std::size_t i = 0; i < 3; ++i) {
        double px = 0.0, py = 0.0, pz = 0.0;
        double vx = 0.0, vy = 0.0, vz = 0.0;
        const double fifth_position_weights[7] = {z1, 0.0, z3, z4, z5, z6, z7};
        const double fourth_position_weights[7] = {c1, 0.0, c3, c4, c5, c6, 0.0};
        for (std::size_t stage = 0; stage < 7; ++stage) {
            px += k[stage].position[i].x * (fifth_position_weights[stage] - fourth_position_weights[stage]);
            py += k[stage].position[i].y * (fifth_position_weights[stage] - fourth_position_weights[stage]);
            pz += k[stage].position[i].z * (fifth_position_weights[stage] - fourth_position_weights[stage]);
            vx += k[stage].velocity[i].x * (fifth_position_weights[stage] - fourth_position_weights[stage]);
            vy += k[stage].velocity[i].y * (fifth_position_weights[stage] - fourth_position_weights[stage]);
            vz += k[stage].velocity[i].z * (fifth_position_weights[stage] - fourth_position_weights[stage]);
        }
        for (double value : {px, py, pz, vx, vy, vz}) {
            error = std::max(error, std::abs(value) * dt);
        }
    }

    constexpr double tolerance = 1e-7;
    if (error <= tolerance) {
        state_ = fifth;
        time_ += dt;
    }
    const double factor = error > 0.0
        ? std::clamp(0.9 * std::pow(tolerance / error, 0.2), 0.2, 5.0)
        : 5.0;
    next_dt = std::clamp(dt * factor, 1e-8, 0.05);
    return error <= tolerance;
}

TrajectorySegment Simulator::integrate_segment(double duration, double output_interval,
                                               const std::atomic<bool>* cancellation) {
    TrajectorySegment segment;
    segment.start_time = time_;
    segment.end_time = time_ + duration;
    segment.samples.push_back({time_, state_});

    double dt = std::max(1e-8, std::min(output_interval * 0.25, 0.05));
    double next_output = time_ + output_interval;
    while (time_ < segment.end_time - 1e-12) {
        if (cancellation && cancellation->load()) {
            break;
        }
        dt = std::min({dt, segment.end_time - time_, next_output - time_});
        double next_dt = dt;
        bool accepted = rk45_step(dt, next_dt);
        if (!last_integral_valid_) {
            break;
        }
        if (!accepted) {
            dt = next_dt;
            continue;
        }
        dt = next_dt;
        if (time_ >= next_output - 1e-12) {
            segment.samples.push_back({time_, state_});
            next_output += output_interval;
        }
    }
    if (segment.samples.back().time < segment.end_time - 1e-9 && last_integral_valid_) {
        segment.samples.push_back({time_, state_});
    }
    segment.end_time = time_;
    return segment;
}

} // namespace threebody
