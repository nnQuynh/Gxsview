/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "math_utils.hpp"
#include "constants.hpp"
#include <algorithm>
#include <cassert>

#include <iostream>

namespace {
std::vector<double> divideRangeByAP1(double lower, double upper, int numSegments)
{
    assert(upper > lower);
    const double WIDTH = upper - lower;
    // 初項が2/Width/numSegmentより大きいと最後の区間幅が0になるのでそれより小さく
    const double firstTerm = 2*WIDTH/(numSegments+1);
    const int n = numSegments -1;
    const double d =(2.0/n)*(WIDTH/(n+1)-firstTerm);
    std::vector<double> widths{firstTerm};
    for(int i = 1; i < numSegments; ++i) widths.emplace_back(widths.back() + d);

    std::vector<double> retVec;
    retVec.reserve(numSegments+1);
    retVec.emplace_back(lower);
    for(const auto &wid: widths) retVec.emplace_back(retVec.back() + wid);

    // 念の為上限はupperで上書きする。
    assert(std::abs(retVec.back() - upper) < math::EPS);
    retVec.back() = upper;
    return retVec;
}

std::vector<double> divideRangeByAP2(double lower, double upper, int numSegments)
{
    auto tmpVec = divideRangeByAP1(-upper, -lower, numSegments);
    std::reverse(tmpVec.begin(), tmpVec.end());
    for(auto &elem: tmpVec) elem *= -1.0;
    return tmpVec;
}
}  // end anonymous namespace

std::vector<double> math::divideRangeByArithmeticProgression(double lower, double upper, int numSegments, bool doGetWider)
{
    return (doGetWider) ? divideRangeByAP2(lower, upper, numSegments) : divideRangeByAP1(lower, upper, numSegments);
}
