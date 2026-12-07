#include "UIRenderer.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

UIRenderer::UIRenderer()
{
}

UIRenderer::~UIRenderer()
{
}

bool UIRenderer::initialize(const RendererContext &context)
{
    if (valid_)
    {
        return true;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGui::StyleColorsDark();

    if (!context.window || !ImGui_ImplGlfw_InitForOpenGL(context.window->get_impl(), true))
    {
        ImGui::DestroyContext();
        return false;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 330 core"))
    {
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        return false;
    }

    valid_ = true;
    return true;
}

void UIRenderer::shutdown()
{
    if (!valid_)
    {
        return;
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    valid_ = false;
}

void UIRenderer::begin_frame() const
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}
void UIRenderer::render(const Scene &scene, const Camera &camera, const RendererContext &context) const
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
void UIRenderer::end_frame() const
{
     
}