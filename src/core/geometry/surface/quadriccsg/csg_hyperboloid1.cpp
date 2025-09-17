/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_hyperboloid1.hpp"

#ifdef USE_CSGJS

#include <vector>
#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "core/geometry/cell/boundingbox.hpp"


// a*X^2 + b*Y^2 − c*Z^2 = 1 なる一葉双曲面のcsgモデルを作成する。(a,b,cは非負)
std::shared_ptr<csgjs::Model> geom::createHyperboloid1(const std::vector<double> &params,
                                                       const math::Matrix<4> &normalToRealMatrix,
                                                       int div,
                                                       geom::BoundingBox bb, bool isFlipped)
{
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    double a = params.at(0), b = params.at(1), c = params.at(2);
    assert(div != 0);
    assert(a > 0 && b > 0 && c > 0);
    // 一葉双曲面は無限の広がりを持つので、構築範囲をまず決める必要がある。
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));     // bbを標準化空間へtransformする。
    std::array<double, 6> range = bb.range();

    // x,yから 一葉双曲面の存在するｚ範囲をさらに絞り込める。
    double xmax2 = std::max(range[0]*range[0], range[1]*range[1]);
    double ymax2 = std::max(range[2]*range[2], range[3]*range[3]);
    double zmax2 = (a*xmax2 + b*ymax2 - 1)/c;
    if(zmax2 > 0) {
        double newZmax = std::sqrt(zmax2);
        double newZmin = -1*newZmax;
//        mDebug() << "original hyperboloid z range ===" << range[4] << range[5]
//                 << "new z range ===" << -std::sqrt(zmax2) << +std::sqrt(zmax2);
        if(range[4] < newZmin) range[4] = newZmin;
        if(range[5] > newZmax) range[5] = newZmax;
    }


//    mDebug() << "range===" << range;
    const int slices = div*8;
    const int stacks = div*8;
    // slices*stacksのサイズの2次元アレイ
    // pointsの第一引数は周方向(xy平面上)のインデックス
    // pointsの第2引数は軸方向(z方向)のインデックス
    // ここで要注意なのは径方向は0と2πが同じ位置になるので重複して追加してはならないということ。
    std::vector<std::vector<csgjs::Vertex>> points;
    const double dz = (range[5] - range[4])/stacks;
    const double dtheta = 2*math::PI/slices;
    for(int i = 0; i <= stacks; ++i) {
        double zpos = range[4] + dz*i;
        double A = std::sqrt((c*zpos*zpos + 1)/a), B = std::sqrt((c*zpos*zpos + 1)/b);
        std::vector<csgjs::Vertex> ellipsePoints;  // 同一stack上の点は楕円を描く
        for(int j = 0; j < slices; ++j) {  // 径方向は2pi=0で戻ってしまうのでj==slicesの点は追加してはならない。
            ellipsePoints.emplace_back(A*std::cos(dtheta*j), B*std::sin(dtheta*j), zpos);
        }
        points.emplace_back(std::move(ellipsePoints));
    }
//    for(const auto&vec: points) mDebug() << "points ===" << vec;
    auto model = std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(csgjs::createPolygonsFromPoints(points, false, true)));
//    std::shared_ptr<csgjs::Model> model = csgjs::createModelFromPoints(points, false, true);

    // MCNPではセルを定義するときに法線が内側を向くように定義する。
    // したがってセル表面を外から見ると裏側を描画する必要がある。
    // ゆえにMCNPとcsgjsでは表裏が逆になる。
    if(!isFlipped) model->flip();

    // 実空間へ移す
    mDebug() <<"normalToRealMatrix===" << normalToRealMatrix;
    csgjs::transformModel(model, normalToRealMatrix.matrix());


    return model;
}
#endif // end USE_CSG
