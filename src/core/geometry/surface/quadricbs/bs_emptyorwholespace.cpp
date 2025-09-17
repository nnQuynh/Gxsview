/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_emptyorwholespace.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"
#include "core/geometry/surface/quadricbs/quadricbs_utils.hpp"
void geom::createEmptyOrWholespaceBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    (void) params;
    if(isInside) {
        *bb = BoundingBox::emptyBox();
        *boundingPlaneVecs = bsutils::EMPTY();

    } else {
        *bb = BoundingBox::universalBox();
        *boundingPlaneVecs = bsutils::WHOLESPACE();
    }
}

void geom::createWholespaceOrEmptyBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    createEmptyOrWholespaceBoundingVecs(params, !isInside, bb, boundingPlaneVecs);
}
