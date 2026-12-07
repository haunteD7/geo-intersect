cmake_minimum_required(VERSION 3.25)

project(GeoIntersect
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(spdlog REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)

add_executable(${PROJECT_NAME}
    src/Application.cpp
    src/main.cpp
    src/Renderer.cpp
    src/Window.cpp
    src/Camera.cpp
    src/UIRenderer.cpp
    src/Geometry.cpp
    src/Scene.cpp
    src/BodyRenderer.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE include)

target_link_libraries(${PROJECT_NAME} PUBLIC 
    spdlog::spdlog_header_only
    glfw
    glad::glad
    glm::glm-header-only
    imgui::imgui
)

include(CTest)
if(BUILD_TESTING)
    add_executable(geometry_tests tests/geometry_tests.cpp src/Geometry.cpp)
    target_include_directories(geometry_tests PRIVATE include)
    target_link_libraries(geometry_tests PRIVATE glm::glm-header-only)
    add_test(NAME geometry_tests COMMAND geometry_tests)
endif()
