/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef POLYDATAALGO_HPP
#define POLYDATAALGO_HPP

#include <string>

enum class PolyDataAlgo {
    Auto,
    FlyingEdges,
    MarchingCubes
};

std::string polyDataAlgoToString(PolyDataAlgo algo);

enum PolyDataAlgo stringToPolyDataAlgo(const std::string &str);

#endif // POLYDATAALGO_HPP
