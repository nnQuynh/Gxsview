/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef SURFACE_UTILS_HPP
#define SURFACE_UTILS_HPP

#include <memory>
#include <string>
#include <vector>
#include <map>
#include "core/math/nmatrix.hpp"

namespace geom {
class Surface;

// FIXME 余計な行列演算を避けるために第５引数はshared_ptrにして、未定義時には避けるようにすべき。
// ただしそのためにはsurface類すべての生成関数のシグネチャ・実装を変更する必要が有る。
std::shared_ptr<Surface> createSurface(const std::string &surfName,
                                         const std::string &surfSymbol,
                                         const std::vector<double> &surfParams,
                                         const std::map<std::string, std::string> &paramMap,
                                         const std::shared_ptr<math::Matrix<4>> &trMatrix,
                                         bool warnPhitsCompat);


}  // end namespace geom

#endif // SURFACE_UTILS_HPP
