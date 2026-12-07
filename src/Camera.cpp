
#include "Camera.h"

#include <glm/gtc/matrix_inverse.hpp>

Camera::Camera(glm::dvec2 pos, double zoom) noexcept
    : view_matrix_(1.0), inverse_view_matrix_(1.0), pos_(pos), zoom_(zoom)
{
    update_view_matrices();
}

Camera::Camera() noexcept
    : view_matrix_(1.0), inverse_view_matrix_(1.0), pos_(0.0), zoom_(1.0)
{
}

Camera::~Camera() noexcept
{
}

void Camera::set_pos(glm::dvec2 pos) noexcept
{
    pos_ = pos;
    update_view_matrices();
}

void Camera::move(glm::dvec2 delta) noexcept
{
    pos_ += delta;
    update_view_matrices();
}

void Camera::move_x(double delta) noexcept
{
    pos_.x += delta;
    update_view_matrices();
}

void Camera::move_y(double delta) noexcept
{
    pos_.y += delta;
    update_view_matrices();
}

void Camera::set_zoom(double zoom) noexcept
{
    zoom_ = zoom;
    update_view_matrices();
}

void Camera::update_view_matrices() noexcept
{
    view_matrix_ = glm::dmat3(1.0);
    view_matrix_[0][0] = zoom_;
    view_matrix_[1][1] = zoom_;
    view_matrix_[2][0] = -pos_.x * zoom_;
    view_matrix_[2][1] = -pos_.y * zoom_;
    inverse_view_matrix_ = glm::affineInverse(view_matrix_);
}

void Camera::zoom_in(double delta) noexcept
{
    set_zoom(zoom_ * delta);
}