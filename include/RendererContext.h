#pragma once

#include <glm/glm.hpp>

class Window;

struct RendererContext
{
    const Window *window = nullptr;
    glm::dmat3 projection_matrix{1.0};
    glm::dmat3 inverse_projection_matrix{1.0};
    glm::dmat3 ndc_to_screen_matrix{1.0};
    glm::dmat3 screen_to_ndc_matrix{1.0};
};
