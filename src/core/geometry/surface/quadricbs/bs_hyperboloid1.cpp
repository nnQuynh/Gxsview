/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_hyperboloid1.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"

void geom::createHyperboloid1BoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    *bb = BoundingBox::universalBox();
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    // lamb, mu, nuは非負、定数項は-1に規格化済みなので
    // 陰関数は λx^2 + μy^2 -νz^2 -1 = 0
    double lamb = params.at(0), mu = params.at(1), nu = params.at(2);
    assert(lamb > 0 && mu > 0 && nu > 0);
    mDebug() << "lambda, mu, nu ===" << lamb << mu << nu;

    if(isInside) {
        double cx = 1.0/std::sqrt(lamb);  // xz平面でのz=0でのx座標
        double cy = 1.0/std::sqrt(mu);  // yz平面での焦点のy座標
        mDebug() << "cx===" << cx << ", cy ===" << cy;
        *boundingPlaneVecs =
            std::vector<std::vector<PlanePtr>>{
                // plus part
                std::vector<PlanePtr> {
                    std::make_shared<Plane>("", Vec3{0, 0, 1}, math::Point{0, 0, 0}, false),
                    std::make_shared<Plane>("", Vec3{ std::sqrt(lamb), 0, std::sqrt(nu)}, math::Point{-cx, 0, 0}, false),
                    std::make_shared<Plane>("", Vec3{-std::sqrt(lamb), 0, std::sqrt(nu)}, math::Point{ cx, 0, 0}, false),
                    std::make_shared<Plane>("", Vec3{0,  std::sqrt(mu), std::sqrt(nu)}, math::Point{0, -cy, 0}, false),
                    std::make_shared<Plane>("", Vec3{0, -std::sqrt(mu), std::sqrt(nu)}, math::Point{0,  cy, 0}, false)
                },
                // minus part
                std::vector<PlanePtr> {
                    std::make_shared<Plane>("", Vec3{0, 0, -1}, math::Point{0, 0, 0}, false),
                    std::make_shared<Plane>("", Vec3{-std::sqrt(lamb), 0, -std::sqrt(nu)}, math::Point{cx, 0, 0}, false),
                    std::make_shared<Plane>("", Vec3{ std::sqrt(lamb), 0, -std::sqrt(nu)}, math::Point{-cx, 0, 0}, false),
                    std::make_shared<Plane>("", Vec3{0, -std::sqrt(mu), -std::sqrt(nu)}, math::Point{0, cy, 0}, false),
                    std::make_shared<Plane>("", Vec3{0,  std::sqrt(mu), -std::sqrt(nu)}, math::Point{0, -cy, 0}, false),
                }
            };
        // 一葉双曲面内側終わり。
    } else {
        // 外側に対しては z=0での楕円(λx^2 + μy^2 - d = 0)の内接四角形の各面に対応した面を返す。
        double r1 = 1.0/std::sqrt(lamb), r2 = 1.0/std::sqrt(mu);
        *boundingPlaneVecs
            = std::vector<std::vector<PlanePtr>>{
                  std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 1,  0,  0}, r1, false)},
                  std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{-1,  0,  0}, r1, false)},
                  std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 0,  1,  0}, r2, false)},
                  std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 0, -1,  0}, r2, false)},
              };
        // 一葉双曲面外側終わり。
    }
    // 一葉双曲面終わり。
}
