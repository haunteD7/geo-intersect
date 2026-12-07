#include "Geometry.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace geometry
{
namespace
{
struct Box { glm::dvec3 lo, hi; };
Box bounds(const Triangle& t)
{
    return {glm::min(t.p[0], glm::min(t.p[1], t.p[2])),
            glm::max(t.p[0], glm::max(t.p[1], t.p[2]))};
}
bool overlaps(const Box& a, const Box& b, double e)
{
    for (int k = 0; k < 3; ++k)
        if (a.hi[k] < b.lo[k] - e || b.hi[k] < a.lo[k] - e) return false;
    return true;
}
void unique_point(std::vector<glm::dvec3>& points, glm::dvec3 p, double e)
{
    for (const auto& q : points) if (glm::length(p - q) <= e) return;
    points.push_back(p);
}
std::vector<glm::dvec3> plane_cut(const Triangle& t, glm::dvec3 origin, glm::dvec3 normal, double e)
{
    std::vector<glm::dvec3> points;
    for (int i = 0; i < 3; ++i)
    {
        const auto a = t.p[i], b = t.p[(i + 1) % 3];
        const double da = glm::dot(a - origin, normal), db = glm::dot(b - origin, normal);
        if (std::abs(da) <= e) unique_point(points, a, e);
        if ((da < -e && db > e) || (da > e && db < -e))
            unique_point(points, a + (b - a) * (da / (da - db)), e);
    }
    return points;
}
// Convex polygon clipping in a common plane, including coincident base disks.
std::vector<glm::dvec3> coplanar_clip(const Triangle& a, const Triangle& b, glm::dvec3 n, double e)
{
    std::vector<glm::dvec3> polygon(a.p.begin(), a.p.end());
    for (int i = 0; i < 3 && !polygon.empty(); ++i)
    {
        const auto start = b.p[i], edge = b.p[(i + 1) % 3] - start;
        const auto inward = glm::normalize(glm::cross(n, edge));
        std::vector<glm::dvec3> output;
        for (std::size_t j = 0; j < polygon.size(); ++j)
        {
            const auto p = polygon[j], q = polygon[(j + 1) % polygon.size()];
            const double dp = glm::dot(p - start, inward), dq = glm::dot(q - start, inward);
            const bool pin = dp >= -e, qin = dq >= -e;
            if (pin) unique_point(output, p, e);
            if (pin != qin && std::abs(dp - dq) > 1e-15)
                unique_point(output, p + (q - p) * (dp / (dp - dq)), e);
        }
        polygon = std::move(output);
    }
    return polygon;
}
void add_segment(Result& r, glm::dvec3 a, glm::dvec3 b, double e)
{
    if (glm::length(a - b) <= e) { unique_point(r.contacts, a, e); return; }
    for (const auto& s : r.segments)
        if ((glm::length(a-s.a)<=e && glm::length(b-s.b)<=e) ||
            (glm::length(a-s.b)<=e && glm::length(b-s.a)<=e)) return;
    r.segments.push_back({a,b});
}
void triangle_pair(const Triangle& a, const Triangle& b, Result& r, double e)
{
    const auto na = glm::normalize(glm::cross(a.p[1]-a.p[0], a.p[2]-a.p[0]));
    const auto nb = glm::normalize(glm::cross(b.p[1]-b.p[0], b.p[2]-b.p[0]));
    auto direction = glm::cross(na,nb);
    if (glm::length(direction) < 1e-10)
    {
        if (std::abs(glm::dot(b.p[0]-a.p[0],na)) > e) return;
        auto poly = coplanar_clip(a,b,nb,e);
        double area = 0.0;
        for (std::size_t i=1; i+1<poly.size(); ++i)
            area += glm::length(glm::cross(poly[i]-poly[0],poly[i+1]-poly[0])) * 0.5;
        if (area > e*e) r.coplanar_overlap = true;
        for (const auto& p : poly) unique_point(r.contacts,p,e);
        // An area intersection is not represented as a spurious single curve.
        if (poly.size()==2) add_segment(r,poly[0],poly[1],e);
        return;
    }
    direction = glm::normalize(direction);
    auto ca = plane_cut(a,b.p[0],nb,e), cb = plane_cut(b,a.p[0],na,e);
    if (ca.empty() || cb.empty()) return;
    const auto origin = ca.front();
    auto interval = [&](const auto& points)
    {
        double low=glm::dot(points[0]-origin,direction), high=low;
        for (const auto& p : points) { const double v=glm::dot(p-origin,direction); low=std::min(low,v); high=std::max(high,v); }
        return std::array<double,2>{low,high};
    };
    const auto ia=interval(ca), ib=interval(cb);
    const double low=std::max(ia[0],ib[0]), high=std::min(ia[1],ib[1]);
    if (low <= high+e) add_segment(r,origin+direction*low,origin+direction*std::max(low,high),e);
}
// The triangulated bodies are convex. Outward half-spaces classify containment
// against the SAME polyhedra used by the intersection computation.
bool inside_mesh(const Mesh& mesh, glm::dvec3 p, double e)
{
    for (const auto& t : mesh.triangles)
    {
        const auto n=glm::normalize(glm::cross(t.p[1]-t.p[0],t.p[2]-t.p[0]));
        if (glm::dot(p-t.p[0],n)>e) return false;
    }
    return true;
}
}

bool valid(const Body& b)
{
    if (!std::isfinite(b.bottom_radius) || !std::isfinite(b.top_radius) || !std::isfinite(b.height) ||
        b.bottom_radius<=0 || b.top_radius<0 || b.top_radius>=b.bottom_radius || b.height<=0) return false;
    for (int k=0;k<3;++k) if (!std::isfinite(b.position[k]) || !std::isfinite(b.rotation[k])) return false;
    return true;
}
glm::dmat4 transform(const Body& b)
{
    auto m=glm::translate(glm::dmat4(1),b.position);
    m=glm::rotate(m,glm::radians(b.rotation.z),glm::dvec3(0,0,1));
    m=glm::rotate(m,glm::radians(b.rotation.y),glm::dvec3(0,1,0));
    return glm::rotate(m,glm::radians(b.rotation.x),glm::dvec3(1,0,0));
}
Mesh make_mesh(const Body& b, int sectors)
{
    if (!valid(b) || sectors<8 || sectors>512) throw std::invalid_argument("Invalid body or sector count (8..512)");
    Mesh mesh;
    const auto m=transform(b);
    const auto world=[&](glm::dvec3 p){return glm::dvec3(m*glm::dvec4(p,1));};
    const auto tri=[&](glm::dvec3 a,glm::dvec3 c,glm::dvec3 d)
    {
        if (glm::length(glm::cross(c-a,d-a))>1e-15) mesh.triangles.push_back({{world(a),world(c),world(d)}});
    };
    for (int i=0;i<sectors;++i)
    {
        const double a=2.0*std::acos(-1.0)*i/sectors, c=2.0*std::acos(-1.0)*(i+1)/sectors;
        const glm::dvec3 p{b.bottom_radius*std::cos(a),0,b.bottom_radius*std::sin(a)};
        const glm::dvec3 q{b.bottom_radius*std::cos(c),0,b.bottom_radius*std::sin(c)};
        const glm::dvec3 u{b.top_radius*std::cos(a),b.height,b.top_radius*std::sin(a)};
        const glm::dvec3 v{b.top_radius*std::cos(c),b.height,b.top_radius*std::sin(c)};
        tri(p,u,q); tri(q,u,v); // outward side normals
        tri({0,0,0},p,q);
        if (b.top_radius>0) tri({0,b.height,0},v,u);
        mesh.vertices.push_back(world(p)); mesh.vertices.push_back(world(u));
    }
    return mesh;
}
bool contains(const Body& b, glm::dvec3 world, double e)
{
    if (!valid(b)) return false;
    const auto p=glm::dvec3(glm::inverse(transform(b))*glm::dvec4(world,1));
    if (p.y < -e || p.y > b.height+e) return false;
    const double y=std::clamp(p.y,0.0,b.height);
    const double radius=b.bottom_radius+(b.top_radius-b.bottom_radius)*y/b.height;
    return std::hypot(p.x,p.z)<=radius+e;
}
Result intersect(const Mesh& a, const Mesh& b)
{
    Result r;
    if (a.triangles.empty() || b.triangles.empty() || a.vertices.empty() || b.vertices.empty())
        throw std::invalid_argument("Empty mesh");
    glm::dvec3 lo=a.vertices[0], hi=lo;
    for (const auto* mesh : {&a,&b}) for (const auto& p : mesh->vertices) {lo=glm::min(lo,p); hi=glm::max(hi,p);}
    const double e=1e-8*std::max(1.0,glm::length(hi-lo)); r.tolerance=e;
    std::vector<Box> boxes; for (const auto& t : b.triangles) boxes.push_back(bounds(t));
    for (const auto& ta : a.triangles)
    {
        const auto box=bounds(ta);
        for (std::size_t j=0;j<b.triangles.size();++j)
            if (overlaps(box,boxes[j],e)) triangle_pair(ta,b.triangles[j],r,e);
    }
    const bool ain=std::all_of(a.vertices.begin(),a.vertices.end(),[&](auto p){return inside_mesh(b,p,e);});
    const bool bin=std::all_of(b.vertices.begin(),b.vertices.end(),[&](auto p){return inside_mesh(a,p,e);});
    if (ain && bin) r.relation=Relation::Coincident;
    else if (ain) r.relation=Relation::FirstInsideSecond;
    else if (bin) r.relation=Relation::SecondInsideFirst;
    else if (!r.segments.empty()) r.relation=Relation::SurfaceIntersection;
    else if (!r.contacts.empty() || r.coplanar_overlap) r.relation=Relation::Contact;
    for (const auto& s : r.segments) r.length+=glm::length(s.b-s.a);
    return r;
}
const char* relation_name(Relation r)
{
    switch(r)
    {
    case Relation::Disjoint: return "Disjoint";
    case Relation::SurfaceIntersection: return "Surface intersection / edge contact";
    case Relation::Contact: return "Contact / coplanar overlap";
    case Relation::FirstInsideSecond: return "Cone inside frustum (boundary contact possible)";
    case Relation::SecondInsideFirst: return "Frustum inside cone (boundary contact possible)";
    case Relation::Coincident: return "Coincident polyhedra";
    }
    return "Unknown";
}
}
