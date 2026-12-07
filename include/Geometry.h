#pragma once

#include <glm/glm.hpp>
#include <array>
#include <string>
#include <vector>

namespace geometry
{
// Local axis is Y; position is the centre of the lower base.
struct Body
{
    double bottom_radius = 1.5;
    double top_radius = 0.0;
    double height = 3.0;
    glm::dvec3 position{0.0};
    glm::dvec3 rotation{0.0}; // Euler degrees: Rz * Ry * Rx
};
struct Triangle { std::array<glm::dvec3, 3> p; };
struct Segment { glm::dvec3 a, b; };
struct Mesh { std::vector<Triangle> triangles; std::vector<glm::dvec3> vertices; };
enum class Relation { Disjoint, SurfaceIntersection, Contact, FirstInsideSecond, SecondInsideFirst, Coincident };
struct Result
{
    Relation relation = Relation::Disjoint;
    std::vector<Segment> segments;
    std::vector<glm::dvec3> contacts;
    bool coplanar_overlap = false;
    double length = 0.0;
    double tolerance = 0.0;
};
bool valid(const Body& body);
glm::dmat4 transform(const Body& body);
Mesh make_mesh(const Body& body, int sectors);
bool contains(const Body& body, glm::dvec3 world, double tolerance = 0.0);
Result intersect(const Mesh& first, const Mesh& second);
const char* relation_name(Relation relation);
}
