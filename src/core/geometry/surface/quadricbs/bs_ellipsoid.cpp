/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_ellipsoid.hpp"

#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"
void geom::createEllipsoidBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs
        )
{
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    assert(params.size() >= 3);
    assert(params.at(0) >0 && params.at(1) > 0 && params.at(2) > 0);
    double r1 = 1.0/std::sqrt(params.at(0)), r2 = 1.0/std::sqrt(params.at(1)), r3 = 1.0/std::sqrt(params.at(2));
    if(isInside) {
        // 内側のケース
        *bb = geom::BoundingBox(-r1, r1, -r2, r2, -r3, r3);
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                                                               std::vector<PlanePtr> {
                                                               std::make_shared<geom::Plane>("", Vec3{ 1,  0,  0}, -r1),
                                                               std::make_shared<geom::Plane>("", Vec3{-1,  0,  0}, -r1),
                                                               std::make_shared<geom::Plane>("", Vec3{ 0,  1,  0}, -r2),
                                                               std::make_shared<geom::Plane>("", Vec3{ 0, -1,  0}, -r2),
                                                               std::make_shared<geom::Plane>("", Vec3{ 0,  0,  1}, -r3),
                                                               std::make_shared<geom::Plane>("", Vec3{ 0,  0, -1}, -r3)
    }
    };
    } else {
        // 外側のケース
        *bb = geom::BoundingBox::universalBox();
        // この時はbounding面は内接面で x=a/√3， y=b/√3 ...の時体積最大となる。
        double rt3inv = 1.0/std::sqrt(3.0);
        *boundingPlaneVecs
                = std::vector<std::vector<PlanePtr>>{
                                                    std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{ 1,  0,  0}, r1*rt3inv)},
                                                    std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{-1,  0,  0}, r1*rt3inv)},
                                                    std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{ 0,  1,  0}, r2*rt3inv)},
                                                    std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{ 0, -1,  0}, r2*rt3inv)},
                                                    std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{ 0,  0,  1}, r3*rt3inv)},
                                                    std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{ 0,  0, -1}, r3*rt3inv)},
    };
    }
    // Ellipsoid終わり。
}
