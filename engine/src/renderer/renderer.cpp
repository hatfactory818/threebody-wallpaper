#include "threebody/renderer.hpp"

#include <epoxy/gl.h>
#include <SDL2/SDL.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

namespace threebody {

namespace {

const char* vertex_shader = R"glsl(
#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
uniform mat4 viewProjection;
out vec2 textureCoordinate;
void main() {
    gl_Position = viewProjection * vec4(position, 1.0);
    textureCoordinate = uv;
}
)glsl";

const char* fragment_shader = R"glsl(
#version 330 core
uniform vec3 color;
uniform sampler2D starTexture;
in vec2 textureCoordinate;
out vec4 outColor;
void main() {
    vec4 texel = texture(starTexture, textureCoordinate);
    outColor = vec4(color * texel.rgb, texel.a);
}
)glsl";

GLuint compile_shader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint status = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (!status) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << log << '\n';
    }
    return shader;
}

double dot(const Vec3& lhs, const Vec3& rhs) {
    return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
}

Vec3 cross(const Vec3& lhs, const Vec3& rhs) {
    return {
        lhs.y * rhs.z - lhs.z * rhs.y,
        lhs.z * rhs.x - lhs.x * rhs.z,
        lhs.x * rhs.y - lhs.y * rhs.x,
    };
}

Vec3 normalized(const Vec3& value) {
    const double length = std::sqrt(dot(value, value));
    return length > 1e-9 ? value * (1.0 / length) : Vec3{};
}

struct Camera {
    Vec3 position;
    Vec3 right;
    Vec3 up;
    Vec3 forward;
    double focal_length = 1.0;
    double aspect = 1.0;
    double distance = 1.0;
};

Vec3 project(const Vec3& position, const Camera& camera) {
    const Vec3 relative = position - camera.position;
    const double depth = std::max(dot(relative, camera.forward), 1e-6);
    return {
        dot(relative, camera.right) * camera.focal_length / (depth * camera.aspect),
        dot(relative, camera.up) * camera.focal_length / depth,
        depth,
    };
}

GLuint create_star_texture() {
    constexpr int size = 64;
    std::vector<unsigned char> pixels(size * size * 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const double dx = (x + 0.5 - size / 2.0) / (size / 2.0);
            const double dy = (y + 0.5 - size / 2.0) / (size / 2.0);
            const double radius_squared = dx * dx + dy * dy;
            const double glow = std::exp(-radius_squared * 5.0);
            const double core = std::exp(-radius_squared * 36.0);
            const double alpha = std::clamp(glow * 0.65 + core * 0.35, 0.0, 1.0);
            const std::size_t index = static_cast<std::size_t>((y * size + x) * 4);
            pixels[index] = 255;
            pixels[index + 1] = 255;
            pixels[index + 2] = 255;
            pixels[index + 3] = static_cast<unsigned char>(alpha * 255.0);
        }
    }

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, pixels.data());
    return texture;
}

} // namespace

Renderer::Renderer(TrajectoryScheduler& scheduler) : scheduler_(scheduler) {}
Renderer::~Renderer() = default;

int Renderer::run(const RuntimeOptions& options) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    Uint32 window_flags = SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN;
    if (options.fullscreen) {
        window_flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    } else {
        window_flags |= SDL_WINDOW_RESIZABLE;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Three Body Wallpaper",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1280,
        720,
        window_flags);
    if (!window) {
        std::cerr << "SDL window creation failed: " << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context) {
        std::cerr << "OpenGL context creation failed: " << SDL_GetError() << '\n';
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_SetSwapInterval(0);
    SDL_ShowWindow(window);
    SDL_RaiseWindow(window);
    SDL_SetWindowTitle(window, "Three Body Wallpaper - Calculating first orbit...");
    std::cout << "Window opened; calculating the first orbit\n" << std::flush;

    GLuint vertex = compile_shader(GL_VERTEX_SHADER, vertex_shader);
    GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, fragment_shader);
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    const GLuint star_texture = create_star_texture();

    GLuint vao = 0;
    GLuint vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 5, nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 5,
                          reinterpret_cast<void*>(sizeof(float) * 3));

    GLint view_projection_location = glGetUniformLocation(program, "viewProjection");
    GLint color_location = glGetUniformLocation(program, "color");
    GLint star_texture_location = glGetUniformLocation(program, "starTexture");

    const CachedTrajectory initial_cache = scheduler_.snapshot();
    if (!initial_cache.current || initial_cache.current->samples.empty()) {
        std::cerr << "Initial body positions are unavailable\n";
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
        glDeleteProgram(program);
        glDeleteTextures(1, &star_texture);
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    const BodyState& initial_state = initial_cache.current->samples.front().state;
    Vec3 camera_center{};
    for (const Vec3& position : initial_state.position) camera_center += position;
    camera_center = camera_center * (1.0 / initial_state.position.size());
    double initial_extent = 0.0;
    for (const Vec3& position : initial_state.position) {
        const Vec3 offset = position - camera_center;
        initial_extent = std::max(initial_extent,
            std::sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z));
    }
    const double camera_distance = std::max(initial_extent * 5.0, 1.0);
    constexpr double camera_azimuth = 0.62;
    constexpr double camera_elevation = 0.52;
    const Vec3 view_direction{
        std::cos(camera_elevation) * std::cos(camera_azimuth),
        std::cos(camera_elevation) * std::sin(camera_azimuth),
        std::sin(camera_elevation),
    };
    const Vec3 camera_forward = view_direction * -1.0;
    const Vec3 camera_right = normalized(cross(camera_forward, {0.0, 0.0, 1.0}));

    scheduler_.start();
    Uint64 wall_start = SDL_GetTicks64();
    bool first_samples_ready = false;
    bool running = true;
    constexpr Uint32 frame_duration_ms =
        static_cast<Uint32>(1000.0 / trajectory_sample_rate_hz + 0.5);

    while (running) {
        const Uint64 frame_start = SDL_GetTicks64();
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) running = false;
        }

        int width = 1280;
        int height = 720;
        SDL_GetWindowSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.01f, 0.012f, 0.025f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        CachedTrajectory cache = scheduler_.snapshot();
        if (cache.current && !cache.current->samples.empty()) {
            if (!first_samples_ready && cache.current->samples.size() > 1) {
                first_samples_ready = true;
                SDL_SetWindowTitle(window, "Three Body Wallpaper");
                std::cout << "Initial positions ready\n" << std::flush;
            }
            const TrajectorySegment& segment = *cache.current;
            const double wall_elapsed = (SDL_GetTicks64() - wall_start) / 1000.0;
            const double simulation_elapsed = wall_elapsed * options.playback_speed;
            const double segment_elapsed = std::max(simulation_elapsed - segment.start_time, 0.0);
            const double target_time = std::min(
                segment.end_time, segment.start_time + segment_elapsed);

            auto upper = std::lower_bound(segment.samples.begin(), segment.samples.end(), target_time,
                [](const TrajectorySample& sample, double time) { return sample.time < time; });
            std::size_t index = upper == segment.samples.begin() ? 0 : static_cast<std::size_t>(upper - segment.samples.begin() - 1);
            std::size_t next_index = std::min(index + 1, segment.samples.size() - 1);
            const TrajectorySample& left = segment.samples[index];
            const TrajectorySample& right = segment.samples[next_index];
            double span = std::max(right.time - left.time, 1e-9);
            double alpha = std::clamp((target_time - left.time) / span, 0.0, 1.0);

            std::array<Vec3, 3> positions{};
            for (std::size_t body = 0; body < positions.size(); ++body) {
                positions[body] = left.state.position[body] * (1.0 - alpha)
                    + right.state.position[body] * alpha;
            }
            const double aspect = height > 0 ? static_cast<double>(width) / height : 1.0;
            const Camera camera{
                camera_center + view_direction * camera_distance,
                camera_right,
                normalized(cross(camera_right, camera_forward)),
                camera_forward,
                1.0 / std::tan(50.0 * 3.141592653589793 / 360.0),
                aspect,
                camera_distance,
            };

            float identity[16] = {
                1.0f, 0.0f, 0.0f, 0.0f,
                0.0f, 1.0f, 0.0f, 0.0f,
                0.0f, 0.0f, 1.0f, 0.0f,
                0.0f, 0.0f, 0.0f, 1.0f,
            };

            glUseProgram(program);
            glUniformMatrix4fv(view_projection_location, 1, GL_FALSE, identity);
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, star_texture);
            glUniform1i(star_texture_location, 0);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);

            const Vec3 colors[3] = {{1.0, 0.45, 0.25}, {0.35, 0.65, 1.0}, {1.0, 0.82, 0.35}};
            for (std::size_t body = 0; body < 3; ++body) {
                const Vec3 projected_star = project(positions[body], camera);
                const double diameter = std::clamp(
                    88.0 * camera.distance / projected_star.z, 30.0, 128.0);
                const float radius_x = static_cast<float>(diameter / width);
                const float radius_y = static_cast<float>(diameter / height);
                const float x = static_cast<float>(projected_star.x);
                const float y = static_cast<float>(projected_star.y);
                const float star_vertices[] = {
                    x - radius_x, y - radius_y, 0.0f, 0.0f, 0.0f,
                    x + radius_x, y - radius_y, 0.0f, 1.0f, 0.0f,
                    x + radius_x, y + radius_y, 0.0f, 1.0f, 1.0f,
                    x - radius_x, y - radius_y, 0.0f, 0.0f, 0.0f,
                    x + radius_x, y + radius_y, 0.0f, 1.0f, 1.0f,
                    x - radius_x, y + radius_y, 0.0f, 0.0f, 1.0f,
                };
                glBufferData(GL_ARRAY_BUFFER, sizeof(star_vertices), star_vertices, GL_DYNAMIC_DRAW);
                glUniform3f(color_location, static_cast<float>(colors[body].x),
                            static_cast<float>(colors[body].y), static_cast<float>(colors[body].z));
                glDrawArrays(GL_TRIANGLES, 0, 6);
            }
        }

        SDL_GL_SwapWindow(window);
        const Uint64 frame_elapsed = SDL_GetTicks64() - frame_start;
        if (frame_elapsed < frame_duration_ms) {
            SDL_Delay(frame_duration_ms - static_cast<Uint32>(frame_elapsed));
        }
    }

    scheduler_.stop();
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glDeleteTextures(1, &star_texture);
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

} // namespace threebody
