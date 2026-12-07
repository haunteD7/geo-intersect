#include "UIRenderer.h"

#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <string>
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

void UIRenderer::edit_scene(Scene &scene, Camera &camera) const
{
    ImGui::SetNextWindowPos({12,12},ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({355,680},ImGuiCond_FirstUseEver);
    ImGui::Begin("GeoIntersect | Cone + frustum");
    ImGui::PushItemWidth(155.0f);
    ImGui::TextWrapped("Blue: cone. Orange: frustum. Yellow: intersection. Units are arbitrary and consistent.");
    const auto body_editor=[&](const char* name,geometry::Body& b,bool cone)
    {
        bool changed=false;
        if(ImGui::CollapsingHeader(name,ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::PushID(name);
            changed|=ImGui::InputDouble("Base radius",&b.bottom_radius,0.05,0.5,"%.3f");
            if(!cone)changed|=ImGui::InputDouble("Top radius",&b.top_radius,0.05,0.5,"%.3f");
            changed|=ImGui::InputDouble("Height",&b.height,0.05,0.5,"%.3f");
            for(int k=0;k<3;++k)
            {
                const char* pos[]={"Position X","Position Y","Position Z"};
                const char* rot[]={"Rotation X (deg)","Rotation Y (deg)","Rotation Z (deg)"};
                changed|=ImGui::InputDouble(pos[k],&b.position[k],0.1,1.0,"%.3f");
                changed|=ImGui::InputDouble(rot[k],&b.rotation[k],5.0,15.0,"%.1f");
            }
            ImGui::PopID();
        }
        return changed;
    };
    scene.dirty|=body_editor("Cone",scene.cone,true);
    scene.dirty|=body_editor("Frustum",scene.frustum,false);
    scene.dirty|=ImGui::SliderInt("Sectors",&scene.sectors,16,256);
    ImGui::Checkbox("Wireframe",&scene.wireframe);
    ImGui::Checkbox("Show bodies",&scene.show_bodies);
    ImGui::Checkbox("Show hidden intersection",&scene.show_hidden_curve);
    if(ImGui::Button("Default scene")) { scene=Scene{}; }
    ImGui::SameLine();
    if(ImGui::Button("Separate")){scene.frustum.position={5,0,0};scene.dirty=true;}
    if(ImGui::Button("Coaxial")){scene.cone=geometry::Body{};scene.frustum={1.4,0.65,2.5,{0,0,0},{0,0,0}};scene.dirty=true;}
    ImGui::Separator();
    static float orbit_yaw=25.0f,orbit_pitch=18.0f,distance=9.0f;
    bool view=ImGui::SliderFloat("View yaw",&orbit_yaw,-180,180);
    view|=ImGui::SliderFloat("View pitch",&orbit_pitch,-80,80);
    view|=ImGui::SliderFloat("View distance",&distance,2.0f,40.0f);
    if(ImGui::Button("Reset view")){orbit_yaw=25;orbit_pitch=18;distance=9;view=true;}
    if(view)
    {
        const float y=glm::radians(orbit_yaw),p=glm::radians(orbit_pitch);
        camera.set_pos(glm::vec3(0,1.3f,0)+distance*glm::vec3(std::cos(p)*std::sin(y),std::sin(p),std::cos(p)*std::cos(y)));
        camera.set_rotation(-90-orbit_yaw,-orbit_pitch);
    }
    if(!geometry::valid(scene.cone)||!geometry::valid(scene.frustum))
        ImGui::TextWrapped("Invalid parameters: require finite values, height > 0 and 0 <= top radius < base radius. Last valid scene remains visible.");
    else if(scene.dirty) ImGui::TextUnformatted("Recalculating...");
    else
    {
        ImGui::TextWrapped("%s",geometry::relation_name(scene.result.relation));
        ImGui::Text("Segments: %d",static_cast<int>(scene.result.segments.size()));
        ImGui::Text("Segment length sum: %.6f",scene.result.length);
        ImGui::Text("Calculation: %.2f ms",scene.calculation_ms);
        const double error=std::max(scene.cone.bottom_radius,scene.frustum.bottom_radius)*(1-std::cos(std::acos(-1.0)/scene.sectors));
        ImGui::Text("Max radial mesh error: %.6g",error);
        if(scene.result.coplanar_overlap)ImGui::TextWrapped("Coplanar surface overlap: no unique intersection curve on the shared area.");
    }
    static std::string export_status;
    if(ImGui::Button("Export segments to intersection.csv") && !scene.dirty)
    {
        std::ofstream file("intersection.csv");
        file<<"segment,x1,y1,z1,x2,y2,z2\n"<<std::setprecision(17);
        for(std::size_t i=0;i<scene.result.segments.size();++i)
        {
            const auto& s=scene.result.segments[i];
            file<<i<<','<<s.a.x<<','<<s.a.y<<','<<s.a.z<<','<<s.b.x<<','<<s.b.y<<','<<s.b.z<<'\n';
        }
        file.flush(); export_status=file ? "Saved intersection.csv" : "Export failed";
    }
    ImGui::TextWrapped("%s",export_status.c_str());
    ImGui::TextWrapped("Right mouse drag: rotate view. Wheel: zoom. WASD: move camera. R: reset view. Editing either body rotates it independently about X, Y and Z.");
    ImGui::PopItemWidth();
    ImGui::End();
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