/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CELLCOLORPALETTE_HPP
#define CELLCOLORPALETTE_HPP

#include <limits>
#include <list>
#include <map>
#include <unordered_map>
#include <string>
#include <tuple>
#include <vector>

#include "core/option/config.hpp"
#include "color.hpp"
#include "matnamecolor.hpp"

namespace inp {
class DataLine;
}

namespace img {


/*
 *  Preserve color-material-index connection.
 */
class CellColorPalette {
public:
    static constexpr int NOT_VALID_INDEX = std::numeric_limits<int>::max();
    // Make default palette which has reserved color entries.
    static CellColorPalette makeReservedPalette();

    CellColorPalette(){}
    bool empty() const {return materialColorDataMap_.empty();}
    size_t size() const {return materialColorDataMap_.size();}
    void clear() {materialColorDataMap_.clear();}
    bool isDensityGradationEnabled() const;

    void registerColor(const std::string &matName, const Color& color);
    void registerColor(const std::string &matName, const std::string &aliasName, double fontScale, const Color &color, bool overwrite = false);
    void appendColorMap(const conf::Config::matcolor_map_type &colorMap);


    std::shared_ptr<const Color> colorByMatName(const std::string &matName) const;
    int indexByColor(const Color & color) const;           // color-index from color
    int indexByMatName(const std::string& matName) const;  // color-index from material name
    conf::Config::matcolor_map_type colorMap(bool excludeReservedColor = false) const;
    const std::map<std::string, std::shared_ptr<MaterialColorData>> &materialColorDataMap() const {return materialColorDataMap_;}

    std::string toString() const;
    // return map, key: matName, value: density min-max pair.
    std::unordered_map<std::string, std::pair<double, double>> densityRangeMap() const;
    void setDensityRange(const std::string &matName, const std::pair<double, double> &densityRange);
private:

    // map key: materialName, value: MaterialColorData   Many-to-one relation.
    std::map<std::string, std::shared_ptr<MaterialColorData>> materialColorDataMap_;
};



}  // end namespace img


#endif // CELLCOLORPALETTE_HPP
