/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MCNPMESHTALLYFILE_HPP
#define MCNPMESHTALLYFILE_HPP

#include <string>
#include <regex>
#include <utility>

namespace inp {
namespace mcnp {
    const std::pair<std::string, std::regex> &tallyNameReg();
    const std::pair<std::string, std::regex> &binBoundsReg();
    const std::pair<std::string, std::regex> &xgridReg();
    const std::pair<std::string, std::regex> &ygridReg();
    const std::pair<std::string, std::regex> &zgridReg();
    const std::pair<std::string, std::regex> &egridReg();
    const std::pair<std::string, std::regex> &headerNoEReg();
    const std::pair<std::string, std::regex> &headerEReg();
    const std::pair<std::string, std::regex> &headerReg();
}  // end namespace mcnp
}  // end namespace inp


#endif // MCNPMESHTALLYFILE_HPP
