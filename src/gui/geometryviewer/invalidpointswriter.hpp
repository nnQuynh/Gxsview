/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef INVALIDPOINTSWRITER_HPP
#define INVALIDPOINTSWRITER_HPP

#include <string>
#include <tuple>
#include <vector>
#include "core/math/nvector.hpp"

class InvalidPointsWriter
{
public:
    InvalidPointsWriter();
    void operator()(const std::vector<std::tuple<std::string, std::string, math::Point>> &doubleDefinedPoints,
                    const std::vector<math::Point> &undefinedPoints);
};

#endif // INVALIDPOINTSWRITER_HPP
