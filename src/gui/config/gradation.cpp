/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "gradation.hpp"

#include <stdexcept>
#include <unordered_map>

#include "core/utils/string_utils.hpp"

const std::unordered_map<std::string, gconf::Gradation> &createGmap()
{
    static const std::unordered_map<std::string, gconf::Gradation> map{
        {"none", gconf::Gradation::NONE},
        {"vertical", gconf::Gradation::VERTICAL},
        {"horizontal", gconf::Gradation::HORIZONTAL},
        {"radial_farthest_corner", gconf::Gradation::RADIAL_FARTHEST_CORNER},
        {"radial_farthest_side", gconf::Gradation::RADIAL_FARTHEST_SIDE}
    };
    return map;
}


gconf::Gradation gconf::stringToGradation(const std::string &str)
{
    std::string gradStr = str;
    utils::tolower(&gradStr);
    static const std::unordered_map<std::string, gconf::Gradation> &gradationMap = createGmap();
    auto it = gradationMap.find(gradStr);
    if(it == gradationMap.cend()) {
        return Gradation::NONE;
    } else {
        return it->second;
    }
}

std::string gconf::gradationToString(gconf::Gradation grad)
{
    static const std::unordered_map<std::string, gconf::Gradation> &gradationMap = createGmap();
    for(const auto &gpair: gradationMap) {
        if(gpair.second == grad) return gpair.first;
    }
    throw std::runtime_error(std::string("gradation to string conversion failed. gradation = ")
                             + std::to_string(static_cast<int>(grad)));
}
