#pragma once
#include "Geometry.h"

struct Scene
{
    geometry::Body cone;
    geometry::Body frustum{1.4, 0.65, 2.5, {0.9,0.35,0.0}, {20.0,0.0,25.0}};
    geometry::Mesh cone_mesh, frustum_mesh;
    geometry::Result result;
    int sectors = 96;
    bool wireframe = false;
    bool show_bodies = true;
    bool show_hidden_curve = false;
    bool dirty = true;
    double calculation_ms = 0.0;
    void rebuild();
};
