/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_ellipticcylinder.hpp"

#ifdef USE_CSGJS

#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "core/geometry/cell/boundingbox.hpp"





std::shared_ptr<csgjs::Model> geom::createEllipticCylinder(
        const std::vector<double> &params,
        const math::Matrix<4> &normalToRealMatrix,
        int div,
        geom::BoundingBox bb,
        bool isFlipped)
{
//    mDebug() << "楕円柱normalToRealMatrix===" << normalToRealMatrix;
//    mDebug() << "bb===" << bb.toInputString();
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    assert(params.size() == 2);
    assert(params.at(0) > 0 && params.at(1) > 0);
    double r1 = std::sqrt(1.0/params.at(0)), r2 = std::sqrt(1.0/params.at(1));
    int slices = 8*div;
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));

    // unitCylinderは軸がz方向を向いて、半径1, 高さ±0.5の円筒なので
    // これを長半径、短半径、軸方向に拡大し、
    // z位置がbbの中心に来るように並進をかける
    auto model = std::make_shared<csgjs::Model>(csgjs::createUnitCylinder(slices));
    math::Matrix<4> mat = math::Matrix<4> {
        r1, 0, 0,                           0,
        0, r2, 0,                           0,
        0, 0,  bb.zmax() - bb.zmin(),       0,
        0, 0,  0.5*(bb.zmax()+bb.zmin()),   1,
    };
    csgjs::transformModel(model, mat.matrix());

    // 実空間へ移す
    csgjs::transformModel(model, normalToRealMatrix.matrix());
    if(isFlipped) model->flip();
//    if(!isFlipped) model->flip();
    return model;
}

#endif // end USE_CSGJS
