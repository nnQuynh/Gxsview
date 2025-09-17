/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_ellipticalcone.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"


void geom::createEllipticalConeBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    using Vec3 = math::Vector<3>;
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using VecVecPtr = std::vector<std::vector<PlanePtr>>;
    assert(params.size() == 3);
    assert(params.at(0) > 0 && params.at(1) > 0 && params.at(2) > 0);
    /*
     *  楕円錐面
     * 長軸がx'方向、短軸がy', 円錐軸がz'方以降の楕円錐
     */
    if(isInside) {
        auto range = bb->range();
        range[5] = 0;
        *bb = BoundingBox(range);
        double cx = std::sqrt(params.at(0)), cy =std::sqrt(params.at(1)), cz = std::sqrt(params.at(2));
        // 内側
        *boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
            std::vector<PlanePtr> {
                std::make_shared<Plane>("", Vec3{-cx,  0,  cz}, 0, false),
                std::make_shared<Plane>("", Vec3{ cx,  0,  cz}, 0, false),
                std::make_shared<Plane>("", Vec3{  0, -cy, cz}, 0, false),
                std::make_shared<Plane>("", Vec3{  0,  cy, cz}, 0, false),
                std::make_shared<Plane>("", Vec3{  0,   0,  1}, 0, false),
            },
            std::vector<PlanePtr> {
                std::make_shared<Plane>("", Vec3{-cx,   0, -cz}, 0, false),
                std::make_shared<Plane>("", Vec3{ cx,   0, -cz}, 0, false),
                std::make_shared<Plane>("", Vec3{  0, -cy, -cz}, 0, false),
                std::make_shared<Plane>("", Vec3{  0,  cy, -cz}, 0, false),
                std::make_shared<Plane>("", Vec3{  0,   0,  -1}, 0, false),
            }
        };
    } else {
        // outside
        double lambSq = sqrt(params.at(0)), muSq =std::sqrt(params.at(1)), nuSq = std::sqrt(params.at(2));

        const double sq2 = std::sqrt(2.0);
        //                mDebug() << "lamSq, muSq,nuSq ======" << lambSq << muSq << nuSq;
        *boundingPlaneVecs = VecVecPtr {
            std::vector<PlanePtr> {// X+Z+
                std::make_shared<Plane>("ppx", Vec3{ +sq2*lambSq/nuSq, 0, -1}, 0, false),
                std::make_shared<Plane>("ppz", Vec3{  0,   0,  1}, 0, false),
            },
            std::vector<PlanePtr> {// X-Z+
                std::make_shared<Plane>("mpx", Vec3{ -sq2*lambSq/nuSq, 0, -1}, 0, false),
                std::make_shared<Plane>("ppz", Vec3{  0,   0,  1}, 0, false),
            },
            std::vector<PlanePtr> {// Y+Z+
                std::make_shared<Plane>("ppy", Vec3{  0, +sq2*muSq/nuSq, -1}, 0, false),
                std::make_shared<Plane>("ppz", Vec3{  0,   0,  1}, 0, false),
            },
            std::vector<PlanePtr> {// Y-Z+
                std::make_shared<Plane>("mpy", Vec3{  0, -sq2*muSq/nuSq, -1}, 0, false),
                std::make_shared<Plane>("ppz", Vec3{  0,   0,  1}, 0, false),
            },

            std::vector<PlanePtr> {// X+Z-
                std::make_shared<Plane>("pmx", Vec3{ +sq2*lambSq/nuSq, 0, 1}, 0, false),
                std::make_shared<Plane>("pmz", Vec3{  0,   0,  -1}, 0, false),
            },
            std::vector<PlanePtr> {// X-Z-
                std::make_shared<Plane>("mmx", Vec3{ -sq2*lambSq/nuSq, 0, 1}, 0, false),
                std::make_shared<Plane>("pmz", Vec3{  0,   0,  -1}, 0, false),
            },
            std::vector<PlanePtr> {// Y+Z-
                std::make_shared<Plane>("pmy", Vec3{0, +sq2*muSq/nuSq, 1}, 0, false),
                std::make_shared<Plane>("pmz", Vec3{  0,   0,  -1}, 0, false),
            },
            std::vector<PlanePtr> {// Y-Z-
                std::make_shared<Plane>("mmy", Vec3{0, -sq2*muSq/nuSq, 1}, 0, false),
                std::make_shared<Plane>("pmz", Vec3{  0,   0,  -1}, 0, false),
            },
    };

    }

}
