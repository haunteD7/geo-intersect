#include "Camera.h"

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

Camera::Camera(glm::vec3 pos, float zoom) noexcept
    : pos_(pos)
{
    set_zoom(zoom);
    update_projection_matrix();
    update_view_matrices();
}

Camera::Camera() noexcept
    : Camera(glm::vec3(0.0f, 0.0f, 3.0f))
{
}

Camera::~Camera() noexcept = default;

void Camera::set_pos(glm::vec3 pos) noexcept
{
    pos_ = pos;
    update_view_matrices();
}

void Camera::move(glm::vec3 delta) noexcept
{
    pos_ += delta;
    update_view_matrices();
}

void Camera::move_x(float delta) noexcept
{
    move(glm::vec3(delta, 0.0f, 0.0f));
}

void Camera::move_y(float delta) noexcept
{
    move(glm::vec3(0.0f, delta, 0.0f));
}

void Camera::move_z(float delta) noexcept
{
    move(glm::vec3(0.0f, 0.0f, delta));
}

void Camera::set_rotation(float yaw, float pitch) noexcept
{
    if (!std::isfinite(yaw) || !std::isfinite(pitch))
    {
        return;
    }
    yaw_ = std::remainder(yaw, 360.0f);
    pitch_ = std::clamp(pitch, -89.0f, 89.0f);
    update_view_matrices();
}

void Camera::rotate(float yaw_delta, float pitch_delta) noexcept
{
    set_rotation(yaw_ + yaw_delta, pitch_ + pitch_delta);
}

void Camera::set_zoom(float zoom) noexcept
{
    if (std::isfinite(zoom) && zoom > 0.0f)
    {
        zoom_ = std::clamp(zoom, 0.01f, 100.0f);
        update_projection_matrix();
    }
}

void Camera::zoom_in(float delta) noexcept
{
    set_zoom(zoom_ * delta);
}

void Camera::update_view_matrices() noexcept
{
    const float yaw = glm::radians(yaw_);
    const float pitch = glm::radians(pitch_);
    forward_ = glm::normalize(glm::vec3(
        std::cos(yaw) * std::cos(pitch),
        std::sin(pitch),
        std::sin(yaw) * std::cos(pitch)));
    right_ = glm::normalize(glm::cross(forward_, glm::vec3(0.0f, 1.0f, 0.0f)));
    up_ = glm::normalize(glm::cross(right_, forward_));
    view_matrix_ = glm::lookAt(pos_, pos_ + forward_, up_);
    inverse_view_matrix_ = glm::affineInverse(view_matrix_);
}

void Camera::set_aspect(float aspect) noexcept
{
    if (std::isfinite(aspect) && aspect > 0.0f)
    {
        aspect_ = aspect;
        update_projection_matrix();
    }
}

void Camera::set_perspective(float fov_y, float near_plane, float far_plane) noexcept
{
    if (!std::isfinite(fov_y) || !std::isfinite(near_plane) || !std::isfinite(far_plane) ||
        fov_y <= 0.0f || fov_y >= 180.0f || near_plane <= 0.0f || far_plane <= near_plane)
    {
        return;
    }
    fov_y_ = fov_y;
    near_plane_ = near_plane;
    far_plane_ = far_plane;
    update_projection_matrix();
}

void Camera::update_projection_matrix() noexcept
{
    const float effective_fov = std::clamp(fov_y_ / zoom_, 1.0f, 179.0f);
    projection_matrix_ = glm::perspectiveRH_NO(
        glm::radians(effective_fov), aspect_, near_plane_, far_plane_);
    // Perspective projection is not affine.
    inverse_projection_matrix_ = glm::inverse(projection_matrix_);
}
