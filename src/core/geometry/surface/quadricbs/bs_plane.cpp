/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_plane.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"

void geom::createPlaneBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using BB = BoundingBox;

    // 一平面についてはrank1から来る場合とrank0から来る場合があり、
    // 前者はparamsが空で法線は(1,0,0)
    // 後者はparamsに法線ベクトルとdistが入っている。
    if(params.size() == 1) {
        // λx^2 = 0 なのでx=0平面ｇ
        assert(params.size() == 1);
        auto normal = isInside ? Vec3{-1, 0, 0} : Vec3{1, 0, 0};
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
            std::vector<PlanePtr>{std::make_shared<geom::Plane>("", normal, 0)}
        };
        auto xrange = isInside ? std::make_pair(-BB::MAX_EXTENT, 0.0) : std::make_pair(0.0, BB::MAX_EXTENT);
        *bb = BB(xrange.first, xrange.second, -BB::MAX_EXTENT, BB::MAX_EXTENT, -BB::MAX_EXTENT, BB::MAX_EXTENT);
    } else {
        // ax + by + cz + d = 0
        assert(params.size() == 4);
        Vec3 normal{params.at(0), params.at(1), params.at(2)};
        double d = params.at(3);
        if(isInside) {
            normal *= -1.0;
            d += -1;
        }
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
            std::vector<PlanePtr>{std::make_shared<geom::Plane>("", normal, d)}
        };
        // normalが軸平行ならBBは削れる可能性があるがそこまでしなくても
        *bb = BB::universalBox();
    }
}
