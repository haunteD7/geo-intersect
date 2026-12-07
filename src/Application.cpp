#include "Application.h"

#include "Event.h"
#include "Renderer.h"
#include "Window.h"

#include <glm/glm.hpp>
#include <spdlog/spdlog.h>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <type_traits>


int Application::run()
{
    Window window;
    if (!window.is_valid())
    {
        return 1;
    }

    Renderer renderer;
    renderer.initialize(window);
    if (!renderer.is_valid())
    {
        return 1;
    }

    Scene scene;
    Camera camera;

    ImGuiIO& io = ImGui::GetIO();

    double previous_frame_time = window.time();
    while (!window.should_close())
    {
        double current_time = window.time();
        const double frame_dt = std::max(0.0, current_time - previous_frame_time);
        previous_frame_time = current_time;

        window.poll_events();
        Event event;
        while (window.poll_event(event))
        {
            std::visit([&](const auto &current_event)
                       {
                using EventType = std::decay_t<decltype(current_event)>;
                }, event);
        }

        renderer.begin_frame();


        renderer.render(scene, camera);
        renderer.end_frame();
    }

    return 0;
}
