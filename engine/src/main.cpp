#include "threebody/renderer.hpp"

#include <string>

namespace {

threebody::BodyState figure_eight_initial_state() {
    threebody::BodyState state;
    state.position = {{
        {-0.97000436, 0.24308753, 0.0},
        {0.97000436, -0.24308753, 0.0},
        {0.0, 0.0, 0.0},
    }};
    state.velocity = {{
        {0.4662036850, 0.4323657300, 0.0},
        {0.4662036850, 0.4323657300, 0.0},
        {-0.9324073700, -0.8647314600, 0.0},
    }};
    return state;
}

} // namespace

int main(int argc, char** argv) {
    threebody::RuntimeOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--window") {
            options.fullscreen = false;
        } else if (argument == "--fullscreen") {
            options.fullscreen = true;
        }
    }

    threebody::TrajectoryScheduler scheduler(figure_eight_initial_state(), 3600.0,
                                              options.playback_speed);
    threebody::Renderer renderer(scheduler);
    return renderer.run(options);
}
