/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef INVALIDCELLSDATA_HPP
#define INVALIDCELLSDATA_HPP

#include <iostream>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include "core/math/nvector.hpp"

struct InvalidCellsData
{
    InvalidCellsData();
    /*
    * ・haveUndefinedFound：未定義が発生したか否か    bool
    * ・undefinedPoints：未定義が発生した点のベクトル vector<Point>
    * ・overlapingCellPairs：二重定義しているセルペアのベクトル vector<pair<str,str>>
    * ・doubleDefinedPoints：二重定義が発生した点のベクトル   vector<tuple<str,str,Point>>
    */

    bool hasUndefFound;  // 未定義セルが発生したか否か
    std::vector<math::Point> undefPoints;  // 未定義セル発生点
    std::set<std::pair<std::string, std::string>> ddefCellPairs;  // 二重定義を発生させたセルのペア
    std::vector<std::tuple<std::string, std::string, math::Point>> ddefPointoAndCells; // 二重定義が発生した点とセルのタプルのvector

    void merge(InvalidCellsData &&icdata);
//    void merge(const InvalidCellsData &icdata);


};

std::ostream &operator<<(std::ostream &os, const InvalidCellsData &icdata);

#endif // INVALIDCELLSDATA_HPP
