#include "Application.h"
#include "Event.h"
#include "Renderer.h"
#include "Window.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <type_traits>

int Application::run()
{
    Window window;
    if(!window.is_valid())return 1;
    Renderer renderer;
    if(!renderer.initialize(window))return 1;
    renderer.set_clear_color({0.07f,0.085f,0.11f,1});
    Scene scene;
    Camera camera;
    const auto reset_camera=[&](){camera.set_pos({4,4,8});camera.set_rotation(-116.565f,-16.8f);camera.set_zoom(1);};
    reset_camera();
    if(renderer.get_viewport().y>0)camera.set_aspect(float(renderer.get_viewport().x)/renderer.get_viewport().y);
    double previous=window.time();
    while(!window.should_close())
    {
        const double now=window.time();
        const float dt=static_cast<float>(std::clamp(now-previous,0.0,0.1));previous=now;
        window.poll_events();
        Event event;
        while(window.poll_event(event))
        {
            std::visit([&](const auto& e)
            {
                using T=std::decay_t<decltype(e)>;
                if constexpr(std::is_same_v<T,WindowResizeEvent>)
                {
                    renderer.resize({e.width,e.height});
                    if(e.width>0&&e.height>0)camera.set_aspect(float(e.width)/e.height);
                }
                else if constexpr(std::is_same_v<T,MouseScrollEvent>)
                {
                    if(!ImGui::GetIO().WantCaptureMouse)camera.zoom_in(std::pow(1.1f,e.y_offset));
                }
            },event);
        }
        renderer.begin_frame();
        auto& io=ImGui::GetIO();
        if(!io.WantCaptureMouse && ImGui::IsMouseDragging(ImGuiMouseButton_Right))
            camera.rotate(io.MouseDelta.x*0.25f,-io.MouseDelta.y*0.25f);
        if(!io.WantCaptureKeyboard)
        {
            if(window.is_key_pressed(Key::W))camera.move(camera.get_forward()*dt*3.0f);
            if(window.is_key_pressed(Key::S))camera.move(-camera.get_forward()*dt*3.0f);
            if(window.is_key_pressed(Key::D))camera.move(camera.get_right()*dt*3.0f);
            if(window.is_key_pressed(Key::A))camera.move(-camera.get_right()*dt*3.0f);
            if(window.is_key_pressed(Key::R))reset_camera();
            if(window.is_key_pressed(Key::Escape))window.set_should_close(true);
        }
        renderer.get_renderer<UIRenderer>().edit_scene(scene,camera);
        if(scene.dirty&&geometry::valid(scene.cone)&&geometry::valid(scene.frustum))scene.rebuild();
        renderer.render(scene,camera);
        renderer.end_frame();
    }
    return 0;
}
