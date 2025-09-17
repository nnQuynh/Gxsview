/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_paraboliccylinder.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"
#include "core/geometry/surface/quadricbs/quadricbs_utils.hpp"

void geom::createParabolicCylinderBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using BB = BoundingBox;
    assert(params.size() == 2);
    assert(params.at(0) > 0);

//    double lamb = params.at(0),  // シンプルなboudingPlaneVecで済ます場合は使わない
    double r = params.at(1);
//    mDebug() << "陰関数は " << params.at(0) << "*x^2 + " << 2*r << "*z = 0" ;
    double zfwd_dir = (r > 0) ? -1 : 1;
    if(isInside) {
        auto zrange = (r > 0) ? std::make_pair(0.0, BB::MAX_EXTENT) : std::make_pair(-BB::MAX_EXTENT, 0.0);
        *bb = BB{-BB::MAX_EXTENT, BB::MAX_EXTENT, -BB::MAX_EXTENT, BB::MAX_EXTENT, zrange.first, zrange.second};
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
            std::vector<PlanePtr>{std::make_shared<geom::Plane>("", Vec3{0, 0, zfwd_dir}, 0)}
        };
    } else {
        // 放物柱の外側bounding surfaceは区分的に細かくくぎって定義するしか無いがとりあえずは全空間設定にしておく
        *bb = BoundingBox::universalBox();
        *boundingPlaneVecs = bsutils::WHOLESPACE();
    }
}
