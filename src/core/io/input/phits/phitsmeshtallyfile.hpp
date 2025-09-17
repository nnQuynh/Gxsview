/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef PHITSMESHTALLYFILE_HPP
#define PHITSMESHTALLYFILE_HPP


#include <string>
#include <regex>
#include <utility>

namespace inp {
namespace phits{

    enum class AXISTYPE {UNKNOWN, X, Y, Z, R, T, ENG, REG, XY, YZ, ZX, RZ, COS, THE, MASS, CHARGE, CHART, DCHAIN, LET, TENG, ENGT, TE1, E1T, TE2, E2T, E12, E21};
    AXISTYPE strToAxis(const std::string &axisStr);
    std::string axisToStr(AXISTYPE axis);

    const std::pair<std::string, std::regex> &tallyNameReg();
    const std::pair<std::string, std::regex> &tallyMeshTypeReg();
    const std::pair<std::string, std::regex> &tallyAxisReg();
    const std::pair<std::string, std::regex> &tallyHeadingReg();
//    const std::pair<std::string, std::regex> &xtypeReg();
//    const std::pair<std::string, std::regex> &ytypeReg();
//    const std::pair<std::string, std::regex> &ztypeReg();
//    const std::pair<std::string, std::regex> &egridReg();
//    const std::pair<std::string, std::regex> &headerNoEReg();
//    const std::pair<std::string, std::regex> &headerEReg();
//    const std::pair<std::string, std::regex> &headerReg();
}  // end namespace phits
}  // end namespace inp

#endif // PHITSMESHTALLYFILE_HPP
