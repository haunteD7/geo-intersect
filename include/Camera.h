#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    Camera(glm::dvec2 pos, double zoom) noexcept;
    Camera() noexcept;
    ~Camera() noexcept;

    void set_pos(glm::dvec2 pos) noexcept;
    void move(glm::dvec2 delta) noexcept;
    void move_x(double delta) noexcept;
    void move_y(double delta) noexcept;
    void set_zoom(double zoom) noexcept;
    void zoom_in(double delta) noexcept;

    glm::dvec2 get_pos() const noexcept { return pos_; }
    double get_pos_x() const noexcept { return pos_.x; }
    double get_pos_y() const noexcept { return pos_.y; }

    double get_zoom() const noexcept { return zoom_; }
    const glm::dmat3 &get_view_matrix() const noexcept { return view_matrix_; }
    const glm::dmat3 &get_inverse_view_matrix() const noexcept { return inverse_view_matrix_; }
private:
    void update_view_matrices() noexcept;

    glm::dmat3 view_matrix_;
    glm::dmat3 inverse_view_matrix_;

    glm::dvec2 pos_;
    double zoom_;
};