/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_ellipsoid.hpp"
#ifdef USE_CSGJS

#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "core/geometry/cell/boundingbox.hpp"

std::shared_ptr<csgjs::Model> geom::createEllipsoid(const std::vector<double> &params, const math::Matrix<4> &normalToRealMatrix,
                                                    int div, const geom::BoundingBox &bb, bool isFlipped)
{
    assert(params.size()==3);
    assert(params.at(0) > 0 && params.at(1) > 0 && params.at(2));
    // TODO bbでカットされる領域をslicesとstacks分割すれば描画品質は向上する。
    // それまではbbは使わない
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();

    const int slices = div*8;
    const int stacks = div*8;
    auto model = std::make_shared<csgjs::Model>(csgjs::createSphere(csgjs::Vector(0,0,0), 1, slices, stacks));
    // まず球を拡大縮小して楕円体を造る。
    double r1 = std::sqrt(1.0/params.at(0)), r2 = std::sqrt(1.0/params.at(1)), r3 = std::sqrt(1.0/params.at(2));
    math::Matrix<4> mat {
        r1, 0, 0, 0,
        0, r2, 0, 0,
        0, 0, r3, 0,
        0, 0, 0, 1,
    };
    csgjs::transformModel(model, mat.matrix());
    // 実空間へ移す
    csgjs::transformModel(model, normalToRealMatrix.matrix());
    // createSphereは球の内側ポリゴンなので、外側(非flipped)ポリゴンは反転させる必要がある。
    if(!isFlipped) model->flip();
    return model;
}

#endif  // end USE_CSGJS
