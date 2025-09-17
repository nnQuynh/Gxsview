/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_intersectiongplanes.hpp"


#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"


void geom::createIntersectingPlanesBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    assert(params.size() == 1);
    assert(params.at(0) > 0);
    // y = ±sqrt(λ/μ)x
    *bb = BoundingBox::universalBox();
    double c = std::sqrt(params.at(0));
    if(isInside) {
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>> {
            std::vector<PlanePtr>{
                std::make_shared<geom::Plane>("", Vec3{-c, 1, 0}, 0, false),
                std::make_shared<geom::Plane>("", Vec3{c,  1, 0}, 0, false),
                std::make_shared<geom::Plane>("", Vec3{0,  1, 0}, 0, false)
            },
            std::vector<PlanePtr>{
                std::make_shared<geom::Plane>("", Vec3{c, -1, 0}, 0, false),
                std::make_shared<geom::Plane>("", Vec3{-c, -1, 0}, 0, false),
                std::make_shared<geom::Plane>("", Vec3{0,  -1, 0}, 0, false)
            }
        };
    } else  {
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>> {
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
    }

}
