/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "line.hpp"

#include <cmath>
#include <sstream>
#include "core/utils/numeric_utils.hpp"


geom::Line::Line(const math::Point &pt, const math::Vector<3> &dir)
    :pt_(pt), dir_(dir)
{
    // ptがinvalidが、dirがゼロベクトルなら無効なLineとする。
    if(!dir_.isZero()) {
        dir_.normalize();
        pt_ = pt_ - math::dotProd(pt_, dir_)*dir_;  // 線上の原点最近接点
    } else {
        pt_ = math::Point::INVALID_VECTOR();
    }
}


bool geom::Line::isSame(const geom::Line &l1, const geom::Line &l2)
{
    // 直線のdirectionは方向が逆でも良いので内積が１なら同方向
    if(!utils::isSameDouble(std::abs(math::dotProd(l1.dir_, l2.dir_)), 1.0)) return false;

    // 直線の基準点はコンストラクタで原点最近接点にしているのでそのまま比較すれば良い。。
    if(!math::isSamePoint(l1.pt_, l2.pt_)) return false;

    return true;
}

geom::Line geom::Line::INVALID_LINE()
{
    static const Line InvalidLine(math::Point::INVALID_VECTOR(), math::Vector<3>{1,0,0});
    return InvalidLine;
}

std::string geom::Line::toInfoString() const
{
    std::stringstream ss;
    ss << "{point = " << this->pt_.toString() << ", direction = " << this->dir_.toString() << "}";
    return ss.str();
}

void geom::Line::transform(const math::Matrix<4> &matrix)
{
    math::affineTransform(&this->pt_, matrix);
    this->dir_ = this->dir_* matrix.rotationMatrix();
    // ここでpt_をdir_に沿って原点に最も近い点へ動かす。(これをしないと比較関数が面倒になる)
    pt_ -= std::abs(math::dotProd(pt_, dir_))*dir_;

}


std::ostream &geom::operator <<(std::ostream &os, const geom::Line &line)
{
    return os << line.toInfoString();
}
