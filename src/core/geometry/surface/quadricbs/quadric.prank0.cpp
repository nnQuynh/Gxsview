/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "quadric.prank0.hpp"


#include <sstream>
#include <stdexcept>
#include "core/utils/message.hpp"
#include "core/geometry/surface/plane.hpp"
namespace {
using bp_set_type = std::vector<std::vector<std::shared_ptr<geom::Plane>>> ;
}

void CalcBoundingPlaneVectors_principalRank0(
        const std::string &name,
        bool reversed,
        int rankMatrix,
        const math::Vector<3> &normal,
        double d,
        geom::Quadric::QTYPE &qtype,
        math::Matrix<4> &realToNormMatrix,
        std::vector<double> &parmas,
        std::vector<std::vector<std::shared_ptr<geom::Plane>> > &boundingPlaneVecs)
{
    (void) parmas;
    // 主要部ランクが0、つまり主要部行列がゼロ行列の場合GQは単なる1平面
    realToNormMatrix = math::Matrix<4>::IDENTITY();
    // 標準化の必要なし。標準化空間→実空間への変換も不要。
    if(rankMatrix == 2) {
        qtype = geom::Quadric::QTYPE::PLANE;
        mDebug() << "Surface === " << name <<  "は平面";
        // rank(~A)=2ならl,m,nのいずれかは非ゼロなので1平面
        if(reversed) {
            boundingPlaneVecs = bp_set_type{std::vector<std::shared_ptr<geom::Plane>>{std::make_shared<geom::Plane>("", -normal, d)}};
        } else {
            boundingPlaneVecs = bp_set_type {std::vector<std::shared_ptr<geom::Plane>>{std::make_shared<geom::Plane>("", normal, -d)}};
        }
    } else if(rankMatrix == 1) {
        // rank(~A)=1ならl=m=n=0
        qtype = geom::Quadric::QTYPE::EMPTY_SET;
        std::stringstream ss;
        ss << "Invalid implicit function. All the coefficients are 0. surface = " << name;
        throw std::runtime_error(ss.str());
    } else if(rankMatrix == 0) {
        qtype = geom::Quadric::QTYPE::EMPTY_SET;
        // rank(~A)=0なら係数、定数項全て0なので図形として意味なし。おかしい。
        std::stringstream ss;
        ss << "Invalid implicit function. All the coefficients and constants are 0. surface = " << name;
        throw std::runtime_error(ss.str());
    }
}
