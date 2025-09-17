/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_paraboliccylinder.hpp"


#ifdef USE_CSGJS

#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/math/math_utils.hpp"

namespace {
template <class T>
void concatVecs(std::vector<T> &v1, std::vector<T> && v2)
{
    if(v2.empty()) return;
    v1.insert(v1.end(), std::make_move_iterator(v2.begin()), std::make_move_iterator(v2.end()));
}
}  // end anonymous namaspace

// 陰関数 = λx^2 + 2rz = 0, λ >0
std::shared_ptr<csgjs::Model> geom::createParabolicCylinder(
        const std::vector<double> &params,
        const math::Matrix<4> &normalToRealMatrix,
        int div,
        geom::BoundingBox bb,
        bool isFlipped)
{
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    assert(params.size() == 2);
    assert(params.at(0) > 0);
    double lambda = params.front(), r = params.at(1);
//    mDebug() << "params ===" << params;
//    mDebug() << "normalToReal ===" << normalToRealMatrix;
    int numSegments = div*8;
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));

    // early rejection
    if((r > 0 && bb.zmin() >0) || (r < 0 && bb.zmax() < 0)) return std::shared_ptr<csgjs::Model>();

    double xlower, xupper;
    if(r>0) {
        double arg = -2*r*bb.zmin()/lambda;
        assert(arg >=0 );
        xlower = std::max(-std::sqrt(arg), bb.xmin());
        xupper = std::min(std::sqrt(arg), bb.xmax());
    } else {
        double arg = -2*r*bb.zmax()/lambda;
        assert(arg >=0 );
        xlower = std::max(-std::sqrt(arg), bb.xmin());
        xupper = std::min(std::sqrt(arg), bb.xmax());
    }
    std::vector<double> xv;
    if(xlower*xupper < 0) {
        xv  = math::divideRangeByArithmeticProgression(xlower, 0, numSegments, true);
        concatVecs(xv, math::divideRangeByArithmeticProgression(0, xupper, numSegments, false));
    } else {
        xv  = math::divideRangeByArithmeticProgression(xlower, xupper, numSegments, !(xlower >= 0));
    }
    std::vector<std::vector<csgjs::Vertex>> vertDoubleArray;
    for(size_t i = 0; i < xv.size(); ++i) {
        vertDoubleArray.emplace_back(std::vector<csgjs::Vertex>{
            csgjs::Vertex(xv.at(i), bb.ymin(), -0.5*r*lambda*xv.at(i)*xv.at(i)),
            csgjs::Vertex(xv.at(i), bb.ymax(), -0.5*r*lambda*xv.at(i)*xv.at(i)),
        });
    }

    auto polys = csgjs::createPolygonsFromPoints(vertDoubleArray, false, false, (r<0));
    auto model =std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(polys));
    if(isFlipped) model->flip();
    csgjs::transformModel(model, normalToRealMatrix.matrix());
    return model;
}

#endif

