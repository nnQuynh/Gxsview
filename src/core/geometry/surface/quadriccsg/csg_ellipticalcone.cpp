/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_ellipticalcone.hpp"

#ifdef USE_CSGJS

#include <vector>
#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "core/geometry/cell/boundingbox.hpp"

// x方向が長半径、y方向が単半径、z方向が錐軸
// a*X^2 + b*Y^2 − c*Z^2 = 0
std::shared_ptr<csgjs::Model> geom::createEllipticalCone(const std::vector<double> &params,
                                                         const math::Matrix<4> &normalToRealMatrix,
                                                         int div, geom::BoundingBox bb, bool isFlipped)
{
    double a = params.at(0), b = params.at(1), c = params.at(2);
    assert(div != 0);
    assert(a > 0 && b > 0 && c > 0);
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();

//    mDebug() << "normalToRealMatrix====" << normalToRealMatrix;
//    mDebug() << "params====" << params;
//    mDebug() << "bb====" << bb;
//    mDebug() << "isFlipped====" << isFlipped;

    // 円錐は無限の広がりを持つので、構築範囲をまず決める必要がある。
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));     // bbを標準化空間へtransformする。
    mDebug() << "transformed BB====" << bb;
    bb.expand(1.02);

    double zlen = std::max(bb.zmax(), -bb.zmin());
    // 原点に勾配1、高さ1の2シート円錐を作成
    auto cone = std::make_shared<csgjs::Model>(csgjs::createUnitCone(1, 0, div*8));
    // 楕円錐のアスペクト比を調整する行列を作成
    math::Matrix<4> trMat{
                std::sqrt(1.0/a), 0, 0, 0,
                0, std::sqrt(1.0/b), 0, 0,
                0, 0, std::sqrt(1.0/c), 0,
                0, 0, 0, 1
    };
    mDebug() << "zlen ===" << zlen;
    // サイズ調整行列をさらに作用させる。
    trMat =  trMat*math::Matrix<4> {
            zlen, 0,    0,    0,
            0,    zlen, 0,    0,
            0,    0,    zlen, 0,
            0,    0,    0,    1
    };

    // 実空間へ移動
    csgjs::transformModel(cone, (trMat*normalToRealMatrix).matrix());
    // csgjs::createUnitConeのポリゴンは内向きなのでflipedではないポリトンは裏返す必要がある。
    if(!isFlipped) cone->flip();
    return cone;
}


#endif  // end USE_CSGJS
