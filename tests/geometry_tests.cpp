#include "Geometry.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
using namespace geometry;
namespace
{
int count=0;
void check(bool ok,const std::string& name){if(!ok)throw std::runtime_error(name);++count;std::cout<<"PASS "<<name<<'\n';}
Result solve(const Body& a,const Body& b,int n=96){return intersect(make_mesh(a,n),make_mesh(b,n));}
}
int main()
{
    try
    {
        Body cone;
        Body frustum{1.4,0.65,2.5,{0.9,0.35,0},{20,0,25}};
        check(valid(cone)&&valid(frustum),"valid input");
        auto invalid=frustum;invalid.height=0;check(!valid(invalid),"zero height rejected");
        invalid=frustum;invalid.top_radius=invalid.bottom_radius;check(!valid(invalid),"non-frustum rejected");
        invalid=frustum;invalid.position.x=std::nan("");check(!valid(invalid),"nonfinite rejected");
        bool threw=false;try{make_mesh(cone,2);}catch(const std::invalid_argument&){threw=true;}check(threw,"bad resolution rejected");
        check(make_mesh(cone,32).triangles.size()==64,"closed cone mesh count");
        check(make_mesh(frustum,32).triangles.size()==128,"closed frustum mesh count");
        check(contains(cone,{0,1,0})&&!contains(cone,{2,1,0}),"analytic point inclusion");
        const auto main=solve(cone,frustum);
        check(main.relation==Relation::SurfaceIntersection&&!main.segments.empty(),"oblique surface intersection");
        check(main.length>0&&std::isfinite(main.length),"finite positive curve length");
        auto far=frustum;far.position={8,0,0};far.rotation={0,0,0};
        check(solve(cone,far).relation==Relation::Disjoint,"separated bodies");
        Body small{0.2,0.1,0.3,{0,0.4,0},{0,0,0}};
        check(solve(cone,small).relation==Relation::SecondInsideFirst,"frustum strictly inside cone");
        Body big{5,4,5,{0,-1,0},{0,0,0}};
        check(solve(cone,big).relation==Relation::FirstInsideSecond,"cone strictly inside frustum");
        auto touch=frustum;touch.position={0,3,0};touch.rotation={0,0,0};
        check(solve(cone,touch).relation==Relation::Contact,"apex base point contact");
        Body co{1.4,0.65,2.5,{0,0,0},{0,0,0}};
        const auto common=solve(cone,co);
        check(common.coplanar_overlap,"coplanar lower bases flagged");
        // At y=(1.5-1.4)/(0.5-0.3)=0.5 both ideal radii are 1.25.
        double radial_error=0,y_error=0;
        int on_circle=0;
        for(const auto& s:common.segments)for(const auto& p:{s.a,s.b})
            if(std::abs(p.y-0.5)<1e-6){++on_circle;y_error=std::max(y_error,std::abs(p.y-0.5));radial_error=std::max(radial_error,std::abs(std::hypot(p.x,p.z)-1.25));}
        check(on_circle>0&&y_error<1e-6&&radial_error<0.002,"coaxial analytic circle y=0.5 radius=1.25");
        check(solve(cone,cone).relation==Relation::Coincident,"identical polyhedra");
        const auto swapped=solve(frustum,cone);
        check(std::abs(swapped.length-main.length)<1e-6,"argument symmetry length");
        auto moved_cone=cone,moved_frustum=frustum;
        moved_cone.position+=glm::dvec3(5,-2,7);moved_frustum.position+=glm::dvec3(5,-2,7);
        const auto moved=solve(moved_cone,moved_frustum);
        check(moved.relation==main.relation&&std::abs(moved.length-main.length)<1e-6,"common translation invariance");
        // Rotate the entire default scene about global Z.
        const double angle=37;
        auto rc=cone,rf=frustum;
        rc.rotation.z+=angle;rf.rotation.z+=angle;
        const auto rz=glm::rotate(glm::dmat4(1),glm::radians(angle),glm::dvec3(0,0,1));
        rc.position=glm::dvec3(rz*glm::dvec4(cone.position,1));rf.position=glm::dvec3(rz*glm::dvec4(frustum.position,1));
        const auto rotated=solve(rc,rf);
        check(rotated.relation==main.relation&&std::abs(rotated.length-main.length)<1e-6,"common rotation invariance");
        const auto n48=solve(cone,frustum,48),n192=solve(cone,frustum,192);
        std::cout<<"METRIC default length N48="<<n48.length<<" N96="<<main.length<<" N192="<<n192.length<<'\n';
        check(std::abs(n192.length-main.length)<std::abs(n192.length-n48.length),"length convergence on default scene");
        std::cout<<"TOTAL "<<count<<" passed\n";
        return 0;
    }
    catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
