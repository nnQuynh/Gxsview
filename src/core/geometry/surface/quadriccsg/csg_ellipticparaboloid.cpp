/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_ellipticparaboloid.hpp"

#ifdef USE_CSGJS

#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/math/math_utils.hpp"

// params {λ, μ, r}
//λX^2 + μY^2 + 2rZ = 0  λ,μ > 0, r≠0。r<0なら下に凸で上に無限、r < 0ならその逆
// (x/a)^2 + (y/b)^2 = -2rZ とも
std::shared_ptr<csgjs::Model> geom::createEllipticParaboloid(
        const std::vector<double> &params,
        const math::Matrix<4> &normalToRealMatrix,
        int div,
        geom::BoundingBox bb,
        bool isFlipped)
{
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    assert(params.size() == 3);
    assert(params.at(0) > 0 && params.at(1) > 0);
//    double a = std::sqrt(1.0/params.at(0)), b = std::sqrt(1.0/params.at(1));
    double r = params.at(2);
    mDebug() << "params" << params;
    mDebug() << "normalToReal===" << normalToRealMatrix;

    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));
    int slices = 8*div, stacks = 8*div;
    double zmin = (r < 0) ? std::max(bb.zmin(), 0.0) : bb.zmin();
    double zmax = (r < 0) ? bb.zmax()                  : std::min(bb.zmax(), 0.0);

    std::vector<double> zv = math::divideRangeByArithmeticProgression(zmin, zmax, slices, r < 0);
    // r>0のときは反転させて、zv.front()に極値がくるようにする。
    if(r > 0) std::reverse(zv.begin(), zv.end());
    double dtheta = 2.0*math::PI/slices;
    std::vector<std::vector<csgjs::Vertex>> points;
    std::vector<csgjs::Polygon> polarPolys;
    points.reserve(stacks);
    using VertVec = std::vector<csgjs::Vertex>;
    for(int i = stacks; i >= 1; --i) { // i=0は極値の点なのでここではpolygonを作らない
        double zpos = zv.at(i);
        std::vector<csgjs::Vertex> pointsOnASlice;
        for(int j = 0; j < slices; ++j) {
            double theta = j*dtheta;
            double numerator = std::abs(2*r*zpos);
            double Rx = std::sqrt(numerator/params.at(0));
            double Ry = std::sqrt(numerator/params.at(1));
            pointsOnASlice.emplace_back(Rx*std::cos(theta), Ry*std::sin(theta),zpos);
        }
        // 極ポリゴンの作成
        if(i == 1) {
            csgjs::Vertex polar(0,0,zv.front());
            for(size_t j = 0; j < pointsOnASlice.size(); ++j) {
                size_t nextIndex = (j == pointsOnASlice.size()-1) ? 0 : j+1;
                polarPolys.emplace_back(VertVec{polar, pointsOnASlice.at(j), pointsOnASlice.at(nextIndex)});
            }
        }

        points.emplace_back(std::move(pointsOnASlice));
    }
    auto polygons = csgjs::createPolygonsFromPoints(points, false, true);
    polygons.insert(polygons.end(), std::make_move_iterator(polarPolys.begin()), std::make_move_iterator(polarPolys.end()));
    auto model = std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(std::move(polygons)));
    csgjs::transformModel(model, normalToRealMatrix.matrix());
    // 上記ポリゴンはr<0の時の作り方なのでr>0なら裏返す
    if(isFlipped != (r>0)) model->flip();
    return model;
}

#endif  // end use_csgjs
