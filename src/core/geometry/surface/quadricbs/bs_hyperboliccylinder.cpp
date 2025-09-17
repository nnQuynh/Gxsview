/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_hyperboliccylinder.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"

void geom::createHyperbolicCylinerBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using VecVecPtr = std::vector<std::vector<PlanePtr>>;
    assert(params.size() == 2);
    mDebug() << "params===" << params;
    assert(params.at(0) > 0 && params.at(1) > 0);
    *bb = BoundingBox::universalBox();
    // 固有値が異符号なら双曲柱
    // λ*x^2 - μ*y^2 -1 = 0,  λ,μ > 0
    double lamb = params.at(0), mu = params.at(1);
    double root_lamb = std::sqrt(lamb), root_mu = std::sqrt(mu);
    math::Point focus1{1.0/root_lamb, 0, 0};
    math::Point focus2 = -focus1;
    if(isInside) {
        *boundingPlaneVecs = VecVecPtr{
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
        *boundingPlaneVecs = VecVecPtr{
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
