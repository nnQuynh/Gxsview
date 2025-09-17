/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_hyperboloid2.hpp"
#ifdef USE_CSGJS

#include <vector>
#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/math/math_utils.hpp"

// 二葉双曲面のcsgモデルを作成する。
//a*X^2 − b*Y^2 − c*Z^2 -1 = 0
std::shared_ptr<csgjs::Model> geom::createHyperboloid2(const std::vector<double> &params,
                                                       const math::Matrix<4> &normalToRealMatrix,
                                                       int div, geom::BoundingBox bb, bool isFlipped)
{
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    assert(params.size() == 3);
    double a = params.at(0), b = params.at(1), c = params.at(2);
    assert(div != 0);
    assert(a > 0 && b > 0 && c > 0);
    mDebug() << "a,b,c===" << a << b << c;
    mDebug() << "normalToreal===" << normalToRealMatrix;
    // 2葉双曲面は無限の広がりを持つので、構築範囲をまず決める必要がある。
    // 二葉双曲面はx断面が楕円になるのでこの楕円の輪切りを重ねていく
    // (sqrt(1/a), +infty)と(-infty, -sqrt(1/a)が面の存在する範囲
    //inftyはbbでカットするので実際には。
    // (sqrt(1/a), bb.xmax), (bb.xmin, -sqrt(1/a))
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));     // bbを標準化空間へtransformする。
    mDebug() << "bb===" << bb.toInputString();
    std::array<double, 6> range = bb.range();
    // bbのy,z範囲からxの存在範囲をより狭い範囲に制限する(可能なら)。
    double tmpYMax = std::max(std::abs(bb.ymin()), std::abs(bb.ymax()));
    double tmpZMax = std::max(std::abs(bb.zmin()), std::abs(bb.zmax()));
    double tmpXMax =std::sqrt((b*tmpYMax*tmpYMax + c*tmpZMax*tmpZMax + 1.0)/a);
    if(range[0] < -tmpXMax) range[0] = -tmpXMax;
    if(range[1] > +tmpXMax) range[1] = +tmpXMax;


    const int slices = div*8;
    const int stacks = div*8;

    bb.expand(1.05);  // DEBUG

    std::vector<csgjs::Polygon> polygons;
    const double dtheta = 2.0*math::PI/slices;
    // まずｘ＋側から
    double xMin = std::sqrt(1.0/a);

    if(bb.xmax() > xMin) {  // xplus側が存在する場合
        csgjs::Vertex xplusPolar(+xMin, 0, 0);
        std::vector<std::vector<csgjs::Vertex>> plusPoints;
        // 原点最近接点で閉じているか？
        bool isClosed = bb.xmin() < xMin;
        std::vector<double> xv = math::divideRangeByArithmeticProgression(isClosed ? +xMin : bb.xmin(), bb.xmax(), stacks, true);
        for(int i = 1; i <= stacks; ++i){
            std::vector<csgjs::Vertex> ellipsePoints;  // 同一stack上の点は楕円を描く
            double numerator = a*xv.at(i)*xv.at(i) -1;
            assert(numerator > -math::EPS);
            if(numerator < 0) numerator = 0;
            double Cy = std::sqrt(numerator/b), Cz = std::sqrt(numerator/c);
            for(int j = 0; j < slices; ++j) {
                ellipsePoints.emplace_back(xv.at(i), Cy*std::cos(dtheta*j), Cz*std::sin(dtheta*j));
            }
            // ヘソのポリゴンを追加
            if(i == 1 && isClosed) {
                for(size_t j = 0; j < ellipsePoints.size(); ++j) {
                    size_t nextJindex = (j == ellipsePoints.size()-1) ? 0 : j+1;
                    polygons.emplace_back(std::vector<csgjs::Vertex>{xplusPolar, ellipsePoints.at(nextJindex), ellipsePoints.at(j)});
                }
            }
            plusPoints.emplace_back(std::move(ellipsePoints));
        }
        auto tmpPolys  = csgjs::createPolygonsFromPoints(plusPoints, false, true);
        polygons.insert(polygons.end(), std::make_move_iterator(tmpPolys.begin()), std::make_move_iterator(tmpPolys.end()));
    }
    if(bb.xmin() < -xMin) {
        csgjs::Vertex xminusPolar(-xMin, 0, 0);
        std::vector<std::vector<csgjs::Vertex>> minusPoints;
        // 原点最近接点で閉じているか？
        bool isClosed = bb.xmax() > -xMin;
        std::vector<double> xv = math::divideRangeByArithmeticProgression(bb.xmin(), isClosed ? -xMin : bb.xmax(), stacks, false);
        for(int i = 0; i < stacks; ++i){
            std::vector<csgjs::Vertex> ellipsePoints;  // 同一stack上の点は楕円を描く
            double numerator = a*xv.at(i)*xv.at(i) -1;
            assert(numerator > -math::EPS);
            if(numerator < 0) numerator = 0;
            double Cy = std::sqrt(numerator/b), Cz = std::sqrt(numerator/c);
            for(int j = 0; j < slices; ++j) {
                ellipsePoints.emplace_back(xv.at(i), Cy*std::cos(dtheta*j), Cz*std::sin(dtheta*j));
            }
            // ヘソのポリゴンを追加
            if(i == stacks-1 && isClosed) {
                for(size_t j = 0; j < ellipsePoints.size(); ++j) {
                    size_t nextJindex = (j == ellipsePoints.size()-1) ? 0 : j+1;
                    polygons.emplace_back(std::vector<csgjs::Vertex>{xminusPolar, ellipsePoints.at(j), ellipsePoints.at(nextJindex)});
                }
            }
            minusPoints.emplace_back(std::move(ellipsePoints));
        }
        auto tmpPolys = csgjs::createPolygonsFromPoints(minusPoints, false, true, false);
        polygons.insert(polygons.end(), std::make_move_iterator(tmpPolys.begin()), std::make_move_iterator(tmpPolys.end()));
    }



//    double xplusMin = std::sqrt(1.0/a);
//    csgjs::Vertex xplusPolar(xplusMin, 0, 0);
//    mDebug() << "xplusPolar====" << xplusPolar;
//    double dx = (range[1] - xplusMin)/stacks;
//    const double dtheta = 2.0*math::PI/slices;
//    mDebug() << "dtheta ===" << dtheta;
//    std::vector<std::vector<csgjs::Vertex>> plusPoints;
//    std::vector<csgjs::Polygon> polygons;
//    for(int i = 1; i <= stacks; ++i) { // i=0はヘソのところで1点に集まるからここでのpoints二次元分布には含めない
//        double xpos = xplusMin + i*dx;
//        std::vector<csgjs::Vertex> ellipsePoints;  // 同一stack上の点は楕円を描く
//        mDebug() << "arg ===" << a*xpos*xpos;
//        double Cy = std::sqrt((a*xpos*xpos-1.0)/b), Cz = std::sqrt((a*xpos*xpos-1.0)/c);
//        for(int j = 0; j < slices; ++j) {
//            ellipsePoints.emplace_back(xpos, Cy*std::cos(dtheta*j), Cz*std::sin(dtheta*j));
//        }
//        // ヘソのポリゴンを追加
//        if(i == 1) {
//            for(size_t j = 0; j < ellipsePoints.size(); ++j) {
//                size_t nextJindex = (j == ellipsePoints.size()-1) ? 0 : j+1;
//                polygons.emplace_back(std::vector<csgjs::Vertex>{xplusPolar, ellipsePoints.at(nextJindex), ellipsePoints.at(j)});
//            }
//        }
//        plusPoints.emplace_back(std::move(ellipsePoints));
//    }
//    auto polygons2 = csgjs::createPolygonsFromPoints(plusPoints, false, true);
//    polygons.insert(polygons.end(), std::make_move_iterator(polygons2.begin()), std::make_move_iterator(polygons2.end()));

    std::shared_ptr<csgjs::Model> model = std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(polygons));

    if(isFlipped) model->flip();
    csgjs::transformModel(model, normalToRealMatrix.matrix());
    csgjs::saveToStl(*model.get(), "hype2.stl");
    return model;
}

#endif  // end USE_CSGJS
