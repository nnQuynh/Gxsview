/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef GRADATION_HPP
#define GRADATION_HPP

#include <string>

namespace gconf{

// VTK9.3未満はVERTICALまでしかサポートしていないが一応
enum class Gradation {NONE, VERTICAL, HORIZONTAL, RADIAL_FARTHEST_CORNER, RADIAL_FARTHEST_SIDE};

Gradation stringToGradation(const std::string &str);
std::string gradationToString(Gradation grad);


}  // end namespace gconf

#endif // GRADATION_HPP
