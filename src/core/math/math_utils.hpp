/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MATH_UTILS_HPP
#define MATH_UTILS_HPP

#include <vector>
namespace math {



// 区間を等差数列的に狭くしていってnumSegment個の区間に分割する。
// 返り値は区切り位置で、front()がlower, back()がupperとなる 要素数がnumSegment+1のvector<double>
// 第三引数がtrueならlowerに近いほど間隔が狭く、falseならupperに近いほど間隔が狭くなる
std::vector<double> divideRangeByArithmeticProgression(double lower, double upper, int numSegments, bool doGetWider);





}  // end namespace math

#endif // MATH_UTILS_HPP
