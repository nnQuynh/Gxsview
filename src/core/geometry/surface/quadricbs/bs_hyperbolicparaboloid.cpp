/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "bs_hyperbolicparaboloid.hpp"

#include <cmath>
#include "core/geometry/cell/boundingbox.hpp"
#include "core/geometry/surface/quadricbs/quadricbs_utils.hpp"
#include "core/geometry/surface/plane.hpp"
#include "core/math/nvector.hpp"


void geom::createHyperbolicParaboloidBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        geom::BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane> > > *boundingPlaneVecs)
{
    (void) params;
    (void) isInside;
    // 双曲放物面
    // 双曲放物面のboundingPlaneは複雑なので、暫定的に全空間をセット
    *boundingPlaneVecs = bsutils::WHOLESPACE();
    *bb = BoundingBox::universalBox();
}
