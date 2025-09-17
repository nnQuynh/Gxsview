/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_plane.hpp"

#ifdef USE_CSGJS

#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/math/math_utils.hpp"
#include "core/geometry/surface/plane.hpp"

std::shared_ptr<csgjs::Model> geom::createPlane(
        const std::vector<double> &params,
        const math::Matrix<4> &normalToRealMatrix,
        int div,
        geom::BoundingBox bb,
        bool isFlipped)
{
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));

    /*
     *  rank1平面なら３個、rank0平面なら１個のパラメータ
     * 3パラメータなら
     * ax + by + cz +d = 0,  a,b,cの少なくともどれか一つは非ゼロ
     *
     * 1パラメータなら
     * λx^2 = 0　→ x=0なので実質０パラメータ相当
     */
    std::shared_ptr<csgjs::Model> planeModel;
    assert(params.size() == 4 || params.size() == 1);
    if(params.size() == 4) {
        assert(std::abs(params.at(0)) > math::EPS || std::abs(params.at(1)) > math::EPS || std::abs(params.at(2)) > math::EPS);
        geom::Plane plane = geom::Plane("", math::Vector<3>{params.at(0), params.at(1), params.at(2)}, params.at(3));
        planeModel = plane.constructCsgModel(div, bb);
    } else {
        geom::Plane plane = geom::Plane("", math::Vector<3>{1, 0, 0}, 0);
        planeModel = plane.constructCsgModel(div, bb);
    }

    if(isFlipped) planeModel->flip();
    csgjs::transformModel(planeModel, normalToRealMatrix.matrix());
    return planeModel;
}


#endif
