/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_parallelplanes.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"

void geom::createParallelPlanesBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using BB = BoundingBox;

    // 陰関数は λx'^2 - k = 0,  λ, k > 0      → x^2 = k/λ
    assert(params.size() == 2);
    assert(params.at(0) > 0 && params.at(1) > 0);

    // 陰関数は λx'^2 - 1 = 0
    // x + ±√(-k/λ)
    auto xpvec = Vec3{1, 0, 0}, xmvec = Vec3{-1, 0, 0};
    double xpos = std::sqrt(params.at(1)/params.at(0));
    if(isInside) {
        *bb = BB(-xpos, +xpos, -BB::MAX_EXTENT, BB::MAX_EXTENT, -BB::MAX_EXTENT, BB::MAX_EXTENT);
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>> {
            std::vector<PlanePtr>{
                std::make_shared<geom::Plane>("", xmvec, -xpos),
                std::make_shared<geom::Plane>("", xpvec, -xpos)
            }
        };
    } else {
        *bb = BB::universalBox();
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>> {
            std::vector<PlanePtr>{std::make_shared<geom::Plane>("", xpvec, xpos)},
            std::vector<PlanePtr>{std::make_shared<geom::Plane>("", xmvec, xpos)}
        };
    }
}
