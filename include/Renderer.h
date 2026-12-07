#pragma once

#include <glm/glm.hpp>

#include "Camera.h"
#include "Scene.h"
#include "RendererContext.h"
#include "BodyRenderer.h"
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
    
    const glm::ivec2 &get_viewport() const noexcept { return viewport_; }
    const RendererContext &get_context() const noexcept { return context_; }

    template <typename RendererType>
    RendererType &get_renderer()
    {
        return std::get<RendererType>(renderers_);
    }

private:
    std::tuple<BodyRenderer, UIRenderer> renderers_;
    RendererContext context_;
    glm::ivec2 viewport_{0};
    bool valid_ = false;
};
