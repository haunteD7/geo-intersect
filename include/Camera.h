#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    Camera(glm::vec3 pos, float zoom = 1.0f) noexcept;
    Camera() noexcept;
    ~Camera() noexcept;

    void set_pos(glm::vec3 pos) noexcept;
    void move(glm::vec3 delta) noexcept;
    void move_x(float delta) noexcept;
    void move_y(float delta) noexcept;
    void move_z(float delta) noexcept;
    // Angles are in degrees; yaw -90 and pitch 0 look along -Z.
    void set_rotation(float yaw, float pitch) noexcept;
    void rotate(float yaw_delta, float pitch_delta) noexcept;
    void set_aspect(float aspect) noexcept;
    // Vertical FOV in degrees; clipping planes in world units.
    void set_perspective(float fov_y, float near_plane, float far_plane) noexcept;
    void set_zoom(float zoom) noexcept;
    void zoom_in(float delta) noexcept;

    glm::vec3 get_pos() const noexcept { return pos_; }
    float get_pos_x() const noexcept { return pos_.x; }
    float get_pos_y() const noexcept { return pos_.y; }
    float get_pos_z() const noexcept { return pos_.z; }
    float get_yaw() const noexcept { return yaw_; }
    float get_pitch() const noexcept { return pitch_; }
    glm::vec3 get_forward() const noexcept { return forward_; }
    glm::vec3 get_right() const noexcept { return right_; }
    glm::vec3 get_up() const noexcept { return up_; }

    // Magnification is applied to the perspective FOV, not the view matrix.
    float get_zoom() const noexcept { return zoom_; }
    float get_aspect() const noexcept { return aspect_; }
    float get_fov_y() const noexcept { return fov_y_; }
    float get_near_plane() const noexcept { return near_plane_; }
    float get_far_plane() const noexcept { return far_plane_; }
    const glm::mat4 &get_proj_matrix() const noexcept { return projection_matrix_; }
    const glm::mat4 &get_inverse_proj_matrix() const noexcept { return inverse_projection_matrix_; }
    const glm::mat4 &get_view_matrix() const noexcept { return view_matrix_; }
    const glm::mat4 &get_inverse_view_matrix() const noexcept { return inverse_view_matrix_; }
private:
    void update_view_matrices() noexcept;
    void update_projection_matrix() noexcept;

    glm::mat4 view_matrix_{1.0f};
    glm::mat4 inverse_view_matrix_{1.0f};
    glm::mat4 projection_matrix_{1.0f};
    glm::mat4 inverse_projection_matrix_{1.0f};
    glm::vec3 pos_;
    glm::vec3 forward_{0.0f, 0.0f, -1.0f};
    glm::vec3 right_{1.0f, 0.0f, 0.0f};
    glm::vec3 up_{0.0f, 1.0f, 0.0f};
    float yaw_ = -90.0f;
    float pitch_ = 0.0f;
    float zoom_ = 1.0f;
    float aspect_ = 1.0f;
    float fov_y_ = 60.0f;
    float near_plane_ = 0.1f;
    float far_plane_ = 1000.0f;
};
