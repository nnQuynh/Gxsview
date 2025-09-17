/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef QUADRIC_PRANKTHREE_HPP
#define QUADRIC_PRANKTHREE_HPP

#include <vector>
#include <string>
#include "core/math/nvector.hpp"
#include "core/math/nmatrix.hpp"
#include "core/geometry/surface/quadric.hpp"

namespace geom{
class Plane;
class BoundingBox;
}

// boungingPlaneを計算し、
// 実空間から標準化空間へのaffine変換行列を返す。
void CalcBoundingPlaneVectors_principalRank3(
        const std::string &name_,  //
        bool isInside,
        int rankMatrix,
        const math::Vector<3> &translation,
        const math::Matrix<3> &rotation,
        std::vector<double> eigenValues,
        double d, geom::Quadric::QTYPE &qtype,
        math::Matrix<4> &realToNormalMatrix,
        std::vector<double> &params,
        std::vector<std::vector<std::shared_ptr<geom::Plane>>> &boundingPlaneVecs,
        geom::BoundingBox & bb
);



#endif // QUADRIC_PRANKTHREE_HPP
