/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_intersectingplanes.hpp"

#ifdef USE_CSGJS

#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "core/geometry/cell/boundingbox.hpp"

namespace {
void appendPlanePolygons(double A, double xmin, double xmax, double zmin, double zmax, std::vector<csgjs::Polygon> *polys)
{
    polys->emplace_back(csgjs::Polygon(std::vector<csgjs::Vertex>{
        csgjs::Vertex(xmin, A*xmin, zmin),
        csgjs::Vertex(xmin, A*xmin, zmax),
        csgjs::Vertex(xmax, A*xmax, zmax),
        csgjs::Vertex(xmax, A*xmax, zmin),
    }));
    polys->emplace_back(csgjs::Polygon(std::vector<csgjs::Vertex>{
        csgjs::Vertex(xmin, -A*xmin, zmax),
        csgjs::Vertex(xmin, -A*xmin, zmin),
        csgjs::Vertex(xmax, -A*xmax, zmin),
        csgjs::Vertex(xmax, -A*xmax, zmax),
    }));
}
} // end anonymous namespace

std::shared_ptr<csgjs::Model> geom::createIntersectingPlanes(const std::vector<double> &params, const math::Matrix<4> &normalToRealMatrix,
                                                    int div, geom::BoundingBox bb, bool isFlipped)
{
    (void) div;
    assert(params.size() == 1);
    assert(params.front() > 0);
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));

    // y = ±Ax
    double A = std::sqrt(params.front());
    std::vector<csgjs::Polygon> polygons;
    // 原点（標準化空間）がbbに含まれるかどうかで若干変わる
    if(bb.xmin() > 0) {
        appendPlanePolygons(A, bb.xmin(), bb.xmax(), bb.zmin(), bb.zmax(), &polygons);
    } else if(bb.xmax() < 0) {
        appendPlanePolygons(-A, bb.xmin(), bb.xmax(), bb.zmin(), bb.zmax(), &polygons);
    } else {
        appendPlanePolygons( A, 0, bb.xmax(), bb.zmin(), bb.zmax(), &polygons);
        appendPlanePolygons(-A, bb.xmin(), 0, bb.zmin(), bb.zmax(), &polygons);
    }
    auto model = std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(polygons));
    csgjs::transformModel(model, normalToRealMatrix.matrix());


    if(isFlipped) model->flip();
    return model;
}



#endif  // end USE_CSGJS
