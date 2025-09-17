/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "quadric.prank1.hpp"


#include "core/geometry/surface/plane.hpp"
#include "core/geometry/cell/boundingbox.hpp"

#include "quadricbs_utils.hpp"

void CalcBoundingPlaneVectors_principalRank1(const std::string &name_,
    bool isInside,
    int rankMatrix,
    math::Vector<3> pqr,
    math::Matrix<3> rotation,
    std::vector<double> eigenValues,
    double d,
    geom::Quadric::QTYPE &qtype,
    math::Matrix<4> &realToNormMatrix,
    std::vector<double> &params,
    std::vector<std::vector<std::shared_ptr<geom::Plane>>> &boundingPlaneVecs)
{
    (void) params;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using Vec3 = math::Vector<3>;
    double p = pqr.x(), q = pqr.y(), r = pqr.z();
    if(rankMatrix == 3) {
        qtype = geom::Quadric::QTYPE::PARABOLIC_CYLINDER;
        double lamb = eigenValues.at(0);
        mDebug() << name_ << "は放物柱面";
        // 放物柱面.ここではpqrのqかrはゼロ。qがゼロになるように適当に変換する。
        if(std::abs(q) > std::abs(r)) {
            // pqrのqrとrotation行列の2列3列を交換する。固有値は元々どちらもゼロ
            std::swap(q, r);
            auto col1 = rotation.colVector(0);
            auto col2 = rotation.colVector(1);
            auto col3 = rotation.colVector(2);
            rotation = math::Matrix<3>::fromColVectors({col1, col3, col2});
        }
        Vec3 translation = Vec3{p/lamb, 0, 0.5*r*(d-p*p/lamb)};
        realToNormMatrix = math::createAffineMatrix(rotation, translation, false);
        // lamb (x二次の係数)が正になるようになるように規格化
        if(lamb < 0) {
            lamb *= -1;
            r *= -1;
            isInside = !isInside;
        }
        mDebug() << "陰関数は " << lamb << "*x^2 + " << 2*r << "*z = 0" ;
        // TODO 放物面に接する面としてとりあえず原点での接面を返すが、もう少し接面は増やしても良い。
        double zfwd_dir = (r > 0) ? 1 : -1;
        if(isInside) {
            boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{0, 0, zfwd_dir}, 0)}
            };
        } else {
            // 放物柱の外側bounding surfaceは区分的に細かくくぎって定義するしか無いがとりあえずは全空間設定にしておく
            boundingPlaneVecs = bsutils::WHOLESPACE();
        }

    } else if (rankMatrix == 2) { // 平行２平面、空集合
        double k = d - p*p/eigenValues.at(0); // 定数項
        assert(std::abs(k) >  0);
        // まずxの二次の係数が正になるように規格化
        if(eigenValues.at(0) < 0) {
            eigenValues.at(0) *= -1;
            k *= -1;
            isInside = !isInside;
        }
        double lamb = eigenValues.at(0);
        realToNormMatrix = math::createAffineMatrix(rotation, Vec3{p/lamb, 0, 0});
                // ここで陰関数は λx'^2 + k = 0  (kは非ゼロ, λは非負)となっている。のでkの符号で場合分け
        if(k < 0) { // 平行2平面
            qtype = geom::Quadric::QTYPE::PARALLEL_PLANES;
            mDebug() << name_ << "は並行２平面";
            // x + ±√(-k/λ)
            auto xpvec = Vec3{1, 0, 0}, xmvec = Vec3{-1, 0, 0};
            double xpos = std::sqrt(-k/lamb);
            if(isInside) {
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>> {
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", xmvec, -xpos),
                        std::make_shared<geom::Plane>("", xpvec, -xpos)
                    }
                };
            } else {
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>> {
                    std::vector<PlanePtr>{std::make_shared<geom::Plane>("", xpvec, xpos)},
                    std::vector<PlanePtr>{std::make_shared<geom::Plane>("", xmvec, xpos)}
                };
            }
        } else {  // 空集合
            qtype = geom::Quadric::QTYPE::EMPTY_SET;
            mDebug() << name_ << "は空集合";
            bsutils::WarnEmpty(name_, 1, rankMatrix, 0);
            if(!isInside) boundingPlaneVecs = bsutils::WHOLESPACE();
        }

    } else if(rankMatrix == 1) { // １平面
        qtype = geom::Quadric::QTYPE::PLANE;
        mDebug() << name_ << "は1平面";
        realToNormMatrix = math::createAffineMatrix(rotation, Vec3{0, 0, 0});
        if(eigenValues.at(0) < 0) {
            eigenValues.at(0) *= -1;
            isInside = !isInside;
        }
        auto normal = isInside ? Vec3{-1, 0, 0} : Vec3{1, 0, 0};
        boundingPlaneVecs.emplace_back(std::vector<PlanePtr>{std::make_shared<geom::Plane>("", normal, 0)});
    } else {
        assert(!"PROGRAM_ERROR");
    }

    auto normToRealMatrix = math::inverseAffineMatrix(realToNormMatrix);
    // ここでboundingplanevecsの要素をtransform
    for(auto &planeVector: boundingPlaneVecs) {
        for(auto &plane: planeVector) plane->transform(normToRealMatrix);
    }
}
