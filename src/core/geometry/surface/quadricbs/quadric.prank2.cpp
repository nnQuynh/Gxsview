/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "quadric.prank2.hpp"

#include "core/geometry/surface/plane.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "quadricbs_utils.hpp"



void CalcBoundingPlaneVectors_principalRank2(const std::string &name_, bool isInside,
    int rankMatrix, const math::Vector<3> &pqr,
    const math::Matrix<3> &rotation,
    std::vector<double> eigenValues, double d,
    geom::Quadric::QTYPE &qtype, math::Matrix<4> &realToNormMatrix, std::vector<double> &params,
    std::vector<std::vector<std::shared_ptr<geom::Plane>>> &boundingPlaneVecs)
{
    (void) params;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using Vec3 = math::Vector<3>;

    auto IsNonzeroPositive = [](double d) {return d > math::EPS;};
    double p = pqr.x(), q = pqr.y(), r = pqr.z();

    if(rankMatrix == 4) {  // 楕円 or 双曲放物面
        mDebug() << name_ << "は楕円/双曲放物面";
        // a1*x^2 + a2*y^2 + 2*r*z = 0 に帰着される。
        math::Vector<3> translation
            = math::Vector<3>{
                  p/eigenValues.at(0),
                  q/eigenValues.at(1),
                  0.5/r*(d - p*p/eigenValues.at(0) - q*q/eigenValues.at(1))
              }*rotation.transposed();
        realToNormMatrix = math::createAffineMatrix(rotation, translation, false);

        // rは正負どちらもあり得て、楕円放物面がｚの＋側に広がりを持つか-側に広がりを持つかの違い
        //ここで楕円放物面か双曲放物面か判定。2個の固有値が同符号なら楕円
        if(eigenValues.at(0)*eigenValues.at(1) > 0) {
            qtype = geom::Quadric::QTYPE::ELLIPTIC_PARABOLOID;
            // 楕円放物面
            // x, yの係数を正に揃える。この時符号を反転させるなら内外も反転する
            if(eigenValues.at(0)< 0) {
                eigenValues.at(0) *= -1.0;
                eigenValues.at(1) *= -1.0;
                r *= -1;
                isInside = !isInside;
            }
            mDebug() << "楕円放物面の " << (isInside ? "内側": "外側");
            double lamb = eigenValues.at(0), mu = eigenValues.at(1);
            // λ*x^2 + μ*y^2 + 2*rz = 0  但し λμは非負、rは任意
            mDebug() << "Implicit function === " << lamb << "*x^2 + " << mu << "*y^2 +" << 2*r << "*z = 0";
            double signr = r > 0 ? 1: -1; // rが負ならｚ上方に広がり、rが正ならz下方へひろがるので方向調整
            if(isInside) {
                mDebug() << "45度接点のx,z=======" << +0.5*r*signr/lamb << -0.25*r/lamb;
                mDebug() << "84度接点のx,z=======" << +5*r*signr/lamb << -25*r/lamb;

                // 楕円放物面内側を内包する自明なBounding surfaceは原点での接面だけだが、45度と84.9度(atan(10)で接する面も追加した
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", Vec3{ 0,  0, -1.0*signr}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{-1,  0, -1.0*signr}, math::Point{ r*signr/lamb, 0, -0.5*r/lamb}, false),
                        std::make_shared<geom::Plane>("", Vec3{+1,  0, -1.0*signr}, math::Point{-r*signr/lamb, 0, -0.5*r/lamb}, false),
                        std::make_shared<geom::Plane>("", Vec3{-10, 0, -1.0*signr}, math::Point{  +10*r*signr/lamb, 0, -50.0*r/lamb}, false),
                        std::make_shared<geom::Plane>("", Vec3{+10, 0, -1.0*signr}, math::Point{  -10*r*signr/lamb, 0, -50.0*r/lamb}, false),
                        std::make_shared<geom::Plane>("", Vec3{ 0, -1, -1.0*signr}, math::Point{0, +r*signr/mu, -0.5*r/mu}, false),
                        std::make_shared<geom::Plane>("", Vec3{ 0, +1, -1.0*signr}, math::Point{0, -r*signr/mu, -0.5*r/mu}, false),
                        std::make_shared<geom::Plane>("", Vec3{ 0, -10, -1.0*signr}, math::Point{0,   +10*r*signr/mu, -50*r/mu}, false),
                        std::make_shared<geom::Plane>("", Vec3{ 0, +10, -1.0*signr}, math::Point{0,   -10*r*signr/mu, -50*r/mu}, false),
                    }
                };
            } else {
                // 楕円放物面外側を定義するBouding面の組み合わせは無限通りにある。
                // 楕円面と違って体積最大などという制約条件はあり得ないというのが難点
                // ゆえに楕円放物面外側のBoundingSurfaceは全空間を内包する面セットとする。
                /*
                 * 一応適当に区分わけしてORで結ぶ方法はある。
                 *
                 */
                auto it1 = eigenValues.cbegin(), it2 = eigenValues.cbegin()+2;
                auto numPositiveValues = static_cast<int>(std::count_if(it1, it2, IsNonzeroPositive));
                bsutils::WarnNoPlane(name_, "Hyperbolic paraboloid", 2, rankMatrix, numPositiveValues);
                boundingPlaneVecs = bsutils::WHOLESPACE();
            }
        } else {
            // 双曲放物面
            qtype = geom::Quadric::QTYPE::HYPERBOLIC_PARABOLOID;
            mDebug() << "双曲放物面";
            // 双曲放物面のboundingPlaneは複雑なので、暫定的に全空間をセット
            auto it1 = eigenValues.cbegin(), it2 = eigenValues.cbegin()+2;
            auto numPositiveValues = static_cast<int>(std::count_if(it1, it2, IsNonzeroPositive));
            boundingPlaneVecs = bsutils::WHOLESPACE();
            bsutils::WarnNoPlane(name_, "outside/inside of elliptic paraboloid", 2, rankMatrix, numPositiveValues);
        }



    } else if(rankMatrix == 3) {  // 楕円/双曲柱面";
        // rank(A)=2, rank(~A) = 3
        mDebug() << name_ << "は楕円/双曲柱面/空集合";
        // rank1 が2なので固有値は2個。二次の係数も2個
        // a1*x^2 + a2*y^2 + d = 0 型に帰着される
        math::Vector<3> translation
            = math::Vector<3>{
                  p/eigenValues.at(0),
                  q/eigenValues.at(1),
                  0  // z方向には対称かつ無限に続くので並進はしてもしなくても変わらない。
              }*rotation.transposed(); // 後ろからの作用なのでtransposedさせたものを適用

        // 敢えて言うならここのrotation.transposed()は 本来的にはrotation.inverse().inverse().transposed()
        // 座標の変換と座標上のオブジェクトの移動は逆方向になるのでtranslationにはマイナスがつく
        realToNormMatrix = math::createAffineMatrix(rotation, translation, false);

//        mDebug() << "標準化空間から実座標系へ戻す行列 ===" << normToRealMatrix;
        // 定数項をkにまとめる。
        double k = d - p*p/eigenValues.at(0) - q*q/eigenValues.at(1);
        mDebug() << "eigenvaluse ===" << eigenValues << " 定数項===" << k;
        if(eigenValues.at(0)*eigenValues.at(1) > 0) {
            // ２個の固有値が等符号なら楕円柱か空集合
            // x,yの係数が正になるように符号を揃える
            if(eigenValues.at(0) < 0) {
                eigenValues.at(0) *= -1;
                eigenValues.at(1) *= -1;
                k *= -1;
                isInside = !isInside;
            }
            // この時kが正なら内側は空集合、外側は全空間
            if(k < 0) {
                qtype = geom::Quadric::QTYPE::ELLIPTIC_CYLINDER;
                mDebug() << "楕円柱面 " << (isInside ? "内側" : "外側");
                double r1 = std::sqrt(-k/eigenValues.at(0)), r2 = std::sqrt(-k/eigenValues.at(1));
                const double RT2inv = 1.0/std::sqrt(2.0);
                if(isInside) {
                    // 内側のケース
                    boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                        std::vector<PlanePtr> {
                            std::make_shared<geom::Plane>("", math::Vector<3>{ 1,  0,  0}, -r1, false),
                            std::make_shared<geom::Plane>("", math::Vector<3>{-1,  0,  0}, -r1, false),
                            std::make_shared<geom::Plane>("", math::Vector<3>{ 0,  1,  0}, -r2, false),
                            std::make_shared<geom::Plane>("", math::Vector<3>{ 0, -1,  0}, -r2, false),
                        }
                    };
                } else {
                    // 外側のケース
                    boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                        std::vector<PlanePtr>{std::make_shared<geom::Plane>("", math::Vector<3>{ 1,  0,  0}, r1*RT2inv, false)},
                        std::vector<PlanePtr>{std::make_shared<geom::Plane>("", math::Vector<3>{-1,  0,  0}, r1*RT2inv, false)},
                        std::vector<PlanePtr>{std::make_shared<geom::Plane>("", math::Vector<3>{ 0,  1,  0}, r2*RT2inv, false)},
                        std::vector<PlanePtr>{std::make_shared<geom::Plane>("", math::Vector<3>{ 0, -1,  0}, r2*RT2inv, false)}
                    };
                }
            } else {
                // kが正なら内側は空集合
                mDebug() << ( isInside ?  "空集合" : "全空間");
                if(isInside) {
                    qtype = geom::Quadric::QTYPE::EMPTY_SET;
                    bsutils::WarnEmpty(name_, 2, rankMatrix, -1);
                } else {
                    qtype = geom::Quadric::QTYPE::WHOLE_SPACE;
                    boundingPlaneVecs = bsutils::WHOLESPACE();
                }
            }
            // 楕円柱終わり

        } else {
            // 固有値が異符号なら双極柱
            qtype = geom::Quadric::QTYPE::HYPERBOLIC_CYLINDER;
            std::vector<double> coeff{eigenValues.at(0), eigenValues.at(1)};
            mDebug() << "双曲柱面 " << (isInside ? "内側" : "外側");
            // kが-1になるように規格化
            if(k > 0) isInside = !isInside;
            coeff.at(0) /= -k;
            coeff.at(1) /= -k;

            // 現在のcoeffが大きい方がxに来るように回転させる。
            if(coeff.at(0) < coeff.at(1)) {
                realToNormMatrix
                        = math::createAffineMatrix(
                            rotation*math::generateRotationMatrix2(Vec3{0, 0, 1}, 0.5*math::PI),
                            translation,
                            false);
                std::swap(coeff.at(0), coeff.at(1));
                // これは内外が変わるような変換ではない(定数項はそのまま)
            }
            // lamb, muは正の定数 λ*x^2 - μ*y^2 -1 = 0 に帰着
            double lamb = coeff.at(0), mu = -coeff.at(1);
            assert(lamb > 0 && mu > 0);
            double root_lamb = std::sqrt(lamb), root_mu = std::sqrt(mu);
            math::Point focus1{1.0/root_lamb, 0, 0};
            math::Point focus2 = -focus1;
            if(isInside) {
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", Vec3{0, 1, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{-root_lamb, root_mu, 0}, focus1, false),
                        std::make_shared<geom::Plane>("", Vec3{ root_lamb, root_mu, 0}, focus2, false)
                    },
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", Vec3{0, -1, 0}, 0),
                        std::make_shared<geom::Plane>("", Vec3{-root_lamb, -root_mu, 0}, focus1, false),
                        std::make_shared<geom::Plane>("", Vec3{ root_lamb, -root_mu, 0}, focus2, false)
                    }
                };
            } else {
                //boundingPlaneVecs = WHOLESPACE();
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", Vec3{1, 0, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{+root_lamb, -root_mu, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{+root_lamb, +root_mu, 0}, 0, false)
                    },
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", Vec3{-1, 0, 0}, 0),
                        std::make_shared<geom::Plane>("", Vec3{-root_lamb, -root_mu, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{-root_lamb, +root_mu, 0}, 0, false)
                    }
                };
            }
        }

    } else if(rankMatrix == 2) {
        // 一直線、交わる２平面
        // λ、μが同符号なら直線、そうでなければ交わる2面
        if(eigenValues.at(0)*eigenValues.at(1) > 0) {
            mDebug() << name_ << "は直線";
            qtype = geom::Quadric::QTYPE::LINE;
            bsutils::WarnNoPlane(name_, "a line", 2, rankMatrix, 0);
            if(!isInside) boundingPlaneVecs = bsutils::WHOLESPACE();
        } else {
            // y = ±sqrt(λ/μ)x
            mDebug() << name_ << "は交わる2平面";
            qtype = geom::Quadric::QTYPE::INTERSECTING_PLANES;
            if(eigenValues.at(0) < eigenValues.at(1)) isInside = !isInside;
            double c = std::sqrt(-1*eigenValues.at(0)/eigenValues.at(1));
            if(isInside) {
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>> {
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", Vec3{c, -1, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{c,  1, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{1,  0, 0}, 0, false)
                    },
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", Vec3{-c, 1, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{-c, -1, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{-1,  0, 0}, 0, false)
                    }
                };
            } else {
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>> {
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", Vec3{-c, 1, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{c,  1, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{0,  0, 1}, 0, false)
                    },
                    std::vector<PlanePtr>{
                        std::make_shared<geom::Plane>("", Vec3{c, -1, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{-c, -1, 0}, 0, false),
                        std::make_shared<geom::Plane>("", Vec3{0,  0, -1}, 0, false)
                    }
                };
            }
        }
    } else {
        bsutils::WarnEmpty(name_, 2, rankMatrix, 0);
    }

    auto normToRealMatrix = math::inverseAffineMatrix(realToNormMatrix);
    mDebug() << "標→実 変換行列 ====" << normToRealMatrix;

    for(auto &planeVector: boundingPlaneVecs) {
        for(auto &plane: planeVector) {
            plane->transform(normToRealMatrix);
        }
    }
//    for(const auto &vec: boundingPlaneVecs) {
//        mDebug() << "planeVector =";
//        for(const auto &pl: vec) {
//            mDebug() << "pl==="<< pl->toString();
//        }
//    }
    // rank(A)=2終わり
}
