#pragma once

#include <glm/glm.hpp>

#include "Scene.h"
#include "Camera.h"
#include "RendererContext.h"
#include "Window.h"

class UIRenderer
{
public:
    UIRenderer();
    ~UIRenderer();

    bool initialize(const RendererContext &context);
    void shutdown();

    void edit_scene(Scene &scene, Camera &camera) const;
    void begin_frame() const;
    void render(const Scene &scene, const Camera &camera, const RendererContext &context) const;
    void end_frame() const;
private:
    bool valid_ = false;
};