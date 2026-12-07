#include "Renderer.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>

#include <glm/gtc/matrix_inverse.hpp>

#include <tuple>

Renderer::Renderer()
    : aspect_(1)
{
}

Renderer::~Renderer()
{
    if (valid_)
    {
        shutdown();
    }
}
bool Renderer::initialize(const Window &window)
{
    if (valid_)
    {
        return true;
    }

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        spdlog::error("Failed to load OpenGL functions");
        return false;
    }

    context_.window = &window;
    valid_ = true;
    glfwGetFramebufferSize(glfwGetCurrentContext(), &viewport_.x, &viewport_.y);
    resize(viewport_);

    bool renderers_initialized = true;
    std::apply(
        [&](auto &...renderer)
        {
            ((renderers_initialized = renderers_initialized && renderer.initialize(context_)), ...);
        },
        renderers_);

    if (!renderers_initialized)
    {
        spdlog::error("Failed to initialize a renderer");
        shutdown();
        return false;
    }

    return true;
}

void Renderer::shutdown()
{
    if (!valid_)
    {
        return;
    }

    std::apply(
        [](auto &...renderer)
        {
            (renderer.shutdown(), ...);
        },
        renderers_);
    valid_ = false;
}

bool Renderer::is_valid() const
{
    return valid_;
}

void Renderer::resize(glm::ivec2 size)
{
    glViewport(0, 0, size.x, size.y);
    viewport_ = size;
    aspect_ = static_cast<double>(size.x) / static_cast<double>(size.y);
    context_.projection_matrix = glm::dmat3(1.0);
    context_.projection_matrix[0][0] = 1 / aspect_;
    context_.inverse_projection_matrix = glm::affineInverse(context_.projection_matrix);
    context_.screen_to_ndc_matrix = {
        {2.0 / size.x, 0.0, 0.0},
        {0.0, -2.0 / size.y, 0.0},
        {-1.0, 1.0, 1.0}
    };
    context_.ndc_to_screen_matrix = glm::affineInverse(context_.screen_to_ndc_matrix);
}

void Renderer::begin_frame() const
{
    glClear(GL_COLOR_BUFFER_BIT);
    std::apply(
        [](const auto &...renderer)
        {
            (renderer.begin_frame(), ...);
        },
        renderers_);
}

void Renderer::render(const Scene &scene, const Camera &camera)
{
    std::apply(
        [&](const auto &...renderer)
        {
            (renderer.render(scene, camera, context_), ...);
        },
        renderers_);
}

void Renderer::end_frame() const
{
    std::apply(
        [](const auto &...renderer)
        {
            (renderer.end_frame(), ...);
        },
        renderers_);
    glfwSwapBuffers(glfwGetCurrentContext());
}

void Renderer::set_clear_color(glm::vec4 color)
{
    glClearColor(color.r, color.g, color.b, color.a);
}