/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_parallelplanes.hpp"

#ifdef USE_CSGJS

#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/math/math_utils.hpp"
#include "core/geometry/surface/plane.hpp"

std::shared_ptr<csgjs::Model> geom::createParallelPlanes(
        const std::vector<double> &params,
        const math::Matrix<4> &normalToRealMatrix,
        int div,
        geom::BoundingBox bb,
        bool isFlipped)
{
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    // // 陰関数は λ x^2 - k = 0  → x^2 = k/λ,    λ, k>0
    assert(params.size() == 2);
    assert(params.at(0) > 0 && params.at(1));
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));
//    mDebug() << "params===" << params;
//    mDebug() << "normalToReal===" << normalToRealMatrix;
//    mDebug() << "bb===" << bb.toInputString();
//    mDebug() << "isFlipped===" << isFlipped;
    double xpos = std::sqrt(params.at(1)/params.at(0));
    geom::Plane plusPlane("", math::Vector<3>{1, 0, 0}, xpos);
    geom::Plane minusPlane("", math::Vector<3>{-1, 0, 0}, xpos);
    auto model = plusPlane.constructCsgModel(div, bb);
    model->merge(std::move(*minusPlane.constructCsgModel(div, bb).get()));
    csgjs::transformModel(model, normalToRealMatrix.matrix());


//    csgjs::saveToVtk(*model.get(), "paraplanes0.vtk");
    if(isFlipped) model->flip();

//    csgjs::saveToVtk(*model.get(), "paraplanes1.vtk");

    return model;
}

#endif  // end use_csgjs
