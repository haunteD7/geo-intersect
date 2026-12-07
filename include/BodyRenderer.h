#pragma once
#include "Scene.h"
#include "Camera.h"
#include "RendererContext.h"
class BodyRenderer
{
public:
    bool initialize(const RendererContext&);
    void shutdown();
    void begin_frame() const {}
    void end_frame() const {}
    void render(const Scene&,const Camera&,const RendererContext&) const;
private:
    unsigned program_=0, vao_=0, vbo_=0;
};
