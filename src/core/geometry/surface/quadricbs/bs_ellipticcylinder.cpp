/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_ellipticcylinder.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"

void geom::createEllipticCylinerBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    using PlanePtr = std::shared_ptr<geom::Plane>;
    assert(params.size() == 2);
    assert(params.at(0) > 0 && params.at(1) > 0);

    double r1 = std::sqrt(1.0/params.at(0)), r2 = std::sqrt(1.0/params.at(1));
    if(isInside) {
        *bb = BoundingBox(-r1, r1, -r2, r2, -BoundingBox::MAX_EXTENT, +BoundingBox::MAX_EXTENT);
        // 内側のケース
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
            std::vector<PlanePtr> {
                std::make_shared<geom::Plane>("", math::Vector<3>{ 1,  0,  0}, -r1, false),
                std::make_shared<geom::Plane>("", math::Vector<3>{-1,  0,  0}, -r1, false),
                std::make_shared<geom::Plane>("", math::Vector<3>{ 0,  1,  0}, -r2, false),
                std::make_shared<geom::Plane>("", math::Vector<3>{ 0, -1,  0}, -r2, false),
            }
        };
    } else {
        *bb = BoundingBox::universalBox();
        const double RT2inv = 1.0/std::sqrt(2.0);
        // 外側のケース
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
            std::vector<PlanePtr>{std::make_shared<geom::Plane>("", math::Vector<3>{ 1,  0,  0}, r1*RT2inv, false)},
            std::vector<PlanePtr>{std::make_shared<geom::Plane>("", math::Vector<3>{-1,  0,  0}, r1*RT2inv, false)},
            std::vector<PlanePtr>{std::make_shared<geom::Plane>("", math::Vector<3>{ 0,  1,  0}, r2*RT2inv, false)},
            std::vector<PlanePtr>{std::make_shared<geom::Plane>("", math::Vector<3>{ 0, -1,  0}, r2*RT2inv, false)}
        };
    }
}
