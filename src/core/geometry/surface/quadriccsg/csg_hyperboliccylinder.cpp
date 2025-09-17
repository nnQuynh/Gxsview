/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_hyperboliccylinder.hpp"

#ifdef USE_CSGJS
#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/math/math_utils.hpp"

// HC means HyperbolicCylinder
std::vector<csgjs::Polygon> createHCPolys(const std::vector<double> &xv, double lambda, double myu, double z1, double z2)
{
    std::vector<csgjs::Polygon> polygons;
    // ｘ負側双曲柱がBBで部分的に切れている場合
    std::vector<std::vector<csgjs::Vertex>> pointsPlus, pointsMinus;  // 双曲面y軸プラス側とマイナス側の部分の点群
    std::vector<csgjs::Vertex> pointsOnAStackPlus1, pointsOnAStackMinus1;
    for(size_t i = 0; i < xv.size(); ++i) {
        double x = xv.at(i);
        double yvalue = (lambda*x*x - 1.0)/myu;
        yvalue = (yvalue < 0) ? 0 : std::sqrt(yvalue);
        pointsOnAStackPlus1.emplace_back(x, +yvalue, z2);
        pointsOnAStackMinus1.emplace_back(x, -yvalue, z1);
    }
    pointsPlus.emplace_back(std::move(pointsOnAStackPlus1));
    pointsMinus.emplace_back(std::move(pointsOnAStackMinus1));

    std::vector<csgjs::Vertex> pointsOnAStackPlus2, pointsOnAStackMinus2;
    for(size_t i = 0; i < xv.size(); ++i) {
        double x = xv.at(i);
        double yvalue = (lambda*x*x - 1.0)/myu;
        yvalue = (yvalue < 0) ? 0 : std::sqrt(yvalue);
        pointsOnAStackPlus2.emplace_back(x, +yvalue, z1);
        pointsOnAStackMinus2.emplace_back(x, -yvalue, z2);
    }
    pointsPlus.emplace_back(std::move(pointsOnAStackPlus2));
    pointsMinus.emplace_back(std::move(pointsOnAStackMinus2));

    std::vector<csgjs::Polygon> poly1 = csgjs::createPolygonsFromPoints(pointsPlus, false, false);
    std::vector<csgjs::Polygon> poly2 = csgjs::createPolygonsFromPoints(pointsMinus, false, false);
    polygons.insert(polygons.end(), std::make_move_iterator(poly1.begin()), std::make_move_iterator(poly1.end()));
    polygons.insert(polygons.end(), std::make_move_iterator(poly2.begin()), std::make_move_iterator(poly2.end()));
    return polygons;
}







// λx^2 - μy^2 -1 = 0  {λ、μ} > 0
// x^2/a^2  - y^2/b^2 = 0
std::shared_ptr<csgjs::Model> geom::createHyperbolicCylinder(
        const std::vector<double> &params,
        const math::Matrix<4> &normalToRealMatrix,
        int div, geom::BoundingBox bb,
        bool isFlipped)
{
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    assert(params.size() == 2);
    assert(params.at(0) > 0 && params.at(1) > 0);
    double lambda = params.at(0), myu = params.at(1);
    double a = std::sqrt(1.0/lambda);
//    double b = std::sqrt(1.0/myu);
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));

    /*
     * BBが双曲面の
     * １．x負側にあり、y=0点を含まない
     * ２．x負側にあり、y=0点を含む
     * ３．x正側にあり、y=0点を含まない
     * ４．x正側にあり、y=0点を含む
     * ５．x正負両側に跨る
     *
     * の５通り。５．は２かつ４
     */
    int slices = div*8;
    std::vector<csgjs::Polygon> polygons;

    // x負の側
    if(bb.xmin() < -a) {
        auto xmv = math::divideRangeByArithmeticProgression(bb.xmin(), std::min(-a, bb.xmax()), slices, false);
        polygons = createHCPolys(xmv, lambda, myu, bb.zmin(), bb.zmax());
    }
    // x正の側
    if(bb.xmax() > +a) {
        auto xpv = math::divideRangeByArithmeticProgression(std::max(+a, bb.xmin()), bb.xmax(),  slices, true);
        std::vector<csgjs::Polygon> tmp = createHCPolys(xpv, lambda, myu, bb.zmin(), bb.zmax());
        polygons.insert(polygons.end(), std::make_move_iterator(tmp.begin()), std::make_move_iterator(tmp.end()));
    }
    auto model = std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(polygons));
    csgjs::transformModel(model, normalToRealMatrix.matrix());
    if(isFlipped) model->flip();
    return model;
}


#endif  // end USE_CSGJS
