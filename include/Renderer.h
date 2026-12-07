#pragma once

#include <glm/glm.hpp>

#include "Camera.h"
#include "Scene.h"
#include "RendererContext.h"
#include "UIRenderer.h"
#include "Window.h"

#include <tuple>

class Renderer
{
public:
    Renderer();
    ~Renderer();

    bool initialize(const Window &window);
    void shutdown();

    bool is_valid() const noexcept;
    void resize(glm::ivec2 size);
    void begin_frame() const;
    void render(const Scene &scene, const Camera &camera);
    void end_frame() const;
    void set_clear_color(glm::vec4 color);
    
    const glm::dmat3 &get_proj_matrix() const noexcept { return context_.projection_matrix; }
    const glm::ivec2 &get_viewport() const noexcept { return viewport_; }
    double get_aspect() const noexcept { return aspect_; }
    const RendererContext &get_context() const noexcept { return context_; }

    template <typename RendererType>
    RendererType &get_renderer()
    {
        return std::get<RendererType>(renderers_);
    }

private:
    std::tuple<UIRenderer> renderers_;
    RendererContext context_;
    glm::ivec2 viewport_;
    double aspect_;
    bool valid_ = false;
};
