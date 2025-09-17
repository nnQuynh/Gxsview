/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef BS_EMPTYORWHOLESPACE_HPP
#define BS_EMPTYORWHOLESPACE_HPP



#include <memory>
#include <vector>

namespace geom {

class BoundingBox;
class Plane;


// isInsideがtrueならempty, falseならwholespaceに対応した
// boundingPlaneVecsを設定する。
void createEmptyOrWholespaceBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane>>> *boundingPlaneVecs
        );

void createWholespaceOrEmptyBoundingVecs(
        const std::vector<double> &params,
        const bool isInside,
        BoundingBox *bb,
        std::vector<std::vector<std::shared_ptr<geom::Plane>>> *boundingPlaneVecs
        );

}  // end namespace geom

#endif // BS_EMPTYORWHOLESPACE_HPP
