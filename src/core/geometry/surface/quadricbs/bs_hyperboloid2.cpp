/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_hyperboloid2.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"

void geom::createHyperboloid2BoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;

    *bb = BoundingBox::universalBox();
    double lamb = params.at(0), mu = params.at(1), nu = params.at(2);
    mDebug() << "lambda, mu, nu ===" << lamb << mu << nu;
    assert(lamb > 0 && mu > 0 && nu > 0);
    // 標準化陰関数は λx^2 - μy^2 - νz^2 = 1
    // 二葉双曲面は外側の方が比較的閉じている(一葉双曲面の逆)
    const double rootLambInv = std::sqrt(1.0/lamb), rootMuInv = std::sqrt(1.0/mu), rootNuInv = std::sqrt(1.0/nu);
    if(isInside) {
        // 2葉双曲面を外側を内包?できる平面セットは漸近線を使えば定義できる。一応
        // あまり意味があるとも思えないが(BB計算時間が伸びる割にBBを小さくできるない。多分)
        math::Point focusXy = math::Point{std::sqrt(1.0/lamb + 1.0/mu), 0, 0}; // 標準化xy平面での正の側の焦点
        math::Point focusXz = math::Point{std::sqrt(1.0/lamb + 1.0/nu), 0, 0}; // 標準化xz平面での正の側の焦点
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>>
        {
            std::vector<PlanePtr> {
                std::make_shared<Plane>("1", Vec3{-rootMuInv, +rootLambInv, 0}, focusXy, false),
                std::make_shared<Plane>("xp", Vec3{1,0,0}, Vec3::ORIGIN(), false),
            },
            std::vector<PlanePtr> {
                std::make_shared<Plane>("2", Vec3{-rootMuInv, -rootLambInv, 0}, focusXy, false),
                std::make_shared<Plane>("xp", Vec3{1,0,0}, Vec3::ORIGIN(), false),
            },
            std::vector<PlanePtr> {
                std::make_shared<Plane>("3", Vec3{-rootMuInv, 0, +rootLambInv}, focusXz, false),
                std::make_shared<Plane>("xp", Vec3{1,0,0}, Vec3::ORIGIN(), false),
            },
            std::vector<PlanePtr> {
                std::make_shared<Plane>("4", Vec3{-rootMuInv, 0, -rootLambInv}, focusXz, false),
                std::make_shared<Plane>("xp", Vec3{1,0,0}, Vec3::ORIGIN(), false),
            },

            std::vector<PlanePtr> {
                std::make_shared<Plane>("5", Vec3{+rootMuInv, +rootLambInv, 0}, -focusXy, false),
                std::make_shared<Plane>("xm", Vec3{-1,0,0}, Vec3::ORIGIN(), false),
            },
            std::vector<PlanePtr> {
                std::make_shared<Plane>("6", Vec3{+rootMuInv, -rootLambInv, 0}, -focusXy, false),
                std::make_shared<Plane>("xm", Vec3{-1,0,0}, Vec3::ORIGIN(), false)
            },
            std::vector<PlanePtr> {
                std::make_shared<Plane>("7", Vec3{+rootMuInv, 0, +rootLambInv}, -focusXz, false),
                std::make_shared<Plane>("xm", Vec3{-1,0,0}, Vec3::ORIGIN(), false),
            },
            std::vector<PlanePtr> {
                std::make_shared<Plane>("8", Vec3{+rootMuInv, 0, -rootLambInv}, -focusXz, false),
                std::make_shared<Plane>("xm", Vec3{-1,0,0}, Vec3::ORIGIN(), false),
            },
        };
        // 2葉双曲面内側終わり
    } else {
        // 漸近線sqrt(1/mu)*X + sqrt(1/lamb)*Y = 0 (xy平面) で切り取る。
        double xdist = std::sqrt(1.0/lamb);
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
            std::vector<PlanePtr> {
                std::make_shared<Plane>("", Vec3{+rootMuInv, -rootLambInv, 0}, Vec3::ORIGIN(), false),
                std::make_shared<Plane>("", Vec3{+rootMuInv, +rootLambInv, 0}, Vec3::ORIGIN(), false),
                std::make_shared<Plane>("", Vec3{+rootNuInv, 0, -rootLambInv}, Vec3::ORIGIN(), false),
                std::make_shared<Plane>("", Vec3{+rootNuInv, 0, +rootLambInv}, Vec3::ORIGIN(), false),
                std::make_shared<Plane>("", Vec3{1,  0,  0}, math::Point{xdist,0,0}, false),
            },
            std::vector<PlanePtr> {
                std::make_shared<Plane>("", Vec3{-rootMuInv, -rootLambInv, 0}, Vec3::ORIGIN(), false),
                std::make_shared<Plane>("", Vec3{-rootMuInv, +rootLambInv, 0}, Vec3::ORIGIN(), false),
                std::make_shared<Plane>("", Vec3{-rootNuInv, 0, -rootLambInv}, Vec3::ORIGIN(), false),
                std::make_shared<Plane>("", Vec3{-rootNuInv, 0, +rootLambInv}, Vec3::ORIGIN(), false),
                std::make_shared<Plane>("", Vec3{-1,  0,  0}, math::Point{xdist,0,0}, false),
           }
        };
        // 二葉双曲面外側終わり
    }
    // 二葉双曲面終わり。
}
