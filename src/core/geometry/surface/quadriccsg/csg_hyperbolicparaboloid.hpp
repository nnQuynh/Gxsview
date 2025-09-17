/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CSG_HYPERBOLICPARABOLOID_HPP
#define CSG_HYPERBOLICPARABOLOID_HPP

#ifdef USE_CSGJS

#include <memory>
#include <vector>
#include "core/math/nmatrix.hpp"

namespace csgjs{
    struct Model;
}


namespace geom {
class BoundingBox;

std::shared_ptr<csgjs::Model> createHyperbolicParaboloid(const std::vector<double> &params, const math::Matrix<4> &normalToRealMatrix,
                                              int div, geom::BoundingBox bb, bool isFlipped);

}
#endif  // end USE_CSGJS

#endif // CSG_HYPERBOLICPARABOLOID_HPP
