/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_ellipticparaboloid.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/quadricbs/quadricbs_utils.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"

void geom::createEllipticParaboloidBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using VecVecPtr = std::vector<std::vector<PlanePtr>>;
    using BB = BoundingBox;
    assert(params.size() == 3);
    assert(params.at(0) > 0 && params.at(1) > 0);

    double lamb = params.at(0), mu = params.at(1), r = params.at(2);
    // λ*x^2 + μ*y^2 + 2*rz = 0  但し λμは非負、rは任意
    double signr = (r > 0) ? 1: -1; // rが負ならｚ上方に広がり、rが正ならz下方へひろがるので方向調整
    if(isInside) {
//        mDebug() << "45度接点のx,z=======" << +0.5*r*signr/lamb << -0.25*r/lamb;
//        mDebug() << "84度接点のx,z=======" << +5*r*signr/lamb << -25*r/lamb;
        auto zrange = (r < 0) ? std::make_pair(0.0, BB::MAX_EXTENT) : std::make_pair(-BB::MAX_EXTENT, 0.0);
        *bb = BB(-BB::MAX_EXTENT, BB::MAX_EXTENT, -BB::MAX_EXTENT, BB::MAX_EXTENT,  zrange.first, zrange.second);
        // 楕円放物面内側を内包する自明なBounding surfaceは原点での接面だけだが、45度と84.9度(atan(10)で接する面も追加した
        *boundingPlaneVecs = VecVecPtr{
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
        *bb = BB::universalBox();
        *boundingPlaneVecs = bsutils::WHOLESPACE();
    }
}
