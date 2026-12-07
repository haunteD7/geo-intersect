#pragma once

#include <glm/glm.hpp>

class Window;

struct RendererContext
{
    const Window *window = nullptr;
    glm::mat4 ndc_to_screen_matrix{1.0f};
    glm::mat4 screen_to_ndc_matrix{1.0f};
};
