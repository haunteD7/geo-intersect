#include "Scene.h"
#include <chrono>
void Scene::rebuild()
{
    const auto start=std::chrono::steady_clock::now();
    cone_mesh=geometry::make_mesh(cone,sectors);
    frustum_mesh=geometry::make_mesh(frustum,sectors);
    result=geometry::intersect(cone_mesh,frustum_mesh);
    calculation_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    dirty=false;
}
