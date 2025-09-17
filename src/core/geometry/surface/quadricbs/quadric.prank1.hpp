/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef QUADRIC_PRANK1_HPP
#define QUADRIC_PRANK1_HPP

#include <memory>
#include <vector>
#include <string>
#include "core/math/nvector.hpp"
#include "core/math/nmatrix.hpp"
#include "core/geometry/surface/quadric.hpp"

namespace geom{
class Plane;
class BoundingBox;
}

void CalcBoundingPlaneVectors_principalRank1(const std::string &name_,  //
    bool isInside,
    int rankMatrix,
    math::Vector<3> pqr,
    math::Matrix<3> rotation,
    std::vector<double> eigenValues,
    double d,
    geom::Quadric::QTYPE &qtype,
    math::Matrix<4> &realToNormMatrix,
    std::vector<double> &parmas,
    std::vector<std::vector<std::shared_ptr<geom::Plane>>> &boundingPlaneVecs);



#endif // QUADRIC_PRANK1_HPP
