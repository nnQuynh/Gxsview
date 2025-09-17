/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CSG_ELLIPTICALCONE_HPP
#define CSG_ELLIPTICALCONE_HPP

#ifdef USE_CSGJS

#include <memory>
#include <vector>
#include "core/math/nmatrix.hpp"

namespace csgjs{
    struct Model;
}


namespace geom {
class BoundingBox;


std::shared_ptr<csgjs::Model> createEllipticalCone(const std::vector<double> &params, const math::Matrix<4> &normalToRealMatrix,
                                              int div, geom::BoundingBox bb, bool isFlipped);

}  // end namespace geom
#endif  // end USE_CSGJS

#endif // CSG_ELLIPTICALCONE_HPP
