/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef LINE_HPP
#define LINE_HPP

#include <ostream>
#include <string>
#include "core/math/nvector.hpp"
#include "core/math/nmatrix.hpp"

namespace geom {

// 無限直線クラス
class Line
{
    friend bool isSame(const Line &l1, const Line &l2);
    friend std::ostream &operator << (std::ostream &os, const Line &line);
public:
    Line(const math::Point &pt, const math::Vector<3> &dir);
    const math::Vector<3> &direction() const {return dir_;}
    const math::Point &point() const {return pt_;}
    bool isValid() const {return pt_.isValid();}
    // 線上の原点に最も近い点
    math::Point nearest() const {return pt_;}
    std::string toInfoString() const;
    void transform(const math::Matrix<4> &matrix);  // affine変換

    // static
    static bool isSame(const Line &l1, const Line &l2);  // 同一性チェック
    static Line INVALID_LINE();
private:
    math::Point pt_;       // 線上の一点。(原点最近傍点)
    math::Vector<3> dir_;  // 方向ベクトル(絶対値１)
};

std::ostream &operator << (std::ostream &os, const Line &line);

}  // end namespace geom

#endif // LINE_HPP
