/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "csg_hyperbolicparaboloid.hpp"

#ifdef USE_CSGJS

#include "component/csgjs-cpp/csgjs.hpp"
#include "component/csgjs-cpp/csgjs_utils.hpp"
#include "component/csgjs-cpp/csgjspolygon.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/math/math_utils.hpp"

namespace {
using VertVV = std::vector<std::vector<csgjs::Vertex>>;

template <class T>
void concatVecs(std::vector<T> &v1, std::vector<T> && v2)
{
    if(v2.empty()) return;
    v1.insert(v1.end(), std::make_move_iterator(v2.begin()), std::make_move_iterator(v2.end()));
}


}

//  z>0 領域でのポリゴン格子点を作成して返す。
std::pair<VertVV, VertVV> createPointArrays(
        double lambda, double mu, double r,
        const geom::BoundingBox &bb, double zmin, double zmax,
        int slices, int nzSegments
        )
{
    assert(zmin < zmax);
//    assert(zmin >= 0);
    //z=0近傍の曲率が大きくなるので格子間隔が0近傍で狭くなるように調整
//    std::vector<double> zv = math::divideRangeByArithmeticProgression(zmin, zmax, nzSegments, false);  // DEBUG
    std::vector<double> zv = math::divideRangeByArithmeticProgression(zmin, zmax, nzSegments, true);


    // z座標が非ゼロになったところから双曲柱を作り始める
    size_t startIndex = zv.size() + 1;

    for(size_t index = 0; index < zv.size(); ++index) {
        if(zv.at(index) > math::EPS) {
            startIndex = index;
            break;
        }
    }
    std::pair<VertVV, VertVV> retPair;
    VertVV *pointsArrayPlus = &(retPair.first);
    VertVV *pointsArrayMinus = &(retPair.second);  // y+, y-部分の点群

    for(size_t i = startIndex; i < zv.size(); ++i) {
        std::vector<csgjs::Vertex> pointsPlus, pointsMinus;
        double Rx = std::sqrt(std::abs(2*r*zv.at(i))/lambda);
        double Ry = std::sqrt(std::abs(2*r*zv.at(i))/mu);
        // 媒介変数thetaの上限下限,面は2ピースあるので上限下限は別々の値を使う。
        double thetaMin, thetaMax;
        /*
         *  媒介変数の上限と下限を設定。
         * θ=0に必ず格子点が来るように上限と下限の絶対値は等しくする。
         */
        if(r>0 ) {
            // 媒介変数の範囲は上限下限対象に、複数ピース間で共通の値を取る。
            // 描画品質よりロバストさのため。たとえばピースの片方がz方向で切れた場合、
            // 確実に断面を閉じる処理が必要となってしまう。これは面倒なのでいつも全体を描画するようにする。
            double ymaxAbs = std::max(std::abs(bb.ymin()), std::abs(bb.ymax()));
            thetaMax = std::max(std::asinh(bb.xmax()/Rx), ymaxAbs/Ry > 1 ? std::acosh(ymaxAbs/Ry) : 0);
            thetaMin = std::min(std::asinh(bb.xmin()/Rx), ymaxAbs/Ry > 1 ? -std::acosh(ymaxAbs/Ry) : 0);
            thetaMax = std::max(std::abs(thetaMax), std::abs(thetaMin));
            thetaMin = -1*thetaMax;
        } else {
            double xmaxAbs = std::max(std::abs(bb.xmin()), std::abs(bb.xmax()));
            thetaMax = std::max(std::asinh(bb.ymax()/Rx), xmaxAbs/Ry > 1 ? std::acosh(xmaxAbs/Ry) : 0);
            thetaMin = std::min(std::asinh(bb.ymin()/Rx), xmaxAbs/Ry > 1 ? -std::acosh(xmaxAbs/Ry) : 0);
            thetaMax = std::max(std::abs(thetaMax), std::abs(thetaMin));
            thetaMin = -1*thetaMax;
        }

//        mDebug();
        double dtheta = 2*thetaMax/slices;
        for(int j = 0; j <= slices; ++j) {
            double theta = thetaMin + dtheta*j;
            if(r > 0) {
                pointsPlus.emplace_back(Rx*std::sinh(theta), Ry*std::cosh(theta), zv.at(i));
                pointsMinus.emplace_back(Rx*std::sinh(theta), -Ry*std::cosh(theta), zv.at(i));
            } else {
                pointsPlus.emplace_back(Rx*std::cosh(theta), Ry*std::sinh(theta), zv.at(i));
                pointsMinus.emplace_back(-Rx*std::cosh(theta), Ry*std::sinh(theta), zv.at(i));
            }
        }
//        mDebug() << "pointsPlus===" << pointsPlus;
//        mDebug() << "pointsMinus===" << pointsMinus;
        pointsArrayPlus->emplace_back(std::move(pointsPlus));
        pointsArrayMinus->emplace_back(std::move(pointsMinus));
    }
    return retPair;

}

std::vector<csgjs::Polygon> createZplusPart(
        double lambda, double mu, double r,
        const geom::BoundingBox &bb, double zmin, double zmax,
        int slices, int nzSegments, bool closeBottom
        )
{
    using VertVec = std::vector<csgjs::Vertex>;
//    using VertVV = std::vector<std::vector<csgjs::Vertex>>;
    std::pair<VertVV, VertVV> pointArrays
            = createPointArrays(lambda, mu, r, bb, zmin, zmax, slices, nzSegments);
    // z=0平面では双曲線の媒介変数表示はできない(端点以外の格子点は原点に縮約される)ので
    // 直線上に格子点を配置して端部を閉じる
    std::vector<csgjs::Polygon> bPolysPlus, bPolysMinus;
    if(closeBottom) {
        const std::vector<csgjs::Vertex> &pointsPlus = pointArrays.first.front();
        const std::vector<csgjs::Vertex> &pointsMinus = pointArrays.second.front();
        csgjs::Vertex origin(0,0,0);
        for(size_t j = 0; j < pointsPlus.size()-1; ++j) {
            bPolysPlus.emplace_back(VertVec{origin,  pointsPlus.at(j), pointsPlus.at(j+1)});
        }
        csgjs::Vertex xminCornerP(pointsPlus.front().pos.x, pointsPlus.front().pos.y, 0);
        csgjs::Vertex xmaxCornerP(pointsPlus.back().pos.x, pointsPlus.back().pos.y, 0);

        // その他の隙間を埋める
        bPolysPlus.emplace_back(VertVec{origin, xminCornerP, pointsPlus.front()});
        bPolysPlus.emplace_back(VertVec{origin, pointsPlus.back(), xmaxCornerP});

        // minusピースも同様
        for(size_t j = 0; j < pointsMinus.size()-1; ++j) {
            bPolysMinus.emplace_back(VertVec{origin, pointsMinus.at(j+1), pointsMinus.at(j)});
        }
        csgjs::Vertex xminCornerM(pointsMinus.front().pos.x, pointsMinus.front().pos.y, 0);
        csgjs::Vertex xmaxCornerM(pointsMinus.back().pos.x, pointsMinus.back().pos.y, 0);
        bPolysMinus.emplace_back(VertVec{origin, pointsMinus.front(), xminCornerM});
        bPolysMinus.emplace_back(VertVec{origin, xmaxCornerM, pointsMinus.back()});
    }

    std::vector<csgjs::Polygon> polys;
    auto tmpPlus = csgjs::createPolygonsFromPoints(pointArrays.first, false, false, true);
    polys.insert(polys.end(), std::make_move_iterator(tmpPlus.begin()), std::make_move_iterator(tmpPlus.end()));
    polys.insert(polys.end(), std::make_move_iterator(bPolysPlus.begin()), std::make_move_iterator(bPolysPlus.end()));

    auto tmpMinus = csgjs::createPolygonsFromPoints(pointArrays.second, false, false, false);
    polys.insert(polys.end(), std::make_move_iterator(tmpMinus.begin()), std::make_move_iterator(tmpMinus.end()));
    polys.insert(polys.end(), std::make_move_iterator(bPolysMinus.begin()), std::make_move_iterator(bPolysMinus.end()));

    return polys;
}


// params {λ, μ, r}
//λX^2 - μY^2 + 2rZ = 0  λ,μ > 0, r≠0。
std::shared_ptr<csgjs::Model> geom::createHyperbolicParaboloid(
        const std::vector<double> &params,
        const math::Matrix<4> &normalToRealMatrix,
        int div,
        geom::BoundingBox bb,
        bool isFlipped)
{
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();
    using VertVec = std::vector<csgjs::Vertex>;
    assert(params.size() == 3);
    assert(params.at(0) > 0 && params.at(1) > 0);
    assert(std::abs(params.at(2)) > math::EPS);
//    mDebug() << "params===" << params;
//    mDebug() << "normalToReal===" << normalToRealMatrix;
    int numZSegments = div*8, slices = div*8;
    double lambda = params.at(0), mu = params.at(1), r = params.at(2);
    bb.transform(math::inverseAffineMatrix(normalToRealMatrix));
    bb.expand(1.05);

//    bb = geom::BoundingBox(200);

    mDebug() << "bb===" << bb.toInputString();

    std::shared_ptr<csgjs::Model> model;


    // z>0のみ、z<0のみはできた。デバッグ用に一時コメントアウトする。
    if(bb.zmin() > 0) {
        // bbが原点を含まずｚの正側にある
        // csgのbool演算はz=0平面を含めると何故か安定するのでとりあえず最後の引数はtrueにする。
//      std::vector<csgjs::Polygon>  polys = createZplusPart(lambda, mu, r, bb, bb.zmin()*0.5, bb.zmax()*2, slices, numZSegments, true);
        std::vector<csgjs::Polygon> polys = createZplusPart(lambda, mu, r, bb, 0, bb.zmax(), slices, numZSegments, true);
        model = std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(polys));

    } else if(bb.zmax() < 0) {
        // 原点を含まない場合接続問題は出ないので、適当な変換(z軸90度、x軸180度、表裏逆転)で作成すれば良い。
//        std::vector<csgjs::Polygon> polys = createZplusPart(mu, lambda, r, bb, -bb.zmax(), -bb.zmin(), slices, numZSegments, true); // zmin=0にしないと不安定
        std::vector<csgjs::Polygon>  polys = createZplusPart(mu, lambda, r, bb, 0, -bb.zmin(), slices, numZSegments, true);
        model = std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(polys));
        auto mat = math::Matrix<4> {
                0, 1, 0, 0,
                -1, 0, 0, 0,
                0, 0, 1, 0,
                0, 0, 0, 1
        }*math::Matrix<4>{
                1, 0, 0, 0,
                0, -1, 0, 0,
                0, 0, -1, 0,
                0, 0, 0, 1
        };
        model->flip();
        csgjs::transformModel(model, mat.matrix());
//    }
    } else {
        std::vector<csgjs::Polygon> polys;

        // とりあえず+z, -z部分の点群を作成する。
        std::pair<VertVV, VertVV> zPlusPointsPair
                = createPointArrays(lambda, mu, r, bb, 0, bb.zmax(), slices, numZSegments);
        double lammu_sq = std::sqrt(lambda/mu);
        // z=0平面に隣接するポリゴンでzマイナス、zプラス領域を接続する。
        const csgjs::Vertex ORIGIN(0,0,0);
        std::vector<csgjs::Polygon> bPolysPlus1, bPolysPlus2, bPolysMinus1, bPolysMinus2;;
        const std::vector<csgjs::Vertex> &pointsPlus1 = zPlusPointsPair.first.front();
        for(size_t j = 0; j < pointsPlus1.size()-1; ++j) {
            bPolysPlus1.emplace_back(VertVec{ORIGIN,  pointsPlus1.at(j), pointsPlus1.at(j+1)});
        }
        csgjs::Vertex XminYmaxP(pointsPlus1.front().pos.x, -lammu_sq*pointsPlus1.front().pos.x, 0);
        csgjs::Vertex XmaxYmaxP(pointsPlus1.back().pos.x, lammu_sq*pointsPlus1.back().pos.x, 0);
        // その他の隙間を埋める
        bPolysPlus1.emplace_back(VertVec{ORIGIN, XminYmaxP, pointsPlus1.front()});
        bPolysPlus1.emplace_back(VertVec{ORIGIN, pointsPlus1.back(), XmaxYmaxP});

        // y軸マイナス側ピースも同様
        const std::vector<csgjs::Vertex> &pointsPlus2 = zPlusPointsPair.second.front();
        for(size_t j = 0; j < pointsPlus2.size()-1; ++j) {
            bPolysPlus2.emplace_back(VertVec{ORIGIN, pointsPlus2.at(j+1), pointsPlus2.at(j)});
        }
        csgjs::Vertex XminYminP(pointsPlus2.front().pos.x, lammu_sq*pointsPlus2.front().pos.x, 0);
        csgjs::Vertex XmaxYminP(pointsPlus2.back().pos.x, -lammu_sq*pointsPlus2.back().pos.x, 0);
        bPolysPlus2.emplace_back(VertVec{ORIGIN, pointsPlus2.front(), XminYminP});
        bPolysPlus2.emplace_back(VertVec{ORIGIN, XmaxYminP, pointsPlus2.back()});

        concatVecs(polys, std::move(bPolysPlus1));
        concatVecs(polys, std::move(bPolysPlus2));
        concatVecs(polys, csgjs::createPolygonsFromPoints(zPlusPointsPair.first, false, false, true));
        concatVecs(polys, csgjs::createPolygonsFromPoints(zPlusPointsPair.second, false, false, false));
        model = std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(polys));

        // -z部分はaffine変換する
        std::pair<VertVV, VertVV> zMinusPointsPair
                = createPointArrays(mu, lambda, r, bb, 0, -bb.zmin(), slices, numZSegments);
        auto mat = (math::Matrix<4> {
                        0, 1, 0, 0,
                        -1, 0, 0, 0,
                        0, 0, 1, 0,
                        0, 0, 0, 1
                    }*math::Matrix<4>{
                        1, 0, 0, 0,
                        0, -1, 0, 0,
                        0, 0, -1, 0,
                        0, 0, 0, 1
                    }).matrix();
        for(auto &vec: zMinusPointsPair.first) for(auto &v: vec) csgjs::transformVertex(v, mat);
        for(auto &vec: zMinusPointsPair.second) for(auto &v: vec) csgjs::transformVertex(v, mat);
        // この時点ではzMinusPointsでつくられるポリゴンは裏返っている。
        // model構築後に裏返すので、z=0に隣接するポリゴンはウラ面で作る
        // z <0 領域のy+側
        const std::vector<csgjs::Vertex> &pointsMinus1 = zMinusPointsPair.first.front();
        for(size_t j = 0; j < pointsMinus1.size()-1; ++j) {
            bPolysMinus1.emplace_back(VertVec{ORIGIN,  pointsMinus1.at(j), pointsMinus1.at(j+1)});
        }
        bPolysMinus1.emplace_back(VertVec{ORIGIN, XminYmaxP, pointsMinus1.front()});
        bPolysMinus1.emplace_back(VertVec{ORIGIN, pointsMinus1.back(), XminYminP});

        // z <0 領域のy-側
        const std::vector<csgjs::Vertex> &pointsMinus2 = zMinusPointsPair.second.front();
        for(size_t j = 0; j < pointsMinus2.size()-1; ++j) {
            bPolysMinus2.emplace_back(VertVec{ORIGIN, pointsMinus2.at(j+1), pointsMinus2.at(j)});
        }
        bPolysMinus2.emplace_back(VertVec{ORIGIN, pointsMinus2.front(), XmaxYmaxP});
        bPolysMinus2.emplace_back(VertVec{ORIGIN, XmaxYminP, pointsMinus2.back()});

        std::vector<csgjs::Polygon> polys2;
        concatVecs(polys2, std::move(bPolysMinus1));
        concatVecs(polys2, std::move(bPolysMinus2));
        concatVecs(polys2, csgjs::createPolygonsFromPoints(zMinusPointsPair.first, false, false, true));
        concatVecs(polys2, csgjs::createPolygonsFromPoints(zMinusPointsPair.second, false, false, false));
        auto model2 = std::make_shared<csgjs::Model>(csgjs::Model::fromPolygons(polys2));
        model2->flip();
        model->merge(std::move(*model2.get()));

    }

    csgjs::transformModel(model, normalToRealMatrix.matrix());
    if(isFlipped) {
        model->flip();
//        csgjs::saveToVtk(*model.get(), "aaa.vtk");
    } else {
//        csgjs::saveToVtk(*model.get(), "bbb.vtk");
    }

    return model;
}



#endif
