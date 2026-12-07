#include "BodyRenderer.h"
#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>
#include <spdlog/spdlog.h>
#include <vector>

namespace
{
struct Vertex { glm::vec3 position, normal; };
unsigned shader(unsigned type,const char* text)
{
    const unsigned id=glCreateShader(type); glShaderSource(id,1,&text,nullptr); glCompileShader(id);
    int ok=0; glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if (!ok) {char log[2048]{}; glGetShaderInfoLog(id,2048,nullptr,log); spdlog::error("Shader: {}",log); glDeleteShader(id); return 0;}
    return id;
}
}
bool BodyRenderer::initialize(const RendererContext&)
{
    const char* vs=R"(#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
uniform mat4 vp;
out vec3 n;
void main(){n=normal; gl_Position=vp*vec4(position,1.0);}
)";
    const char* fs=R"(#version 330 core
in vec3 n;
uniform vec3 color;
uniform bool lit;
out vec4 outputColor;
void main(){float light=lit ? 0.30+0.70*abs(dot(normalize(n),normalize(vec3(0.4,0.8,0.6)))) : 1.0;
outputColor=vec4(color*light,1.0);}
)";
    const auto v=shader(GL_VERTEX_SHADER,vs), f=shader(GL_FRAGMENT_SHADER,fs);
    if (!v || !f) {if(v)glDeleteShader(v);if(f)glDeleteShader(f);return false;}
    program_=glCreateProgram();glAttachShader(program_,v);glAttachShader(program_,f);glLinkProgram(program_);
    glDeleteShader(v);glDeleteShader(f);
    int ok=0;glGetProgramiv(program_,GL_LINK_STATUS,&ok);
    if(!ok){shutdown();return false;}
    glGenVertexArrays(1,&vao_);glGenBuffers(1,&vbo_);
    glBindVertexArray(vao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(sizeof(glm::vec3)));
    glBindVertexArray(0);return true;
}
void BodyRenderer::shutdown()
{
    if(vbo_)glDeleteBuffers(1,&vbo_);if(vao_)glDeleteVertexArrays(1,&vao_);if(program_)glDeleteProgram(program_);
    vbo_=vao_=program_=0;
}
void BodyRenderer::render(const Scene& s,const Camera& c,const RendererContext&) const
{
    glUseProgram(program_);glBindVertexArray(vao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    const auto vp=c.get_proj_matrix()*c.get_view_matrix();
    glUniformMatrix4fv(glGetUniformLocation(program_,"vp"),1,GL_FALSE,glm::value_ptr(vp));
    const auto draw=[&](const std::vector<Vertex>& data,unsigned mode,glm::vec3 color,bool lit)
    {
        if(data.empty())return;
        glUniform3fv(glGetUniformLocation(program_,"color"),1,glm::value_ptr(color));
        glUniform1i(glGetUniformLocation(program_,"lit"),lit);
        glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(data.size()*sizeof(Vertex)),data.data(),GL_STREAM_DRAW);
        glDrawArrays(mode,0,static_cast<GLsizei>(data.size()));
    };
    if(s.show_bodies)
    {
        glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.0f,1.0f);
        if(s.wireframe)glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
        int index=0;
        for(const auto* mesh : {&s.cone_mesh,&s.frustum_mesh})
        {
            std::vector<Vertex> data;data.reserve(mesh->triangles.size()*3);
            for(const auto& t:mesh->triangles)
            {
                const glm::vec3 n=glm::normalize(glm::vec3(glm::cross(t.p[1]-t.p[0],t.p[2]-t.p[0])));
                for(const auto& p:t.p)data.push_back({glm::vec3(p),n});
            }
            draw(data,GL_TRIANGLES,index++==0 ? glm::vec3(0.25f,0.63f,0.91f):glm::vec3(0.94f,0.55f,0.22f),true);
        }
        glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);glDisable(GL_POLYGON_OFFSET_FILL);
    }
    if(s.show_hidden_curve)glDisable(GL_DEPTH_TEST);
    std::vector<Vertex> lines;
    for(const auto& line:s.result.segments){lines.push_back({glm::vec3(line.a),{0,1,0}});lines.push_back({glm::vec3(line.b),{0,1,0}});}
    glLineWidth(2.0f);draw(lines,GL_LINES,{1.0f,0.95f,0.25f},false);glLineWidth(1.0f);
    std::vector<Vertex> points;for(const auto& p:s.result.contacts)points.push_back({glm::vec3(p),{0,1,0}});
    glPointSize(4.0f);draw(points,GL_POINTS,{1.0f,0.95f,0.25f},false);glPointSize(1.0f);
    glEnable(GL_DEPTH_TEST);glBindVertexArray(0);glUseProgram(0);
}
