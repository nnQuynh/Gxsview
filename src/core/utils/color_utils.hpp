/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef COLOR_UTILS_HPP
#define COLOR_UTILS_HPP

#include <list>
#include <map>
#include <string>
#include "core/option/config.hpp"

namespace img {
class MaterialColorData;
}

namespace inp{
class DataLine;
}

namespace utils {


// mat-name-colorセクション入力からMatNameColorのマップを作成。
// std::map<std::string, img::MaterialColorData>
// キーは材料名。
conf::Config::matcolor_map_type fromCardsToMap(const std::list<inp::DataLine> &inputData);

}


#endif // COLOR_UTILS_HPP
